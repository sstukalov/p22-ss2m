// p_slavemsghandlers.cpp
//
// Обработчики прикладных сообщений для ведомого устройства.
//
// 14.09.23  boot2-rcv_image
//   Для сообщения MsgApp добавлена обработка подтипов BootService BootRamData.
 
#include "hal.h"
#include <supervisor.h>
#include <dataio_app_types.h>
#include "protocol.h"
#include "tparameters.h"
#include "events.h"        
#include "debug.h"
#include "config/defines.h"
#include "config/p_slave_msg_handlers_config.h"

#ifdef Handle_DateTime
#include "time_op.h"
#include "tparameters.h"
#endif

#ifdef Handle_DataBuffersIo
#include "data_buffers_io.h"
#endif

#ifdef Handle_BootService
#include "p_msgapp_boot_handler.h"
#endif

//#include "nvdata_app.h"

namespace protocol
{   
#ifdef Handle_BootService
boot_app::BootApp		bootApp;
MsgAppBootHandler 	bootHandler(&bootApp);
#endif


//
void handleMsgPWrite(dataio::TMsgParameterWrite* msg, uint16_t destAddress)
{                                           
	uint16_t *p = (uint16_t*)(&msg->parameterValue);
	int32_t v = p[1];
	v <<= 16;
	v |= p[0];

#ifdef DEBUG_PROTOCOL_MESSAGES
	puts("msgWr sq:"); putd(msg->sequenceNumber); puts(" da:"); putw(destAddress);
	puts(" p:"); putl(msg->parameterNumber);
	puts(" v:"); putl(v); 
//	puts(" v:"); putl(msg->parameterValue); 
	putc('\n');
#endif              
	int16_t result = Parameters.write(msg->parameterNumber, v);
	if(destAddress != PROTOCOL_BROADCAST_ADDRESS  &&  msg->sequenceNumber != 0xff)	// @04.05.11
	{
		dataio::TMsgParameterValue m;
		m.id = dataio::MsgParameterValue;
		m.sequenceNumber	= msg->sequenceNumber;
		m.parameterNumber = msg->parameterNumber;
		m.parameterValue 	= v;

		if(result == 0)				m.result = dataio::ResultOk;
		else if(result == -1) m.result = dataio::ResultBadParameter;
		else									m.result = dataio::ResultOperationError;

		addMessage((uint8_t*)&m, 0);
	}
}

//
void handleMsgPRead(dataio::TMsgParameterRead* msg, uint16_t destAddress)
{                                           
#ifdef DEBUG_PROTOCOL_MESSAGES
	puts("msgRd sq:"); putd(msg->sequenceNumber); puts(" da:"); putw(destAddress); puts(" p:"); putl(msg->parameterNumber); putc('\n');
#endif
	int32_t v;
	int16_t result = Parameters.read(msg->parameterNumber, &v);
	dataio::TMsgParameterValue m;
	m.id = dataio::MsgParameterValue;
	m.sequenceNumber	= msg->sequenceNumber;
	m.parameterNumber = msg->parameterNumber;
	m.parameterValue	= v;

	if(result == 0)				m.result = dataio::ResultOk;
	else if(result == -1) m.result = dataio::ResultBadParameter;
	else									m.result = dataio::ResultOperationError;

	addMessage((uint8_t*)&m, 0);
}     

//
void handleMsgPReadBlock(dataio::TMsgReadBlock* msg, uint16_t destAddress)
{                                           
#ifdef DEBUG_PROTOCOL_MESSAGES
	puts("msgRdBlock sq:"); putd(msg->sequenceNumber); puts(" da:"); putw(destAddress); putc('\n');
#endif                       

	struct 
	{
		dataio::TMsgParameterBlockHeader h;
		int32_t data[dataio::MaxParametersBlockSize/sizeof(uint32_t)];
	} m;
	
	uint16_t size = msg->size;
	if(size > dataio::MaxParametersBlockSize/sizeof(uint32_t))
		size = dataio::MaxParametersBlockSize/sizeof(uint32_t);
			
	m.h.header.sequenceNumber	= msg->sequenceNumber;
	m.h.setParameters(msg->base, size);
	
	for(uint16_t i=0; i<size; i++)
	{
		int32_t v;
		if(Parameters.read(msg->base + i, &v) != 0)
		{
			v = -1;
			m.h.errCount++;
		}
		m.data[i] = v;
	}
	
	addMessage((uint8_t*)&m, m.h.getAppDataPtr());
}     

//
void handleMsgPValue(dataio::TMsgParameterValue* msg, uint16_t destAddress, uint16_t srcAddress)
{                                                                                  
/*
#ifdef DEBUG_PROTOCOL2_MESSAGES
	puts("msgVal sq:"); putd(msg->sequenceNumber);
	puts(" p:"); putl(msg->parameterNumber);
	puts(" v:"); putl(msg->parameterValue);
	putc('\n');
#endif

	deviceIO.rxParameterValue(srcAddress, msg->parameterNumber, msg->parameterValue);
	AI16Reg.rxParameterValue(srcAddress, msg->parameterNumber, msg->parameterValue); */
}

#ifdef Handle_DateTime
//
void handleMsgRqDateTime(dataio::TMsgAppTypeHeader* msg, uint16_t destAddress)
{       
	TMsgAppDateTime m;
	TDateTime *dt = (TDateTime*)((uint8_t*)&m + sizeof(dataio::TMsgAppTypeHeader));
	getDateTime(dt);
	m.header.sequenceNumber	= msg->sequenceNumber;
	addMessage((uint8_t*)&m, (uint8_t*)dt);
}

//
void handleMsgDateTime(TMsgAppDateTime* m, uint16_t destAddress)
{                              
#ifdef DEBUG_PROTOCOL_MESSAGES
	puts("msgDateTime\n");
#endif
	TDateTime *dt = (TDateTime*)((uint8_t*)m + sizeof(dataio::TMsgAppTypeHeader));
	setDateTime(dt);
	internalSetParameter(16, 1);		// установить R16.0 - информация о произведенной установке времени
}      
#endif		// Handle_DateTime

#ifdef Handle_NV_Data
//
// Обработка запроса на получение данных из УХД
// При наличии данных в УХД посылается очередной блок,
// если в УХД нет данных посылается сообщение об отсутствии.
//
// srcAddress - сетевой адрес источника запроса 
//
void handleMsgRequestSvData(uint16_t srcAddress, dataio::TMsgAppTypeHeader* msg)
{                                    
//		NVData::ds_state_t s;           
//		NVData::getDSState(&s);
	if(NVData::getDSDataSize() == 0)										// нет данных, отправить сообщение об отсутствии
	{
		dataio::TMsgAppTypeHeader m;
		m.id							= dataio::MsgAppType;
	  m.sequenceNumber	= msg->sequenceNumber;
	  m.type					= MsgApp_SvDataAbsence;
	  m.dataSize			= 0;
		addMessage((uint8_t*)&m, 0);
	}                          
	else                                                                              
	{             
#ifdef DATA_DEVICE_9400										// данные в формате СКВС: int32_t + int16_t + int16_t
		TMsgAppSvData msgData(MsgApp_SvData9400);          
#else
		TMsgAppSvData msgData(DTypeInfo.getSvDataMessageID());          
#endif
		TMsgAppSvDateTime msgDt;
		int16_t result;                                                              
		uint16_t type, size;                        
		uint32_t tStart;
		// Чтение из УХД блока данных.
		// При page==0 используется значение текущего индекса чтения.
		// Считывает из текущей страницы УХД блок данных в buffer.
		// В *type возвращается тип блока данных.
		// В *size возвращается количество байт, загруженных в buffer.
		// При установленном type.b7 в dt считывается структура TDateTime
		// Возврат:	 0 - Ok
		//					-1 - DF не готово
		//					-2 - страница не содержит данных (ошибка CRC заголовка)
		//					-3 - нет данных для чтения
		//					-4 - ошибка CRC
		result = NVData::readAppData(&type, &size, (uint8_t*)&msgData.data,
							(TDateTime*)&msgDt.year, &tStart);  

		if(result == 0  && type & 0x80 != NVData::btDSData & 0x80) result = -5;		// неизвестный тип данных

		if(result == 0)
		{                                           
			msgData.page = NVData::getDSState()->iRead;
		  msgData.header.sequenceNumber	= msg->sequenceNumber;
//			  msgData.header.dataSize += msgData.data.dataSize*sizeof(int32_t);
//			  msgData.header.dataSize += msgData.data.dataSize*ADC1::sizeofDataSample();
		  msgData.header.dataSize += msgData.data.dataSize*DTypeInfo.sizeofDataSample();
			// данные передаем после времени
//				addMessage((uint8_t*)&msgData, (uint8_t*)&msgData + sizeof(dataio::TMsgAppTypeHeader));
			if(type & 0x80)		// при наличии отправить DateTime, считанное из УХД
			{
//				  msgDt.page = s.iRead;
			  msgDt.page = msgData.page;
			  msgDt.header.sequenceNumber	= msg->sequenceNumber;
				addMessage((uint8_t*)&msgDt, (uint8_t*)&msgDt + sizeof(dataio::TMsgAppTypeHeader));

				// @14.04.10
				// информация о времени пуска АЦП
				dataio::TMsgParameterValue m;
				m.id = dataio::MsgParameterValue;
				m.sequenceNumber	= msg->sequenceNumber;
				m.parameterNumber = 28;
				m.parameterValue	= tStart;
				m.result = dataio::ResultOk;
				addMessage((uint8_t*)&m, 0);
			}
			addMessage((uint8_t*)&msgData, (uint8_t*)&msgData + sizeof(dataio::TMsgAppTypeHeader));
		}                                                                      
		else
		{
			TMsgAppSvDataReadError m;
		  m.page 						= NVData::getDSState()->iRead;
		  m.header.sequenceNumber	= msg->sequenceNumber;
		  m.error 					= result;
			addMessage((uint8_t*)&m, (uint8_t*)&m + sizeof(dataio::TMsgAppTypeHeader));
		}
	}
	Protocol::sendPacket(srcAddress);
}

//
// Обработка сообщения о получении считанных из УХД данных
//
void handleMsgSvDataAcknowledge(uint16_t srcAddress, TMsgAppSvDataAcknowledge* msg)
{
//		NVData::ds_state_t s;           
//		NVData::getDSState(&s);
	int16_t messageType=0, result=NVData::resultError;
  
  if(msg->page != NVData::getDSState()->iRead) messageType = MsgApp_SvDataAcknowledgeError;
	else
	{
		// Возврат:	 0 - Ok
		//					-1 - DF не готово
		//					-2 - УХД не содержит данных
    result = NVData::freeCurrentRdPage();
		if(result == NVData::resultOk  &&  msg->header.sequenceNumber == 0xff) return;				// Ok
		if(result == NVData::resultOk  ||  result == NVData::resultGoBusy)
			messageType = MsgApp_SvDataAcknowledgeOk;
		else if(result == NVData::resultNoData)
			messageType = MsgApp_SvDataAcknowledgeError;		// в УХД нет данных - пусть будет ошибка
		else
			messageType = MsgApp_SvDataAcknowledgeError;
	}

	dataio::TMsgAppTypeHeader m;
	m.id							= dataio::MsgAppType;
  m.sequenceNumber	= msg->header.sequenceNumber;
  m.type					  = messageType;
  m.dataSize			  = 0;
	Protocol::addMessage((uint8_t*)&m, 0);

	if(result == NVData::resultGoBusy)
	{
		m.id							= dataio::MsgAppType;
//		  m.sequenceNumber	= msg->header.sequenceNumber;
	  m.sequenceNumber	= 0xfe;
	  m.type					  = MsgApp_FlashGoBusy;
	  m.dataSize			  = 0;
		Protocol::addMessage((uint8_t*)&m, 0);
	}
	Protocol::sendPacket(srcAddress);
}                  
#endif		// Handle_NV_Data

#ifdef Handle_MsgWakeup
//
void handleMsgWakeup(TMsgAppWakeup* msg)
{                                                             
	static uint32_t timer=0x80000000;				// время прихода предыдущего сообщения - 
																				// для исключения повторной реакции в пределах 
																				// одного сеанса
	uint16_t wi, bi;	
	
	wi = setup1.netAddress / 32;		// word index
	bi = setup1.netAddress % 32;		// bit index

	if(wi > TMsgAppWakeup::addrSize-1) return;		// error
		
/* puts("MsgWakeup: ");
putdwx(msg->addr[0]); putc(' '); putdwx(msg->addr[1]); putc(' ');
putdwx(msg->addr[2]); putc(' '); putdwx(msg->addr[3]); putc('\n'); 
puts("sizeof:"); putd(sizeof(TMsgAppWakeup));
puts(" &m:");      putdwx((uint32_t)msg);
puts(" &header:"); putdwx((uint32_t)&(msg->header));
puts(" &addr:");   putdwx((uint32_t)msg->addr); putc('\n'); */

	if(HAL::difftime(timer, now) >= MS_TO_TICKS(T_SEND_MSG_WAKEUP))
	{
		timer = now;
		if(msg->addr[wi] & (1 << bi))                              
			sendMessage(grpControl, msgWakeupDevice, msg->p[0], msg->p[1]); 
		else
			sendMessage(grpControl, msgWakeupDeviceNA, msg->p[0], msg->p[1]); 
	}
}                    
#endif		// Handle_MsgWakeup

//***************************************************************************
//
void handleMsgAppType(dataio::TMsgAppTypeHeader* msg, uint16_t destAddress, uint16_t srcAddress)
{
	using namespace dataio;
	switch(msg->type)
	{     
		default:	break;

#ifdef Handle_BootService
		case MsgApp_BootService:
		case MsgApp_BootRamData:
			bootHandler.handleMsgApp_Boot(msg, destAddress, srcAddress);
			break;
#endif
		
#ifdef Handle_DataBuffersIo
		case MsgApp_RequestData:
#ifdef DEBUG_DATA_HIIO
			putlog(" rq: ");
#endif
			if(data_buffers_io::getDataReadyInfo() == data_buffers_io::rcIsFullBuffer)
				data_buffers_io::handleMsgRequestData(msg);
			else																	// при отсутствии данных послать MsgApp_DataAbsence
			{
				TMsgAppTypeHeader m;
				m.id							= MsgAppType;
			  m.sequenceNumber	= msg->sequenceNumber;
			  m.type					= MsgApp_DataAbsence;
			  m.dataSize			= 0;   
			  
#ifdef DEBUG_DATA_HIIO
				puts(" tx absense\n");
#endif
				protocol::addMessage(reinterpret_cast<uint8_t*>(&m), 0);
//				Protocol::sendPacket(srcAddress);
			}
			break;
			
		case MsgApp_DataAcknowledge:
			data_buffers_io::handleMsgDataAcknowledge(reinterpret_cast<dataio::TMsgAppDataAcknowledge*>(msg));
			break;
			
		case MsgApp_RequestStateInfo:
//			data_buffers_io::handleMsgRequestStateInfo(srcAddress, msg);
			break;            
#endif			

#ifdef Handle_DateTime
		case MsgApp_RequestDateTime:
			handleMsgRqDateTime(msg, srcAddress);
			break;

		case MsgApp_DateTime:
			handleMsgDateTime((TMsgAppDateTime*)msg, srcAddress);
			break;        
#endif

#ifdef Handle_NV_Data
		case MsgApp_RequestSvData:
			handleMsgRequestSvData(srcAddress, msg);
			break;
			
		case MsgApp_SvDataAcknowledge:                                               
			handleMsgSvDataAcknowledge(srcAddress, (TMsgAppSvDataAcknowledge*)msg);
			break;
#endif

#ifdef Handle_MsgWakeup
		case MsgApp_Wakeup:
			handleMsgWakeup((TMsgAppWakeup*)msg);
			break;
#endif
  }
}

// прием сообщений из полученного пакета
void RxMessageHandler(uint8_t* msg, uint16_t destAddress, uint16_t srcAddress)
{          
#ifdef USE_TSERVICE_FLAGS
	if(serviceFlags.enableRxMsgProcess == 0) return;
#endif
	
#ifdef Handle_MsgWakeup
	// отрабатывается процедура дистанционного включения (tsWOR) - 
	// обрабатывать только TMsgAppWakeup
	if(serviceFlags.isWOR_Process)
	{                                   
		if(!(*msg == dataio::MsgAppType  && 
			   ((dataio::TMsgAppTypeHeader*)msg)->type == MsgApp_Wakeup))
			return;
	}     
#endif
	
  switch(*msg)
  {
  	default:
  		break;

		case dataio::MsgParameterWrite:
      handleMsgPWrite((dataio::TMsgParameterWrite*)msg, destAddress);
      break;
		
		case dataio::MsgParameterRead:
			handleMsgPRead((dataio::TMsgParameterRead*)msg, destAddress);
			break;
			
			case dataio::MsgParameterValue:
			handleMsgPValue((dataio::TMsgParameterValue*)msg, destAddress, srcAddress);
			break;                   
			
		case dataio::MsgReadBlock:
			handleMsgPReadBlock((dataio::TMsgReadBlock*)msg, srcAddress);
			break;
			
		case dataio::MsgAppType:
			handleMsgAppType((dataio::TMsgAppTypeHeader*)msg, destAddress, srcAddress);
			break; 
  }
}    

};			// namespace SlaveMsgHandlers

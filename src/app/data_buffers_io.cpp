// data_buffers_io.cpp
//
// Интерфейс между запросами ВУ и буферами данных. 

#include "config/defines.h"
#include "types.h"
#include "data_buffers_io.h"
#include "protocol.h"
#include "hal.h"
#include "debug.h"

namespace data_buffers_io
{    
//-----------------------------------------------------------------------------
//                               Static
//-----------------------------------------------------------------------------

// Возвращает очередной буфер для передачи
//
// Выполняет поиск в dataBuffers буфера, содержащего данные, с минимальным значением timestamp.
// При отсутствии заполненных буферов возвращает nullptr.
TDataBuffer* getFrontBuffer(void)
{
	uint32_t smin = 0xFFFFFFFF;
	TDataBuffer* p = nullptr;

	for(auto buffer : dataBuffers)
		if(buffer->packetNumber != kPnBufferFree  &&  buffer->packetNumber != kPnBufferActive)
			if(buffer->sync < smin)
			{
				smin = buffer->sync;
				p = buffer;
			}

	return p;
}


// Определение наличия заполненного буфера
//
// Возвращает true, если есть хотя бы один заполненный буфер.
bool isFullBuffer(void)
{
	for(auto buffer : dataBuffers)
		if(buffer->packetNumber != kPnBufferFree  &&  buffer->packetNumber != kPnBufferActive)
			return true;
	return false;
}


// Возвращает буфер с указанным packetNumber. Если буфер не найден, возвращает nullptr.
TDataBuffer* getBuffer(uint16_t pn)
{
	for(auto buffer : dataBuffers)
		if(buffer->packetNumber == pn)
			return buffer;

	return nullptr;
}

//-----------------------------------------------------------------------------
//                                 Public
//-----------------------------------------------------------------------------

// Обработка запроса на передачу блока данных.
// При наличии заполненного блока посылается очередной заполненный блок.
// При отсутствии данных сообщение DataAbsence посылается вышележащим уровнем.
//
// return		rcOk				выполнена передача блока данных
//					rcNoData		нет данных для передачи
rc_t handleMsgRequestData(dataio::TMsgAppTypeHeader* msg)
{
	TDataBuffer* p = getFrontBuffer();

	if(p == nullptr)
		return rcNoData;

	dataio::TMsgAppTypeHeader m;
	m.id							= dataio::MsgAppType;
  m.sequenceNumber	= msg->sequenceNumber;
  m.type            = kDataMessageId;
  m.dataSize				= p->getServiceInfoSize() + p->dataSize * sizeof(int32_t) * NUMC;

#ifdef DEBUG_DATA_HIIO
	puts(" tx data pn:"); putd(p->packetNumber); putc('\n');
#endif

	if(protocol::addMessage(reinterpret_cast<uint8_t*>(&m), reinterpret_cast<uint8_t*>(p)) == dataio::rcOk)
		return rcOk;
	else
		return rcError;
}


// Обработка сообщения TMsgDataAcknowledge - подтверждение получения данных.
// Помечает буфер с указанным packetNumber как свободный.
void handleMsgDataAcknowledge(dataio::TMsgAppDataAcknowledge* msg)
{
	TDataBuffer* p = getBuffer(msg->packetNumber);

	if(p != nullptr)
		p->packetNumber = kPnBufferFree;

#ifdef DEBUG_DATA_HIIO
	putlog(" ack pn:"); 
	putd(msg->packetNumber);
	puts(p == nullptr ? " error\n" : "\n");
#endif

/*	if(msg->header.sequenceNumber != 0xFF)
	{
		dataio::TMsgAppTypeHeader m;
		m.id							= dataio::MsgAppType;
	  m.sequenceNumber	= msg->header.sequenceNumber;
	  m.type					  = p != nullptr ? MsgApp_DataAcknowledgeOk : MsgApp_DataAcknowledgeError;
	  m.dataSize			  = 0; 
		protocol::addMessage(reinterpret_cast<uint8_t*>(&m), 0);
	} */
}


// Возвращает информацию о количестве данных для передачи.
// return		  rcNoData, rcIsFullBuffer
rc_t getDataReadyInfo(void)
{
//	return getFrontBuffer() == nullptr ? rcNoData : rcIsFullBuffer;
	return isFullBuffer() ? rcIsFullBuffer : rcNoData;
}


// Обработка данных АЦП:
//   - получение данных от АЦП при готовности данных
//   - запись данных в буфер
//   - направление данных в модуль вывода
void processData(void)
{
}


// Инициализация модуля буферизации данных
// - сброс буферов
// - сброс счетчиков R31..R34
void reset(void)
{
}

};

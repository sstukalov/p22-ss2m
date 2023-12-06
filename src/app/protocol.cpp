// protocol.cpp
//
// Обмен по протоколу DataIO.
// Привязанная к приложению реализация интерфейса между компонентами:
//   - нижний уровень протокола: rx tx;
//   - прикладной обработчик сообщений RxMessagesHandler;
//   - передача исходящих пакетов в канал связи.

#include "hal.h"
#include "protocol.h"
#include "p_slavemsghandlers.h"
#include "config/defines.h"

namespace protocol	
{
TxInterface	txInterface;			// интерфейс передачи в канал связи, реализация в hal_uarts.cpp

dataio::PacketReciever		packetReciever;
dataio::MessageReciever		messageReciever(&packetReciever);
dataio::PacketSender			packetSender(&txInterface);

uint32_t	rxTimeout = 0,			// таймаут приема данных
					rxTimer;						// отсчет таймаута приема
uint16_t	srcAddress = 0;			// адрес отправителя для последнего принятого пакета

//-----------------------------------------------------------------------------
//                                Public
//-----------------------------------------------------------------------------

// Инициализация модуля
void init(void)
{               
//	protocol.install(&rxMsgHandler, &layer1TxInterface);
}


// Конфигурирование
//
// selfAddress				адрес устройства
// broadcastAddress		широковещательный адрес
// rxTimeout					таймаут приема пакета, мс
void configure(uint16_t selfAddress, uint16_t broadcastAddress, uint16_t arxTimeout)
{  
	packetReciever.configure(selfAddress, broadcastAddress);
	packetSender.configure(selfAddress, LINK_ID_HI_IO);
	rxTimeout = arxTimeout;
}    


// Возвращает адрес отправителя для последнего принятого пакета
uint16_t getSrcAddress(void)
{
	return srcAddress;
}


// Обработка входящих данных от интерфейса связи с контролем таймаута
void processInputData(TBuffer* buffer, uint16_t n)
{
	if(TIMEOUT(rxTimer, rxTimeout))
		packetReciever.start();

	rxTimer = now;

	while(n--)
	{                
		if(packetReciever.rxHandler(buffer->read_wo_check()) == 2)		// принят пакет
		{                        
			uint8_t* data;
			uint16_t dest, src;
			messageReciever.readPacket(&dest, &src);   
			
			srcAddress = src;
			
			uint8_t msgId;
			// while(layer3Ptr->getMessagePtr(&msgId, &rxDataBuffer) == 0)
			// 	rxMessageHandler->processRxMessage(rxDataBuffer, dest, src);
			if(messageReciever.getMessage(&msgId, &data) == dataio::rcOk)
				RxMessageHandler(data, dest, src);
				
			packetReciever.start();
		}         
	}                          
}


// Передача пакета в канал связи
//
// msg						Указатель на структуру одного из типов: MsgParameterWrite, MsgParameterRead, 
//            		MsgParameterValue, MsgAppType.
// 	         			Для сообщений MsgParameter.. структура содержит само сообщение,
//          			для MsgAppType - заголовок сообщения TMsgAppTypeHeader.
//            		Для MsgAppType поле заголовка dataSize должно содержать размер данных в data.
// data   				Отдельный блок данных для сообщения MsgAppType
// destAddress		адрес получателя пакета
//
// return		  rcOk						пакет передан в буфер канала связи
//						rcError					ошибка передачи пакета в буфер канала связи
//					  rcNoFreeSpace		недостаточно места в буфере канала связи
//					  rcInvalidId	  	неизвестный тип сообщения	
dataio::rc_t sendPacket(uint8_t* msg, uint8_t* data, uint16_t destAddress)
{
	return packetSender.sendPacket(msg, data, destAddress);
}


// Имитация addMessage из полной реализации для совместимости. Фактически выполняет sendPacket().
// Передача выполняется на адрес отправителя последнего принятого пакета.
dataio::rc_t addMessage(uint8_t* msg, uint8_t* data)
{
	return sendPacket(msg, data, srcAddress);
}

};		// namespace

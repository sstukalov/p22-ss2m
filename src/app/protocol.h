// protocol.h                        
//
// Обмен по протоколу DataIO.
// Привязанная к приложению реализация интерфейса между компонентами:
//   - нижний уровень протокола: rx tx;
//   - прикладной обработчик сообщений RxMessagesHandler;
//   - передача исходящих пакетов в канал связи.

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <tbuffer.h>
#include <dataio4.h>

namespace protocol
{
// Инициализация модуля
void init(void);

// Конфигурирование
//
// selfAddress				адрес устройства
// broadcastAddress		широковещательный адрес
// rxTimeout					таймаут приема пакета, мс
void configure(uint16_t selfAddress, uint16_t broadcastAddress, uint16_t rxTimeout);

// Возвращает адрес отправителя для последнего принятого пакета
uint16_t getSrcAddress(void);

// Обработка входящих данных от интерфейса связи с контролем таймаута
//
// buffer		буфер с данными для обработки
// n				количество байт для чтения из буфера  
void processInputData(TBuffer* buffer, uint16_t n);     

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
dataio::rc_t sendPacket(uint8_t* msg, uint8_t* data, uint16_t destAddress);

// Имитация для совместимости
dataio::rc_t sendPacket(uint16_t destAddress);

// Имитация addMessage из полной реализации для совместимости. Фактически выполняет sendPacket().
dataio::rc_t addMessage(uint8_t* msgPtr, uint8_t* data);
};

#endif

// dataio4.h   
//
// Рефакторинг dataio3.
// Отдельно реализован прием пакета нижнего уровня, чтение сообщений из пакета, передача выходного пакета.
// Реализована упрощенная передача выходного пакета, содержащего только одно сообщение.
      
#ifndef DATAIO4_H
#define DATAIO4_H

#include <crc16.h>
#include "dataio_types.h"
#include "dataio_app_types.h"
#include "tx_interface.h"

namespace dataio
{
//-----------------------------------------------------------------------------
//                             Const & types
//-----------------------------------------------------------------------------

// Коды возврата 
enum rc_t
{
	rcOk = 0,					// успешное завершение операции
	rcError,					// ошибка 
	rcNoData,					// нет данных для обработки
	rcInvalidId,			// некорректное значение идентификатора
	rcInvalidSize,		// некорректный размер данныъ 
	rcNoFreeSpace			// недостаточно места в к-л буфере
};


const uint16_t 	kPacketPreamble				= 0x55AA;
const uint8_t		kPacketPreambleB0			= 0xAA;
const uint8_t		kPacketPreambleB1			= 0x55;
const uint16_t 	kPacketPreambleCRC16	= 0xB75A;			// CRC16 для преамбулы AA 55
const uint16_t	kCrc16Init						= 0xFFFF;			// иницализирующее значение для CRC16


// Заголовок пакета
using PacketHeader = struct tagPacketHeader
{
	uint16_t	preamble;				// преамбула
	uint8_t		destAddress;		// адрес приемника
	uint8_t		srcAddress;			// адрес источника
	uint16_t	dataSize;				// количество байт данных
	uint16_t	crc16;					// crc заголовка
};

// Заголовок пакета + crc данных
using PacketHeader2 = struct tagPacketHeader2
{
	uint16_t	preamble;				// преамбула
	uint8_t		destAddress;		// адрес приемника
	uint8_t		srcAddress;			// адрес источника
	uint16_t	dataSize;				// количество байт данных
	uint16_t	crc16;					// crc заголовка
	uint16_t	crc16data;			// crc блока данных
};

// Пакет
using Packet = union tagPacket
{
	struct
	{
		PacketHeader	header;
		uint16_t			crc16;											// crc данных в data[]
		uint8_t				data[MaxLayer2DataSize];
	} packet;

	uint8_t	bytes[sizeof(PacketHeader) + MaxLayer2DataSize + 2];	// sizeof(Packet)
};


//-----------------------------------------------------------------------------
//
// Прием пакета нижнего уровня
//
class	PacketReciever
{
public:
	// Состояние приема пакета
	//   ожидание начала пакета
	//   ожидание байта 2 преамбулы
	//   прием заголовка
	//   ожидание байта 0 crc данных
	//   ожидание байта 1 crc данных
	//   прием блока данных
	//   пакет принят
	using RxState = enum {stWait=0, stPreamble2, stRxHeader, stCrc0, stCrc1, stRxData, stPacketReady};

protected:
	Packet		packet;
	RxState		state;								// текущее состояние приема пакета

	uint16_t 	crc,									// текущее значение crc16 для принимаемого пакета
						index;                // текущий индекс записи в packet.bytes

	uint8_t		selfAddress,					// адрес устройства
						broadcastAddress;			// адрес широковещательной рассылки  

public:
	PacketReciever(void)
	{                     
		start();
	}

	void configure(uint16_t aselfAddress, uint16_t abroadcastAddress)
	{
		selfAddress = aselfAddress;
		broadcastAddress = abroadcastAddress;
	}

	// Сброс парсера в исходное состояние - поиск начала пакета.
	// Вызывать при инициализации и по таймауту приёма.
	void start(void)
	{
		index = 0;
		state = stWait;    
	}

	// Возвращает количество байт данных, доступных для чтения
	uint16_t getDataSize(void)
	{
		return state == stPacketReady ? index : 0;
	}

	// Получение принятых данных
	//
	// data						возвращает  указатель на блок данных пакета во внутреннем буфере
	// destAddress 		возвращает адрес получателя
	// srcAddress 		возвращает адрес отправителя
	//
	// return					размер блока данных из header.dataSize
	uint16_t getRxDataPtr(uint8_t** data, uint16_t* destAddress, uint16_t* srcAddress)
	{
		if(state != stPacketReady) return 0;
		*destAddress = packet.packet.header.destAddress;
		*srcAddress  = packet.packet.header.srcAddress;
		*data 			 = packet.packet.data;
		return packet.packet.header.dataSize;
	}
	
	// Обработка принятого байта
	//
	// return
	//	0  ожидание начала пакета
	//  1  прием пакета
	//  2  принят пакет
	// -1  ошибка crc блока данных            
	// -2  ошибка формата заголовка
	// -3  чужой адрес получателя
	// -4  ошибка crc заголовка
	// -99 ошибка логики работы автомата
	int16_t rxHandler(uint8_t b)
	{          
		int16_t rc = 1;
		switch(state)
		{
			default: 
				rc = -99;
				start();
				break;
				
			case stPacketReady:				// пакет принят
				rc = 2; 
				break;

			case stRxData:		// прием данных
				packet.bytes[index++] = b;
				crc = UPDATE_CRC16(b, crc);     
				if(index == packet.packet.header.dataSize + sizeof(PacketHeader) + sizeof(uint16_t))
				{
					if(packet.packet.crc16 == crc)		// пакет принят
					{						
						state = stPacketReady;
						rc = 2;
					}
					else 																	// ошибка crc блока данных
					{
						start();
						rc = -1;
					}
				}        
				break;

			case stWait:
				if(b == kPacketPreambleB0) 	// первый байт преамбулы
				{
					packet.bytes[0] = b;
					state = stPreamble2;
				}       
				rc = 0;
				break;

			case stPreamble2:
				if(b == kPacketPreambleB1) 	// второй байт преамбулы
				{
					packet.bytes[1] = b;
					index = 2;
					crc = kPacketPreambleCRC16;
					state = stRxHeader; 
				}                                                                                    
				else 
					start();
				break;

			case stRxHeader:		// прием заголовка
				packet.bytes[index] = b;

				// подсчет crc заголовка, исключая поле crc16
				if(index < sizeof(PacketHeader) - 2)
					crc = UPDATE_CRC16(b, crc);

				index++;
				
				// принят заголовок, проверка crc и адреса приемника
				if(index == sizeof(PacketHeader))
				{
					if(packet.packet.header.dataSize > MaxLayer2DataSize)
					{
						start();
						rc = -2;
					}
					else
					{
						uint16_t address = packet.packet.header.destAddress;
						if(crc == packet.packet.header.crc16)
						{
							if(address == selfAddress  ||  address == broadcastAddress)
								state = stCrc0;			// адрес наш или широковещательный - продолжаем прием
							else  
							{
								start();
								rc = -3;
							}
						}
						else
						{  
							start();
							rc = -4;
						}
					}
				}
				break;

			case stCrc0:		// прием байта 0 crc данных
				packet.bytes[index++] = b;
				state = stCrc1;
				break;

			case stCrc1:		// прием байта 1 crc данных
				packet.bytes[index++] = b;
				state = stRxData;
				crc = kCrc16Init;				// инициализировать crc перед расчетом crc данных
				break;
		} 
		return rc;
	}
}; 

//-----------------------------------------------------------------------------
//
// Чтение прикладных сообщений из принятого пакета
//
class MessageReciever
{
protected:                                             
	PacketReciever*	pcktRcv;
	
	uint8_t*	data;				// указатель на пакет в буфере Layer2
	uint16_t	index,			// текущий индекс в rxData
						size;				// количество байт данных в rxData
	
public:
	MessageReciever(PacketReciever* p) :
		pcktRcv(p)
		{}


	// Получение данных от нижележащего уровня протокола
	// 
	// destAddress		адрес получателя
	// srcAddress			адрес отправителя
	//
	// return			количество байт данных в приемном буфере
	uint16_t readPacket(uint16_t* destAddress, uint16_t* srcAddress)
	{
		index = 0;
		return size = pcktRcv->getRxDataPtr(&data, destAddress, srcAddress);
	}
	

	// Возвращает количество байт данных в приемном буфере
	uint16_t	getDataSize(void) { return size > index  ?  size - index  :  0; }
	

	// Получение очередного сообщения из приемного буфера
	//
	// msgId			возвращает дентификатор сообщения
	// msg				возвращает адрес сообщения
	//
	// return			rcOk
	//        		rcNoData
	//          	rcInvalidId
	//          	rcInvalidSize
	rc_t getMessage(uint8_t* msgId, uint8_t** msg)
	{                 
		if(getDataSize() == 0) return rcNoData;

		uint16_t lsize;

		switch(data[index])
		{
			default: return rcInvalidId;
			case MsgParameterWrite:		lsize = sizeof(TMsgParameterWrite);	break;
			case MsgParameterRead:		lsize = sizeof(TMsgParameterRead);	break;
			case MsgParameterValue:		lsize = sizeof(TMsgParameterValue);	break;
			case MsgReadBlock:				lsize = sizeof(TMsgReadBlock);			break;
			
			case MsgAppType:                 
				lsize = sizeof(TMsgAppTypeHeader) + ((TMsgAppTypeHeader*)&data[index])->dataSize;
				break;
		}

		if(lsize > getDataSize()) return rcInvalidSize;
		
		*msgId 	= data[index];
		*msg 		= data + index;
		index  += lsize;
		return rcOk;
	}      
};		// MessageReciever


//-----------------------------------------------------------------------------
//
// Формирование пакета - занесение сообщений в выходной пакет и формирование
// заголовка пакета.
//
/* class MessageSender
{
	protected:                                             
		PacketReciever	*lr2Ptr;
		
		Packet		*packet;					// буфер для передаваемого пакета
		uint16_t	index;						// текущий индекс в packet.Packet.data
		
		uint16_t	maxTxAppSize;			// макс. размер прикладных данных в выходном пакете
		
	public:
		MessageSender(DataIOLayer2 *lr2) :
			lr2Ptr(lr2),
			maxTxAppSize(MaxLayer2DataSize)
			{}

		// Устанавливает макс. размер данных для исходящего пакета
		void setTxAppSize(uint16_t sz)
		{
			maxTxAppSize = sz;
		}

		uint32_t getTxAppSize(void)
		{
			return maxTxAppSize;
		}
				
		
		// Возвращает размер свободного места в выходном буфере
		uint16_t getFree(void) { return maxTxAppSize - index; }

		// Возвращает текущее число байт в выходном буфере 
		uint16_t getDataSize(void) { return index; }

		// Начать формирование выходного пакета
		void start(Packet* buffer)
		{                        
			index = 0;                                  
			packet = buffer;
		}
		
		// Добавить сообщение в пакет для передачи.
		//
		// msgPtr - указатель на структуру одного из типов:
		//          MsgParameterWrite, MsgParameterRead, MsgParameterValue, MsgUserType
		//          Для сообщений MsgParameter.. структура содержит всё сообщение,
		//          для MsgUserType - заголовок сообщения
		// data   - указатель на блок данных для UserType; может располагаться в памяти
		//          независимо от заголовка сообщения
		//
		// возврат:  0 - сообщение добавлено в пакет
		//          -1 - нет места в буфере
		//          -2 - неизвестный тип сообщения
		int16_t addMessage(uint8_t* msgPtr, uint8_t* data)
		{       
			uint16_t size;
			
			switch(*msgPtr)
			{
				default: return -2;
				
				case MsgParameterWrite:		size = sizeof(TMsgParameterWrite);	break;
				case MsgParameterRead:		size = sizeof(TMsgParameterRead);		break;
				case MsgParameterValue:		size = sizeof(TMsgParameterValue);	break;
				case MsgReadBlock:				size = sizeof(TMsgReadBlock);				break;
				
				case MsgAppType:
					size = sizeof(TMsgAppTypeHeader) + ((TMsgAppTypeHeader*)msgPtr)->dataSize;
					if(size > getTxBufferFree()) return -1;

					memcpy(txPacket->Packet.data + txIndex, msgPtr, sizeof(TMsgAppTypeHeader));
					txIndex += sizeof(TMsgAppTypeHeader);

					if(((TMsgAppTypeHeader*)msgPtr)->dataSize)
					{
						memcpy(txPacket->Packet.data + txIndex, data, ((TMsgAppTypeHeader*)msgPtr)->dataSize);
						txIndex += ((TMsgAppTypeHeader*)msgPtr)->dataSize;
					}
					return 0;
			}

			if(size > getTxBufferFree()) return -1;

			memcpy(txPacket->Packet.data + txIndex, msgPtr, size);
			txIndex += size;
			return 0;
		}

		// Завершение формирования пакета для передачи.
		// В пакет записывается длина данных и общая длина пакета и рассчитываются crc16.
		// Возвращает общий размер пакета.
		uint16_t finishPacket(uint8_t destAddress)
		{
			if(index)
			{
				packet->Packet.header.dataSize = index;
				lr2Ptr->finishTxPacket(destAddress, txPacket);
				index = 0;
				return sizeof(PacketHeader) + sizeof(uint16_t) + packet->Packet.header.dataSize;
			} 
			else return 0;
		}
};		// class MessageSender  */


//-----------------------------------------------------------------------------
//
// Передача пакета, содержащего одно сообщение
//
class PacketSender
{
protected:                                             
	TxInterface*	tx;
	uint16_t selfAddress, linkId;
	
public:
	PacketSender(TxInterface*	atx) :
		tx(atx)
		{}

	void configure(uint16_t aselfAddress, uint16_t alinkId)
	{
		selfAddress = aselfAddress;
		linkId = alinkId;
	}

	// Формирует заголовок пакета с сообщением msg и передает пакет в канал связи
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
	rc_t sendPacket(uint8_t* msg, uint8_t* data, uint16_t destAddress)
	{
		PacketHeader2	header;
		uint16_t msgSize, dataSize=0, txn;

		switch(*msg)
		{
			default: return rcInvalidId;
			
			case MsgParameterWrite:		msgSize = sizeof(TMsgParameterWrite);	break;
			case MsgParameterRead:		msgSize = sizeof(TMsgParameterRead);	break;
			case MsgParameterValue:		msgSize = sizeof(TMsgParameterValue);	break;
			case MsgReadBlock:				msgSize = sizeof(TMsgReadBlock);			break;
			
			case MsgAppType:
				msgSize  = sizeof(TMsgAppTypeHeader);
				dataSize = reinterpret_cast<TMsgAppTypeHeader*>(msg)->dataSize;
				break;
		}

		header.preamble 		= kPacketPreamble;
		header.srcAddress 	= selfAddress;
		header.destAddress 	= destAddress;
		header.dataSize			= msgSize + dataSize;
		header.crc16 			= calcBlockCRC16i(reinterpret_cast<uint8_t*>(&header), sizeof(PacketHeader)-sizeof(uint16_t), kCrc16Init);
		header.crc16data 	= calcBlockCRC16i(msg, msgSize, kCrc16Init);
		if(dataSize)
			header.crc16data = calcBlockCRC16i(data, dataSize, header.crc16data);

		if(sizeof(header) + msgSize + dataSize > tx->getFree(linkId))
			return rcNoFreeSpace;
		
		txn  = tx->write(linkId, reinterpret_cast<uint8_t*>(&header), sizeof(header));
		txn += tx->write(linkId, msg, msgSize);
		if(dataSize)
			txn += tx->write(linkId, data, dataSize);

		return sizeof(header) + msgSize + dataSize == txn ? rcOk : rcError;
	}
};		// PacketSender

};  	// namespace

#endif

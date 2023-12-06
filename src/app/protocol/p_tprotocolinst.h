// p_tprotocolinst.h                        
//


#ifndef __P_TPROTOCOLINST_H
#define __P_TPROTOCOLINST_H

#include "p_tprotocol.h"

class TProtocolInstance;

//
// Реализация обработчиков ситуаций при разборе/отправке пакетов в TProtocol
//
class TPacketHandlersInst : public TPacketProcessHandlers
{            
	private:
		uint8_t *txBuffer;

		DataIO::DataIOLayer3 	*layer3;
		TProtocol							*protocol;
		TProtocolInstance			*protocolInst;

	public:
		TPacketHandlersInst(uint8_t *ptxBuffer, DataIO::DataIOLayer3 *player3,
			                  TProtocol *pprotocol, TProtocolInstance *pprotocolInst) :
			txBuffer(ptxBuffer), layer3(player3), protocol(pprotocol), protocolInst(pprotocolInst) {} 

		TPacketHandlersInst() : txBuffer(0), layer3(0), protocol(0), protocolInst(0) {} 
			
		void install(uint8_t *ptxBuffer, DataIO::DataIOLayer3 *player3,
			           TProtocol *pprotocol, TProtocolInstance *pprotocolInst) 
		{                              
			txBuffer			= ptxBuffer;
			layer3 				= player3;
			protocol 			= pprotocol;
			protocolInst	= pprotocolInst;
		}
		
		virtual void onBeginRxPacketProcess(void);
		virtual void onEndRxPacketProcess(uint16_t src);
		virtual void onTxBufferFull(uint16_t src);
};                       


//
// Привязка TProtocol к прикладному уровню.
// В TProtocolInstance передаются интерфейсные объекты:
//   - TPacketHandlersInst	- обработчики разбора пакетов;
//   - TRxMessageHandler		- прикладной обработчик принятых сообщений;
//   - TLayer1TxInterface		- интерфейс передачи в канал связи.
//
class TProtocolInstance
{    
	private:
		DataIO::DataIOLayer2 	layer2;
		DataIO::DataIOLayer3 	layer3;
		TPacketHandlersInst		packetHandlersInst;        
		TProtocol							protocol;                           
		
		TRxMessageHandler			*rxMsgHandler;
		
		TLayer1TxInterface		*iLayer1Tx;
		
		uint8_t txBuffer[TProtocol::MaxPacketSize];
			
		uint16_t layer1Number;		// номер канала связи, используемого с данным обработчиком
 
	public:               
		TProtocolInstance(uint16_t alayer1Number) : layer1Number(alayer1Number) {}   
			
		inline TProtocol *getProtocol(void) { return &protocol; }
		
		inline uint8_t* getTxBuffer(void) { return txBuffer; }
		         
		//
		void install(TRxMessageHandler *prxMsgHandler, TLayer1TxInterface *piLayer1Tx)
		{
			rxMsgHandler	= prxMsgHandler;
			iLayer1Tx			= piLayer1Tx;

			layer3.install(&layer2);
			packetHandlersInst.install(txBuffer, &layer3, &protocol, this);
			protocol.install(&layer2, &layer3, &packetHandlersInst, rxMsgHandler);
		}
		
		//
		void configure(uint16_t aselfAddress, uint16_t abroadcastAddress, uint16_t arxTimeout);
		
		// обработка входящих данных от интерфейса связи с контролем таймаута
		// buffer	- буфер, содержащий входные данные
		// n			- количество байт для чтения из буфера  
		int16_t processInputData(TBuffer* buffer, uint16_t n);     
		
		// Начать формирование выходного пакета.
		void startTxPacket(void)
		{
			protocol.startTxPacket(txBuffer);
		}
		
	
		// Добавить сообщение в пакет для передачи.
		//
		// msgPtr - указатель на структуру одного из типов:
		//          MsgParameterWrite, MsgParameterRead, MsgParameterValue, MsgAppType
		//          Для сообщений MsgParameter.. структура содержит всё сообщение,
		//          для MsgUserType - заголовок сообщения
		// data   - указатель на блок данных для UserType; может располагаться в памяти
		//          независимо от заголовка сообщения
		//
		// возврат:  0 - сообщение добавлено в пакет
		//          -1 - нет места в буфере
		//          -2 - неизвестный тип сообщения
		int16_t addMessage(uint8_t* msgPtr, uint8_t* data);   
		
		// Передача исходящего пакета из layer3 в канал связи.
		// destAddr  - адрес получателя, =-1 - используется адрес отправителя из принятого 
		//             ранее сообщения                        
		// Возвращает кол-во переданных байт.
		uint16_t sendPacket(int16_t destAddr=-1);
		
		// Сброс счетчиков ошибок
		void resetErrors(void) { layer2.clearErrors(); }

		// Возвращает счетчик ошибок - см. DataIO::TErrors
		uint32_t getErrors(DataIO::TErrors code) { return layer2.getErrors((DataIO::TErrors)code); }
};

#endif


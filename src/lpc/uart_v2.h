// uart_v2.h
//
// ВНИМАНИЕ: в текущей реализации (03.2019) некорректно работает передача по RS485
//           при включенном FIFO - последний передаваемый байт пакета принимается как 0xFF.
//           В iss4-1 для обхода отключено FIFO для RS485.
//           
//
// target: Cortex
//                 
// 16.02.21 cp1
// Удалены аргументы install(), относящиеся к VIC.
//
// 10.09.15
//  - Реализована поддержка FIFO. 
//  - В объект передается указатель не rxHandler, а rxBuffer - запись в буфер
//    выполняется непосредственно в прерывании по приему.
//  - Добавлена настройка формата: parity/bits.
//  - В связи с пп. 1,2,3 изменены аргументы конструктора и init.
//  - Добавлена setupFifo.
//  - Из T_UART_CTS_RTS убран весь дублирующий код передачи с проверкой CS, вместо
//    этого в базовый класс T_UART добавлен флаг txEnabled, который разрешает 
//    передачу данных. В T_UART флаг всегда установлен, в T_UART_CTS_RTS::process
//    выполняется контроль CS и по нему устанавливается флаг.
//    Код передачи данных унифицирован и вынесен в transmit().
//
// 11.05.15 
//  - оптимизированы операции инкремента индексов, bufferSize может иметь 
//    произвольное значение (ранее только 2^N).
//

#ifndef __UART_H
#define __UART_H       

#define UART_VERSION	2			// реализация xx.09.15 с поддержкой FIFO

#include <port.h>
#include <pin.h>               
#include <tbuffer.h>

// настройка FIFO
#define UART_FIFO_OFF		0x00	// FIFO off
#define UART_FIFO_TL1		0x01	// Rx Trigger Level =1 character
#define UART_FIFO_TL4		0x41	//  4 characters
#define UART_FIFO_TL8		0x81	//  8 characters
#define UART_FIFO_TL14	0xc1	// 14 characters

#define UxLSR_THRE	  0x20		
#define UxLSR_TEMT	  0x40

namespace HAL
{
	class T_UART
	{
		protected:                         
			static const uint16_t RxFIFO_Size	= 16;
			static const uint16_t TxFIFO_Size	= 16;
			
			__REG32	*UxRBR,*UxTHR,*UxDLL,*UxDLM,*UxIER,*UxIIR,*UxFCR,
							*UxLCR,*UxLSR,*UxSCR,*UxACR,*UxICR,*UxFDR,*UxTER;
			
			TBuffer* rxBuffer;

			uint8_t* 	txBuffer;
			uint32_t 	baudrate, vicNumber;
			int16_t 	iwrite, iread, bufferSize;		// ВНИМАНИЕ: данные переменные должны быть знакового типа
			bool		txEnabled,										// разрешение передачи данных
							fifoEnabled;									// включен FIFO
	

			// Вызывается перед началом передачи
			virtual void onTransmit(void)			{ }
			
			// Вызывается при завершении передачи
			virtual void onTransmitEnd(void)	{ }

			inline void incrementIRead(void)  { iread++;  if(iread  >= bufferSize) iread = 0; }
			inline void incrementIWrite(void) { iwrite++; if(iwrite >= bufferSize) iwrite = 0; }
				
			// Запись блока в выходной буфер, затем необходимо инициировать передачу.
			uint16_t writeBlock(uint8_t* buffer, uint16_t n); 

			//			
			inline void transmit(void)
			{              
				if(txEnabled)    
				{
					if(fifoEnabled)
					{
						if(REG(UxLSR) & UxLSR_THRE)
						{
							uint16_t n = iread <= iwrite ? iwrite-iread : bufferSize+iwrite-iread;
							if(n > TxFIFO_Size) n = TxFIFO_Size;
							onTransmit();
							for(uint16_t i=0; i<n; i++)
							{                           
								REG(UxTHR) = txBuffer[iread];
								incrementIRead();
							}
						}
					}
					else if(REG(UxLSR) & UxLSR_TEMT)
					{
						onTransmit();
						REG(UxTHR) = txBuffer[iread];
						incrementIRead();
					} 
				}
			}
			
		public:      
			// parity
			static const uint16_t 
				P_EVEN	= 0x03,
				P_ODD		= 0x01,
				P_SPC		= 0x07,
				P_MRK		= 0x05,
				P_NONE	= 0x00,             
			// bits
				BIT_5		= 0x00,
				BIT_6		= 0x01,
				BIT_7		= 0x02,
				BIT_8		= 0x03;
			      
			T_UART(uint8_t* aTxBuffer, uint16_t size, TBuffer* aRxBuffer) :
				rxBuffer(aRxBuffer),
				txBuffer(aTxBuffer),
        iwrite(0),
        iread(0),
				bufferSize(size),
				txEnabled(true),
				fifoEnabled(false)
			{}
				
			void install(__REG32* baseAddress);
	
			void setBaud(uint32_t clk, uint32_t baudrate, uint16_t mulval=0, uint16_t divaddval=0);
			
			inline uint32_t getBaud(void) { return baudrate; }
			
			void init(uint16_t parity=P_NONE, uint16_t bits=BIT_8);
			
			void setupFIFO(uint32_t fifoCtrl);
			
			// сброс индексов чтения/записи выходного буфера
			void flush(void) { iwrite = iread = 0; }
	
			// возвращает объем свободного места в выходном буфере, байт    
	    inline uint16_t free(void)
		  {
				return iread > iwrite ?	iread-iwrite-1 : bufferSize+iread-iwrite-1;
			}

			//	    
	    inline uint16_t write(uint8_t c)
	    {
				if(!free()) return 0;
				txBuffer[iwrite] = c;
				incrementIWrite();
				transmit();
				return 1;
			}

	    uint16_t write(uint8_t* buffer, uint16_t size);

#if !defined (__clang__) 
	#pragma diag_suppress 550
#endif

			inline void irqHandler(void)
			{              
        uint32_t t;
				switch(REG(UxIIR) & 0x0f)
				{
					case 0x4:  // Receive data available
					case 0xc:  // Character time out indicator interrupt (CTI)
						if(fifoEnabled)
						{
							uint8_t rxbuf[RxFIFO_Size];
							uint16_t i=0; 
							do
							{
								rxbuf[i++] = REG(UxRBR);			
							}while(REG(UxLSR) & 0x01  &&  i < RxFIFO_Size); 
	    				rxBuffer->write(rxbuf, i);
						}
						else rxBuffer->write(REG(UxRBR));
						break;

					case 0x2:  // THRE interrupt
						if(iread != iwrite)    
						{
							if(txEnabled)    
							{
								if(fifoEnabled)
								{
									if(REG(UxLSR) & UxLSR_THRE)
									{
										uint16_t n = iread <= iwrite ? iwrite-iread : bufferSize+iwrite-iread;
										if(n > TxFIFO_Size) n = TxFIFO_Size;
										for(uint16_t i=0; i<n; i++)
										{
											REG(UxTHR) = txBuffer[iread];
											incrementIRead();
										}
									}
								}
								else
								{
									REG(UxTHR) = txBuffer[iread];
									incrementIRead();
								} 
							}
						}
						else onTransmitEnd();
						break;
			      
					case 0x6:  // Receive line status interrupt (RDA)
						do{ t = REG(UxRBR);	}	while(REG(UxLSR) & 1) ;
						break;

					default:
						break;
				}
			} 
	};

	//*******************************************************
	// 
	// UART с поддержкой аппаратного управления потоком.
	// Активный уровень CTS/RTS - 0.
	// Состояние CTS анализируется в обработчике прерывания 
	// от передатчика - если 1, то запись данных в выходной 
	// буфер не производится. Периодически управляющей программой
	// должен вызываться метод process, который проверяет состояние
	// CTS и выходного буфера - если CTS==0, в выходном буфере
	// есть данные и передатчик UART свободен, записывает данные
	// в буфер передатчика.
	// Принимаемые данные передаются во внешний обработчик, который 
	// должен управлять сигналом RTS по состоянию своего буфера:
	// setRTS/clrRTS - UART готов/не готов к приему данных.
	//
	class T_UART_CTS_RTS : public T_UART
	{
		protected:
			Pin		pCTS, pRTS;	
		
		public:
//			T_UART_CTS_RTS(uint8_t* aTxBuffer, uint16_t size, Pin cts, Pin rts) :
			T_UART_CTS_RTS(uint8_t* aTxBuffer, uint16_t size, TBuffer* aRxBuffer, Pin cts, Pin rts) :
				T_UART(aTxBuffer, size, aRxBuffer),
				pCTS(cts),
				pRTS(rts)
				{
					pRTS.set();
					pRTS.out();
				}

	    // RTS active low
	    inline void setRTS(void)   { pRTS.clear(); }
	    inline void clearRTS(void) { pRTS.set(); }
	    
	    //
	    inline void process(void)
		  { 
		  	bool t = txEnabled;
				txEnabled = pCTS.get() == 0 ? true : false;
				if(!t  &&  txEnabled  &&  iread != iwrite) transmit();
			} 
		};
};			// HAL
    
#undef TEMT

#endif	// __UART_H


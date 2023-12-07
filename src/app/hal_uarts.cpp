// hal_uarts.cpp                     
//
// UART0			RS232/ISP  Консоль
// UART1			RS485      локальный
// UART2			RS485 ISO 
//
// UART2 используется как RS485 при определении UART2_AS_RS485.


#include <constrinput.h>
#include <uart_rs485_v2.h>
#include <tx_interface.h>
#include "hal.h"
#include "config/defines.h"
#include "config/hal_io_defines.h"
#include "protocol.h"  
#include "debug.h"  


// UART fractional divider:  FPCLK = 115200 * N
#define UART_MULVAL				 0
#define UART_DIVADDVAL		 0


//*****************************************************************************
//                       Организация вывода на STDOUT
//*****************************************************************************

namespace HAL
{                 
	extern T_UART						UART0;                                                       
	extern T_UART_RS485 		UART1;
#ifdef UART2_AS_RS485
	extern T_UART_RS485 		UART2;
#endif
}

// вывод символа на stdout
extern "C" void __putc(const char c)
{              
	while(HAL::UART0.write(c) == 0);
}

// вывод строки на stdout
extern "C" void __puts(const char* s)
{             
	uint16_t n, size;
	uint8_t *p;
	for(size=0, p=(uint8_t*)s; *p; size++) p++;
	p = (uint8_t*)s;
	
	while(size)
	{
		n = HAL::UART0.write(p, size);
		p += n; size -= n;
	}           
	return;
} 

//*****************************************************************************
//                           HAL UARTs data
//*****************************************************************************

namespace HAL
{                         
	// физические буферы для данных UART - размещение в общей RAM
	uint8_t				bufferT0[UART0_TX_BUFFER_SIZE],
								bufferR0[UART0_RX_BUFFER_SIZE],
								bufferT1[UART1_TX_BUFFER_SIZE],				
								bufferR1[UART1_RX_BUFFER_SIZE];

	TBuffer uart0RxBuffer(bufferR0, UART0_RX_BUFFER_SIZE);		// приемный буфер UART0
	TBuffer uart1RxBuffer(bufferR1, UART1_RX_BUFFER_SIZE);		// приемный буфер UART1

 	T_UART 				UART0(bufferT0, UART0_TX_BUFFER_SIZE, &uart0RxBuffer);
	T_UART_RS485	UART1(bufferT1, UART1_TX_BUFFER_SIZE, &uart1RxBuffer, 1, Pin(DE1_BASE, DE1_BIT));

#ifdef UART2_AS_RS485
	uint8_t				bufferT2[UART2_TX_BUFFER_SIZE],				
								bufferR2[UART2_RX_BUFFER_SIZE];

	TBuffer UART2RxBuffer(bufferR2, UART2_RX_BUFFER_SIZE);		// приемный буфер UART2
	T_UART_RS485	UART2(bufferT2, UART2_TX_BUFFER_SIZE, &UART2RxBuffer, 1, Pin(DE2_BASE, DE2_BIT));
#endif

};		// HAL

//*****************************************************************************
//                            IRQ handlers
//*****************************************************************************

extern "C" void UART0_IRQHandler(void)
{
	NVIC_ClearPendingIRQ(UART0_IRQn);
	HAL::UART0.irqHandler();  
  return;
} 

extern "C" void UART1_IRQHandler(void)
{
	NVIC_ClearPendingIRQ(UART1_IRQn);
	HAL::UART1.irqHandler();  
  return;
} 

#ifdef UART2_AS_RS485
extern "C" void UART2_IRQHandler(void)
{                 
	NVIC_ClearPendingIRQ(UART2_IRQn);
	HAL::UART2.irqHandler();  
  return;
} 
#endif


//*****************************************************************************
//                           HAL UARTs public
//*****************************************************************************
namespace HAL
{                              
//
void initUARTs(void)
{
 	UART0.install((__REG32*)LPC_UART0_BASE);
 	UART0.init();
	UART0.setBaud(FPCLK, UART0_BAUD, UART_MULVAL, UART_DIVADDVAL);  
	NVIC_SetPriority(UART0_IRQn, 10); 
	NVIC_EnableIRQ(UART0_IRQn);

 	UART1.install((__REG32*)LPC_UART1_BASE);
 	UART1.init();
	UART1.setBaud(FPCLK, UART1_BAUD, UART_MULVAL, UART_DIVADDVAL);  
	NVIC_SetPriority(UART1_IRQn, 9); 
	NVIC_EnableIRQ(UART1_IRQn);

#ifdef UART2_AS_RS485
 	UART2.install((__REG32*)LPC_UART2_BASE);
 	UART2.init();
	UART2.setBaud(FPCLK, UART2_BAUD, UART_MULVAL, UART_DIVADDVAL);  
	NVIC_SetPriority(UART2_IRQn, 7); 
	NVIC_EnableIRQ(UART2_IRQn);
#endif
}   

//                            
// Установка скорости UART
// num		номер UART 0..3
// baud		скорость, бит/с
//
void setUART_Baud(uint16_t num, uint32_t baud)
{	                                                     
	disable();
	switch(num)
	{
		default: break;
		case 0:	UART0.setBaud(FPCLK, baud, UART_MULVAL, UART_DIVADDVAL);  
		case 1:	UART1.setBaud(FPCLK, baud, UART_MULVAL, UART_DIVADDVAL);  
#ifdef UART2_AS_RS485
		case 2:	UART2.setBaud(FPCLK, baud, UART_MULVAL, UART_DIVADDVAL);  
#endif
	}
	enable();
}

//
uint16_t writeUART0(uint8_t* data, uint16_t size) { return UART0.write(data, size); }
uint16_t writeUART1(uint8_t* data, uint16_t size) { return UART1.write(data, size); }
#ifdef UART2_AS_RS485
uint16_t writeUART2(uint8_t* data, uint16_t size) { return UART2.write(data, size); }
#endif


//
// Обработка входящих данных 
//
static inline void processRxData(TBuffer* buffer, uint16_t limit, uint16_t id)
{
	uint16_t n = buffer->dataSize();
	if(n > limit)				// workaround возможной ошибки чтения размера данных в буфере
	{
		n = buffer->dataSize();
		if(n > limit)
		{
			buffer->flush(); 
			n = 0;
		}
	}
	
	if(n)
//    Protocol::processInputData(buffer, n, id);             
    protocol::processInputData(buffer, n);
}

//
void processUARTs(void)
{       
	// UART0 -> conio
	while(uart0RxBuffer.dataSize())	cprocbyte(uart0RxBuffer.read());

	processRxData(&uart1RxBuffer, UART1_RX_BUFFER_SIZE, LINK_ID_RS485);
#ifdef UART2_AS_RS485
	processRxData(&UART2RxBuffer, UART2_RX_BUFFER_SIZE, LINK_ID_RS485_2);
#endif

	// эхо
//	if(uart1RxBuffer.dataSize()) { uint8_t b = uart1RxBuffer.read(); writeUART1(&b, 1); }  
//	if(UART2RxBuffer.dataSize()) { uint8_t b = UART2RxBuffer.read(); writeUART2(&b, 1); }  
}        

};    // namespace


//*****************************************************************************
//                              TxInterface
//*****************************************************************************

// Интерфейс передачи в канал связи. Используется в модуле обработки протокола.

// Передача данных из buffer в канал связи
// size     	кол-во байт для передачи
// forceTx  	немедленная передача 
// Возвращает кол-во переданных байт
uint16_t TxInterface::write(uint16_t id, uint8_t *buffer, uint16_t size, bool forceTx)
{
	switch(id)
	{
		default: return 0;
		case LINK_ID_RS232:	return HAL::writeUART0(buffer, size);
		case LINK_ID_HI_IO:
		case LINK_ID_RS485:	return HAL::writeUART1(buffer, size);
	}
}

// Возвращает кол-во свободных байт в выходном буфере
uint16_t TxInterface::getFree(uint16_t id)
{
	switch(id)
	{
		default: return 0;
		case LINK_ID_RS232:	return HAL::UART0.free();
		case LINK_ID_HI_IO:
		case LINK_ID_RS485:	return HAL::UART1.free();
	}
}

// Сброс выходного буфера
void TxInterface::reset(uint16_t id)
{
	switch(id)
	{
		default: break;
		case LINK_ID_RS232:	return HAL::UART0.flush();
		case LINK_ID_HI_IO:
		case LINK_ID_RS485:	return HAL::UART1.flush();
	}
}

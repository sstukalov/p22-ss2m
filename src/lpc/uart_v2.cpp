// uart_v2.cpp
//
// target: Cortex
//         
// 16.11.10
// Модификация под Cortex - в модуле UART не выполняются обращения к
// NVIC - разрешение прерываний и установку приоритета выполнять в HAL
//
// 19.01.12
// В setBaud добавлено чтение LSR для сброса имеющихся флагов состояния.
//
// 11.05.15 
// Оптимизирована write(buffer).   
//
// 01.09.15 Запись блока вынесена в writeBlock      
//
// 10.09.15 Доработки по поддержке FIFO и т.д. - см. uart_v2.h
//

#include <port.h>
#include <uart_v2.h>
#include <string.h>

// маски битов в регистрах
#define Ux_DLAB			(1<<7)
#define Ux_SBS			(1<<2)
#define Ux_PE				(1<<3)
#define Ux_RDAIE	 	(1<<0)
#define Ux_THREIE		(1<<1)

namespace HAL
{
	void T_UART::install(__REG32* base)
	{           
		UxRBR = base;
		UxTHR = base;
		UxDLL = base;
		UxDLM = base + 1;
		UxIER = base + 1;
		UxIIR = base + 2;
		UxFCR = base + 2;
		UxLCR = base + 3;
		UxLSR = base + 5;
		UxSCR = base + 7;
		UxACR = base + 8;
		UxICR = base + 9;
		UxFDR = base + 10;
		UxTER = base + 12;                       
	}
	
	//
	void T_UART::setBaud(uint32_t clk, uint32_t aBaudrate, uint16_t mulval, uint16_t divaddval)
	{
		uint16_t divisor;
		
		baudrate  = aBaudrate;
		
		if(mulval>0 && divaddval>0)
		{
			// +8 - округление до ближайшего целого
			divisor = (clk*((uint32_t)mulval)/(mulval+divaddval)/baudrate+8)/16;
	  	REG(UxFDR) = (mulval<<4) | divaddval;		// fractional divider
		}    
		else divisor = clk/(baudrate*16L);

	  REG(UxLCR) |= Ux_DLAB;
  	REG(UxDLL) = divisor & 0x00ff;
	  REG(UxDLM) = (divisor >> 8) & 0x00ff;
	  REG(UxLCR) &= ~Ux_DLAB;  

		volatile uint32_t regVal = REG(UxLSR);   /* clear status register      */
	}

  
  //
	void T_UART::init(uint16_t parity, uint16_t bits)
	{
		flush();
		
	  REG(UxFCR) = UART_FIFO_OFF;
	  
	  //Set mode  U0LCR.DLAB = 0
		REG(UxLCR) = bits | (parity << 3);			// 1 stop bit
	  
	  //Enable UART interrupts
	  REG(UxIER) = Ux_RDAIE | Ux_THREIE; 			//Enable byte received interrupt
	  																				//Enable tx buf empty interrupt
	}


	//
	void T_UART::setupFIFO(uint32_t fifoCtrl)
	{                               
	  REG(UxFCR) = fifoCtrl & 0x000000c1;	// Tx/Rx FIFO reset; FIFO enable
	  fifoEnabled = fifoCtrl > 0 ? true : false;
	}
	

	//
/*	uint16_t T_UART::writeBlock(uint8_t* buffer, uint16_t n)
	{
  	uint16_t lim, n1 = free() > n ? n : free();
  	if(iwrite + n1  <  bufferSize)               
  	{
			for(lim=iwrite+n1; iwrite<lim; iwrite++)	txBuffer[iwrite] = *buffer++;
			if(iwrite == bufferSize) iwrite = 0;
		}
    else
    {
			lim = n1-(bufferSize-iwrite);
			for(; iwrite<bufferSize; iwrite++)		txBuffer[iwrite] = *buffer++;
			for(iwrite=0; iwrite<lim; iwrite++)		txBuffer[iwrite] = *buffer++;
    } 
		return n1;
	} */
	uint16_t T_UART::writeBlock(uint8_t* buf, uint16_t n)
	{
  	uint16_t n1 = free() > n ? n : free();
  	if(iwrite + n1  <  bufferSize)               
  	{
			memcpy(txBuffer + iwrite, buf, n1);
			iwrite += n1;
		}
    else
    {                      
    	uint16_t d = bufferSize - iwrite;
			memcpy(txBuffer + iwrite, buf,     d);
			memcpy(txBuffer,          buf + d, n1 - d);
			iwrite = n1 - d;				
    }
		return n1;
	}

	//
	uint16_t T_UART::write(uint8_t* buffer, uint16_t n)
	{
  	uint16_t n1 = writeBlock(buffer, n);
		transmit();
		return n1;
	}

};		// HAL
 

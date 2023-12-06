// port.h
// target: LPC17xx

#ifndef PORT_H
#define PORT_H

#ifdef __cplusplus
   extern "C" {
#endif

#include <LPC17xx.h>  
#include <system_LPC17xx.h>
#include <core_cm3.h>

//-----------------------------------------------------------------------------
//                           Compiler specific
//-----------------------------------------------------------------------------

#define enable()	__enable_irq();
#define disable()	__disable_irq();

		 
//-----------------------------------------------------------------------------
//                               Types
//-----------------------------------------------------------------------------

typedef volatile unsigned long __REG32;            // access to MCU registers

#define REG(a)	(*(volatile unsigned long*)(a))     // access to MCU registers


//-----------------------------------------------------------------------------
//                                Core
//-----------------------------------------------------------------------------

// System clock
#define FCCLK		SystemCoreClock

//-----------------------------------------------------------------------------
//                               FLASH
//-----------------------------------------------------------------------------

// IAP
#define IAP_CLK            FCCLK
#define IAP_LOCATION		   0x1FFF1FF1		   // IAP entry point - bit0=1 - THUMB mode
 

// Flash information block - contain application service data: image CRC, etc.
//#define FLASH_INFO_BLOCK_ADDRESS	0x00040200		   

#ifdef __cplusplus
   }
#endif

#endif      // PORT_H

// hal.h
//
// project: reg3km
// pcb: ss2m-ctrl
// mcu: LPC1768

#ifndef HAL_H
#define HAL_H

#include <port.h>

//#include "config/defines.h"
//#include "config/hal_io_defines.h"
#include <ssp.h>
#include <adc.h>
//#include <rtc.h>
#include <pin.h>

//*****************************************************************************
//                           Timing defines
//*****************************************************************************

#define FCCLK		SystemCoreClock
#define FPCLK  	(FCCLK/4)

#define  NOW      TICKS
#define  now      TICKS
#define  TICKS		(HAL::ticks)

#define TICKS_US					 100UL		// период тика, мкс
#define CLCK_T					 10000UL		// ticks per second
//#define MS_TO_TICKS(ms)		(((unsigned long)(ms))*1000UL/TICK_US)
#define MS_TO_TICKS(ms)		((uint32_t)(ms)*10)
#define TICKS_TO_MS(t)		(t/10)

//*****************************************************************************
namespace HAL 
{                                             
	extern volatile uint32_t timestamp;		// таймер синхронизации данных измерения

	extern volatile uint32_t ticks;				// system ticks counter
	extern uint32_t clck_t;								// ticks per second constant

	//---- variables ------------------------------------------------------------

//	extern T_LPC1xxx_RTC 	RTC;
	extern SSP						SSP0, SSP1;		// SPI для внешних АЦП					
	
	extern 	Pin	pARdy;			  					// АЦП:RDY

	// Устанавливается при выполнении синхронизации по внешнему сигналу.
	// Одновременно сбрасывается timestamp.
	extern volatile bool	extSyncFlag;		


	//---- hal.cpp --------------------------------------------------------------
	void process(void);
	void init(void);
	void reset(void);
	void strobeWDT(void);
	
	#ifndef HAL_BASE_H
	// ticks difference    
	inline uint32_t difftime(uint32_t ticks1, uint32_t ticks2)
	{
		if(ticks2 >= ticks1) return ticks2 - ticks1;
		else return ticks2 + (0xffffffff - ticks1);
	}                 

	#define TIMEOUT(timer, msec)		(HAL::difftime((timer), now) >= MS_TO_TICKS(msec))
#endif

	// Получение флага внешней синхронизации
	inline bool getExtSyncFlag(void) { return extSyncFlag; } 

	// Сброс флага внешней синхронизации почле обработки
	inline void clearExtSyncFlag(void) { extSyncFlag = false; } 

	// пуск таймера для обслуживания процесса записи в EEPROM
	// return: true  - Ok
	//         false - выполняется запись
 	bool startEepromWrite(void);

	// Обслуживание timer1 - тактовая частота АЦП
	void initTimer1(void);
  uint32_t timer1SetF(uint32_t f);
  void timer1Start(void);
  void timer1Stop(void); 
  inline uint32_t timer1GetFpclk(void) { return FPCLK; }

  // Включение/выключение питания SD card
  void setSD_CardPwr(bool on);    

	// управление сигналом /SYNC внешних АЦП
	// s - физический уровень сигнала - 0/1 (активный уровень сигнала - 0)
	void setADC_Sync(bool s);
	
	//---- hal_uarts.cpp --------------------------------------------------------
	void initUARTs(void);
	void processUARTs(void);
	uint16_t writeUART0(uint8_t* data, uint16_t size);
	uint16_t writeUART1(uint8_t* data, uint16_t size);
	uint16_t writeUART2(uint8_t* data, uint16_t size);
};

#endif    // HAL

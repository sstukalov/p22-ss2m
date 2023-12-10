// hal.cpp
//
// project: reg3km
// pcb: ss2m-ctrl
// mcu: LPC1768
//
// Вариант для ввода данных с АЦП по прерываниям:
// - P2.13 конфигурирован как EINT3
//
// Использование периферии в проекте:
// UART0		- RS232
// UART1		- RS485  локальный
// UART2		- RS485 ISO - синхронизация
// Timer1		- MAT1.1 тактовая частота для АЦП
// SSP0			ввод с АЦП платы П2-1
// SSP1     ввод с АЦП платы П2-2 или SD card

#include <putx.h>

#include "hal.h"
#include "periphery/eeprom1.h"
#include "periphery/sd.h"
#include "softtimers.h"
//#include "types.h"
#include "config/defines.h"
#include "config/hal_io_defines.h"


//*****************************************************************************
//                                 DEFINES
//*****************************************************************************

//#define SSP_CONFIG	(SSP_08BITS | SSP_FF_SPI | SSP_CPOL0 | SSP_CPHA0)			// для программного ввода данных
#define SSP_CONFIG	(11 | SSP_FF_SPI | SSP_CPOL0 | SSP_CPHA0)			// для ввода данных с АЦП по прерываниям - длина слова 12 бит


namespace HAL
{
//*****************************************************************************
//                                MCU pins
//*****************************************************************************

PinOut	pEWDT(EWDT_BASE, EWDT_BIT, true, 1),								// ext WDT clear
				pnSDPwrOn(nSDCPWRON_BASE, nSDCPWRON_BIT, true, 1),	// SD card pwr on
				pASync(ASYNC_BASE, ASYNC_BIT, true, 1);							// АЦП:SYNC

#if ADC_N == 2
PinOut	pASync2(ASYNC2_BASE, ASYNC2_BIT, true, 1);					// АЦП2:SYNC
#endif

#ifdef UART2_AS_EXT_SYNC
// При использовании UART2 как входа синхронизации, выход Txd2 установить в 0
PinOut	pTxd2(TXD2_BASE, TXD2_BIT, true, 0);
Pin			pExtSync(EXTSYNC_BASE, EXTSYNC_BIT);			// ExtSync input
#endif	

Pin			pSDebug(SDBG_BASE, SDBG_BIT);			  			// ISP/debug jumper, active=0


//*****************************************************************************
//                               variables
//*****************************************************************************

volatile uint32_t timestamp;		// таймер синхронизации данных измерения

volatile uint32_t ticks;				// system ticks counter
uint32_t clck_t;								// ticks per second constant

volatile uint32_t	timer1PeriodClocks, timer1Ticks, timer1Sync=0;

	// Устанавливается при выполнении синхронизации по внешнему сигналу.
	// Одновременно сбрасывается timestamp.
volatile bool	extSyncFlag = false;


#ifdef UART2_AS_EXT_SYNC
uint32_t	extSyncTimer;					// отсчет дительности активного уровня сигнала внешней синхронизации
#endif  

//T_LPC1xxx_RTC 	RTC;
SSP							SSP0(LPC_SSP0_BASE);			// SPI для АЦП платы П2-1
SSP							SSP1(LPC_SSP1_BASE);			// SPI для АЦП платы П2-2
};

//*****************************************************************************
//  IRQ handlers: tick timer, ..
//*****************************************************************************

//
// Обслуживание soft timers
//
inline void tickHook(void)
{
	for (int i = 0; i < SOFT_TIMERS_NUM; i++)
		if (Timers[i].active)
			if (Timers[i].ticks-- == 0)
			{
				Timers[i].active = 0; // сбросить до вызова handler, т.к. handler может перезапускать таймер
				if (Timers[i].handler)
					Timers[i].handler(); // перезапускать таймер
			}
}


//
// Обработчик сигнала внешней синхронизации.
// Выполняет отсчет длительности активного уровня сигнала.
// 
inline void processExtSync(void)
{
	#ifdef UART2_AS_EXT_SYNC
	if(HAL::pExtSync.get() != EXT_SYNC_ACTIVE_LEVEL)
		HAL::extSyncTimer = 0;
	else 
		HAL::extSyncTimer++;
	#endif
}


//
extern "C" void SysTick_Handler(void)
{
	//		static uint16_t tmscnt=0;
	HAL::ticks++;
	/*  	if(++tmscnt == 1000/TICKS_US)
		{
			HAL::timestamp++;
			tmscnt = 0;
		}  */
	HAL::timestamp++;
	tickHook();
	processExtSync();
	return;
}


#ifdef UART2_AS_EXT_SYNC
//
// EINT1 - вход внешней синхронизации
//
extern "C" void EINT1_IRQHandler(void)
{
	LPC_SC->EXTINT = (1 << 1);					// clear EINT1 flag

	// При длительности импульса в допустимых пределах - отработать синхронизацию
	if(HAL::extSyncTimer >= EXT_SYNC_MIN_T  &&  HAL::extSyncTimer <= EXT_SYNC_MIN_T)
	{
		HAL::timestamp = 0;				// сбросить timestamp
		HAL::extSyncFlag = true;	// установить флаг выполнения ExtSync
	}

	NVIC_ClearPendingIRQ(EINT1_IRQn);
	return;
} 
#endif


//*****************************************************************************
//                                  HAL
//*****************************************************************************
namespace HAL
{
//*****************************************************************************
//             TIMER1 - формирование тактовой частоты АЦП
//*****************************************************************************

void initTimer1(void)
{
	LPC_TIM1->TCR = 0;						// Disable timer
	LPC_TIM1->PR = 0;							// Prescaler is set to no division.
	LPC_TIM1->MR1 = FPCLK/1000/2;	// сразу после старта установить 1000 Гц
	LPC_TIM1->MCR = 0x10;					// Reset on MR1, no interrupt
	LPC_TIM1->CCR = 0;						// Capture is disabled.
	LPC_TIM1->EMR = 0xc0;					// 0x0000 1100 0000 - toggle MATCH1.1
}

void timer1Start(void) { LPC_TIM1->TCR = 1; }

void timer1Stop(void)  { LPC_TIM1->TCR = 0; }

uint32_t timer1SetF(uint32_t f)
{
	if(f < 2) f = 2;
	uint32_t d = timer1GetFpclk()/f/2;
	LPC_TIM1->TC = 0;
	LPC_TIM1->MR1 = d-1;

	SSP0.fastSetup(SSP_CONFIG, d*2);
#if ADC_N == 2
	SSP1.fastSetup(SSP_CONFIG, d*2);
#endif
	return timer1GetFpclk()/d/2;
}


//*****************************************************************************
//                                   misc.
//*****************************************************************************
//
//  Reset Watchdog Timer
//
void strobeWDT(void)
{
	static bool ewdtst;
/*		disable();	WDFEED = 0xaa;	WDFEED = 0x55;	enable(); */
	ewdtst ^= 1;
	if(ewdtst) 	pEWDT.clear();
	else				pEWDT.set();
}

//
//  Reset MCU
//
void reset()
{
	NVIC_SystemReset();
	while(1);
}

//
// EEPROM write support
//
void EEPROMTimerHandler(void)
{
	EEPROMtimeSlice();

	int r = awaitWriteEEPROM();
	if(r == 0) startTimer(EEPROM_TIMER_ID, EEPROM_TIMER_INTERVAL);
}

// return: true  - Ok
//         false - выполняется запись
bool startEepromWrite(void)
{
	if(isTimerActive(EEPROM_TIMER_ID) != 0) return false;
	initTimer(EEPROM_TIMER_ID, EEPROMTimerHandler);
	startTimer(EEPROM_TIMER_ID, EEPROM_TIMER_INTERVAL);
	return true;
}

//
// Обработчик SD Card soft timer
//
/* void SDCARDTimerHandler(void)
{
	disk_timerproc();
	startTimer(SDCARD_TIMER_ID, SDCARD_TIMER_INTERVAL);
} */

//*****************************************************************************
//                             ИНИЦИАЛИЗАЦИЯ
//*****************************************************************************

//
void initSystem(void)
{
	SystemInit();
	SysTick_Config(SystemCoreClock/CLCK_T);

	// PINSELx: pin function select  ------------------------------------------
	LPC_PINCON->PINSEL0 = 0x00028050;		// 00000000 00000010 10000000 01010000
									// b0:  P0.0:         P0.1:         P0.2:TXD0     P0.3:RXD0
									// b1:  P0.4:         P0.5:         P0.6:         P0.7:SCK1
									// b2:  P0.8:MISO1    P0.9:         P0.10:        P0.11:
									// b3:  P0.12         P0.13:        P0.14         P0.15:

	LPC_PINCON->PINSEL1 = 0x01400000;		// 00000001 01000000 00000000 00000000
									// b0:  P0.16:        P0.17:        P0.18:        P0.19:
									// b1:  P0.20:        P0.21:        P0.22:        P0.23:
									// b2:  P0.24:        P0.25:        P0.26:        P0.27:SDA0
									// b3:  P0.28:SCL0    P0.29:        P0.30:        P0.31:

	LPC_PINCON->PINSEL3 = 0x000CC300;		// 00000000 00001100 11000011 00000000
									// b0:  P1.16:        P1.17:        P1.18:        P1.19:
									// b1:  P1.20:SCK0    P1.21:        P1.22:        P1.23:MISO0
									// b2:  P1.24:        P1.25:MAT1.1  P1.26:        P1.27:
									// b3:  P1.28:        P1.29:        P1.30:        P1.31:

	uint32_t psel4;

#if ADC_N == 2
	psel4 = 0x0500000A;		// 00000101 00000000 00000000 00001010
									// b0:  P2.0:TXD1     P2.1:RXD1     P2.2:         P2.3:
									// b1:  P2.4:         P2.5:         P2.6:         P2.7:
									// b2:  P2.8:         P2.9:         P2.10:        P2.11:
									// b3:  P2.12:EINT2   P2.13:EINT3   -----         ------
#else
	psel4 = 0x0400000A;		// 00000100 00000000 00000000 00001010
									// b0:  P2.0:TXD1     P2.1:RXD1     P2.2:         P2.3:
									// b3:  P2.12         P2.13:EINT3   -----         ------
#endif		

#ifdef UART2_AS_RS485				// Установить дополнительные биты для UART2
	psel4 |= 0x000A0000;		// 00000000 00001010 00000000 00000000
									// b2:  P2.8:TXD2     P2.9:RXD2         P2.10:        P2.11:
#endif

#ifdef UART2_AS_EXT_SYNC		// Установить дополнительные биты для EINT1
	psel4 |= 0x00400000;		// 00000000 01000000 00000000 00000000
									// b2:  P2.8:         P2.9:             P2.10:        P2.11:EINT1
#endif
	
	LPC_PINCON->PINSEL4 = psel4;

//		LPC_PINCON->PINMODE2 = 0x002A0000;	// no pullup/pulldown at AI1/AI2/AI3
//		LPC_PINCON->PINMODE2 = 0xa0000000;	// no pullup/pulldown at AI4 AI5
}


#ifdef UART2_AS_EXT_SYNC
//
// Инициализация EINT1 - обработчик внешнего сигнала синхронизации
//
void setupEINT1(void)
{
	NVIC_DisableIRQ(EINT1_IRQn);
	
	LPC_SC->EXTINT 		|= (1 << 1);				// clear EINT1 flag
	LPC_SC->EXTMODE 	|= (1 << 1);				// EINT1 edge sensitive

	// Синхронизация выполняется по заднему фронту сигнала.
	// Active level 1  ->  INT is falling-edge sensitive
	// Active level 0  ->  INT is rising-edge sensitive
#if EXT_SYNC_ACTIVE_LEVEL == 0
	LPC_SC->EXTPOLAR 	|= (1 << 1);				// riding-edge sensitive
#endif
	
	NVIC_SetPriority(EINT1_IRQn, 4); 
	NVIC_EnableIRQ(  EINT1_IRQn);                            
}
#endif


//*****************************************************************************
//                              HAL public
//*****************************************************************************
//
void init(void)
{
	initSystem();

	initTimer1();
	initUARTs();
	SSP0.setup(SSP_CONFIG, FPCLK/128000);
#if ADC_N == 2
	SSP1.setup(SSP_CONFIG, FPCLK/128000);
#endif

#ifdef UART2_AS_EXT_SYNC
setupEINT1();
#endif

//		RTC.init(1);
	enable();
	return;
}

// состояние переключателя отладочного режима
// true - On
bool getSDebug(void)
{
	return pSDebug.get() ? false : true; // активный уровень - 0
}

// Включение/выключение питания SD card
void setSD_CardPwr(bool on)
{
	pnSDPwrOn.set(on ? 0 : 1);
}

// управление сигналом /SYNC внешних АЦП
// s - физический уровень сигнала - 0/1 (активный уровень сигнала - 0)
void setADC_Sync(bool s)
{
#if ADC_N == 2
	if (s)
	{
		pASync.set();
		pASync2.set();
	}
	else
	{
		disable();
		pASync.clear();
		pASync2.clear();
		enable();
	}
#else
	if (s)
		pASync.set();
	else
		pASync.clear();
#endif
}

//
void process(void)
{
	static uint32_t t = 0;
	if (TIMEOUT(t, 100))
	{
		t = now;
		strobeWDT();
	}
	processUARTs();
}

}; // namespace HAL

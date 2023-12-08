// types.h

#ifndef TYPES_H
#define TYPES_H

#include <port.h>
//#include "config/hal_io_defines.h"
#include "config/defines.h"
#include "tdatabuffer.h"

//-----------------------------------------------------------------------------
//                    Константы 
//-----------------------------------------------------------------------------

// Информационные значения для TDataBuffer.packetNumber
const uint16_t kPnBufferFree			= 0;				// буфер свободен
const uint16_t kPnBufferActive		= 0xFFFF;		// выполняется ввод данных в буфер

const uint16_t kDataMessageId = 0;
const uint16_t kDataSizeOfSample = 16;



//-----------------------------------------------------------------------------

typedef struct tagDeviceState
{
	unsigned	Init						:1,		// 1: выполняется инициализация устройства
						EEPROM					:3,		// 0/1/2: Ok/error/empty
						SetupData				:1,		// 1: error
						ADCError				:1,
						r				        :2;		// 
	
	bool error(void)
	{
		return EEPROM || SetupData || ADCError;
	}
	
	uint32_t errorCode(void)
	{
		return EEPROM | (SetupData<<3) | (ADCError<<4);
	}   
	
	uint32_t v(void) 
	{
		return *(uint8_t*)this;
	}
}TDeviceState; 

extern TDeviceState DeviceState;


//-----------------------------------------------------------------------------
//              Конфигурация + калибровочные коэффициенты
//-----------------------------------------------------------------------------

#define SETUP1_ITEMS	6
 
typedef struct tagSetup1
{         
	uint16_t  serialNumber,			// S/N
						address;					// Net address
	uint32_t	MAC_lo, MAC_hi;		// MAC address - 6 байт; в MAC_hi используются младшие 2 байта
	uint8_t		r[2];							// reserved
} TSetup1;

#define SETUP2_ITEMS	16

//
// 0,1,2: калибровочные коэффициенты для измерительных каналов 1,2,3;   
//        КК - код АЦП (СКЗ), соответствующий значению вх. сигнала 1,000 В (СКЗ);
// 3,4,5: коды коррекции угла по осям X Y Z; формат - на усмотрение ВУ;
// 6,7,8: коррекция смещения АЦП (код) для каналов 1,2,3;
//
typedef struct tagSetup2
{         
	int32_t	v[SETUP2_ITEMS];     

  tagSetup2(void)
  {
	  v[0] = v[1] = v[2] = 3350000;		// 1000/2500*0x7fffff - код АЦП, соотв. U=1000 мВ при Uref=2500 мВ
  }
} TSetup2;

#define SETUP3_ITEMS	16

//
// 0: IP address
// 1: net mask
// 2: gateway address 
// 3: server address     
// 4: частота дискретизации АЦП, Гц
//
typedef struct tagSetup3
{         
	uint32_t	v[SETUP3_ITEMS];		
	
	tagSetup3(void)
	{
/*		v[0] = MAKE_IP(127,0,0,1);
		v[1] = MAKE_IP(255,255,255,0);
		v[2] = MAKE_IP(192,168,0,1);
		v[3] = MAKE_IP(192,168,0,1);  */
		v[0] = v[1] = v[2] = v[3] = 0;
		v[4] = 400;
	}	
} TSetup3;

extern TSetup1 Setup1;
extern TSetup2 Setup2; 
extern TSetup3 Setup3; 


//-----------------------------------------------------------------------------
//                           ДАННЫЕ ИЗМЕРЕНИЯ
//-----------------------------------------------------------------------------
//
// Для хранения данных измерения используются структуры TDataBuffer - см. tdatabuffer.h
// Обращение к ним - через указатели dataBuffers.
// Задача ввода данных выполняет запись в текущий буфер, dbIndex - его индекс в dataBuffers.
// Во время ввода его packetNumber=0. При заполнении буфера в packetNumber записывается 
// отличное от 0 значение - циклический счетчик от 1 до 0xffff. Счетчик сбрасывается 
// при синхронизации АЦП. 
// Задача ввода данных не выполняет контроль переполнения буферов - после заполнения 
// текущего буфера безусловно начинает заполняться следуйющий.
// Управление пуском/остановом ввода данных - через R22. Сейчас пуск измерения выполняется 
// при старте TTaskDataIn.
//

extern TDataBuffer	*dataBuffers[DATA_BUFFERS_N];		// ptr буферы данных

//-----------------------------------------------------------------------------

extern uint32_t 
							R19,			// управление отладочной информацией
							R20,
							R30;			// состояние операций с EEPROM


//
// Инициализация млдуля данных.
//   - инициализация массива буферов данных
//
extern void initData(void);


#endif		// TYPES_H


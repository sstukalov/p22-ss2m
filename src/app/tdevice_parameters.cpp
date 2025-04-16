// tdevice_parameters.cpp
//
//
//*****************************************************************************
// Параметры устройства    
// Базовый адрес 0.  По умолчанию для всех битовых флагов активный уровень 1
//
//   N    R/W		Описание
//-----------------------------------------------------------------------------
//	 0		R			Идентификатор устройства
//
//	 1		R			Номер версии
//
//	 3		R			Сетевой адрес
//
//-----------------------------------------------------------------------------
//  Методика использования АЦП
//
//  Выполнение калибровки смещения:
//    1. Установить тактовую частоту
//    2. Установить режим powerdown не менее чем на 2^12 периодов Ft
//    3. Снять режим powerdown
//
//  Пуск измерения:
//    1. Установить тактовую частоту
//    2. Выполнить синхронизацию 
//    3. Дождаться сброса в 0 бита R23:0
//-----------------------------------------------------------------------------
//
//  17    w     	Управление выполнением специальных операций
//
//  19    r/w     Управление отладочной информацией
//
//  21    r      	Таймер синхронизации [мс]
//  
//  22    r/w    	Тактовая частота АЦП [Гц]. После выполнения записи содержит
//               	реально установленную частоту.
//
//  23    r/w		Управление АЦП         
//               ЗАПИСЬ:
//									1 - пуск измерения <синхронизация -> измерение>
//                 	2 - останов измерения
//               ЧТЕНИЕ:
//									0 - idle
//                 	1 - выполняется синхронизация
//                 	2 - выполняется измерение
//
//  При выходе из режима powerdown, а также при синхронизации, таймер
//  синхронизации данных (HAL::timestamp) обнуляется.
//
//-----------------------------------------------------------------------------
//
//  30    r      Состояние операции с сохраняемыми в EEPROM блоками настроек
//                 b0: =1 - ошибка загрузки блока Setup1
//                 b1: =1 - ошибка загрузки блока Setup2
//                 b2: =1 - ошибка загрузки блока Setup3
//
//*****************************************************************************

#include <putx.h>

#include "config/defines.h"
#include "hal.h"
#include "tparameters.h"
#include "version.h" 
#include "types.h"
#include "tasks.h"
#include "taskdef.h"

TDevice_Parameters Parameters;

/*namespace P_SlaveMsgHandlers
{   
extern boot_app::BootApp		bootApp;
}; */


//***************************************************************************
//                Обработчики чтения/записи параметров
//***************************************************************************

uint32_t R3=0, R23=0;

//
bool TDevice_Parameters::__write(uint16_t n, int32_t v)
{        
  //int32_t __v = v;
  //int32_t i; 
  
#ifdef DEBUG_PARAMETERS_WR
	puts("#write n:"); putw(n); puts(" v:"); putdw(v); putc('\n');
#endif			

	switch(n)
	{
		default: return false;
		case 2:
			setup.serialNumber = v;
      break;
			
		case 3:
			setup.address = v;
      break;

		case 11: 
			break;

		case 19: 
			R19 = v;
			break;

		case 20: 
			R20 = v;
			break;

		case 21:
			HAL::timestamp = v;
			R20 = 1;
      break; 

		case 22:
			HAL::timer1Stop();
			setup.fd = HAL::timer1SetF(v * ADC_FCLK_FD_SCALE) / ADC_FCLK_FD_SCALE;
			HAL::timer1Start();
			puts("set ADC Fd:"); putdw(setup.fd); puts(" Hz\n");
      break;

		case 23:    
			if(v == kCmdMeasStart)
				((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStart);
			else if(v == kCmdMeasStop)
				((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStop);
      break;
  }
#ifdef DEBUG_PARAMETERS_WR
	puts("#write Ok\n");
#endif			           
  return true;
}

//		
bool TDevice_Parameters::__read(uint16_t n, int32_t* v)
{        
#ifdef DEBUG_PARAMETERS_RD
			puts("#read:"); putw(n); putc('\n');
#endif			
	switch(n)
	{
		default:
#ifdef DEBUG_PARAMETERS
			puts("#read:"); putw(n); putc('\n');
#endif			
			return false;

		case 0:		*v = DEVICE_ID;		break;		
		case 1:		*v = VERSION_N;		break;

		case 2:		*v = setup.serialNumber;		break;
		case 3:		*v = setup.address;				break;

		case 19:  *v = R19;										break;
		case 20:  *v = R20;										break;
		case 21:  *v = HAL::timestamp;				break;
		case 22:  *v = setup.fd;						break;

		// управление измерением
		case 23:
			*v = ((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpReadState);
			break;

		case 40:  *v = 0;		break;
		case 41:  *v = 0;		break;
		
		case 42:  
			*v = 0;
			for(int i=0; i<ADC_N; i++)
				*v += dataService[ADC_N].getLostPackets();
			break;
	}
	return true;
}

// types.h

#ifndef TYPES_H
#define TYPES_H

#include <port.h>
#include <dataio_app_const.h>
#include "config/defines.h"
#include "tdatabuffer.h"
#include "data_service.h"
#include "nv_setup.h"


typedef struct tagDeviceState
{
	unsigned	setupError		:1,
						reserved			:31;
	
}TDeviceState; 

extern TDeviceState deviceState;
extern NvSetup			setup;


//-----------------------------------------------------------------------------
extern uint32_t 
							R19,			// управление отладочной информацией
							R20,
							R30;			// состояние операций с EEPROM

extern TDataBuffer* dataBuffers[DATA_BUFFERS_N];
extern DataService	dataService[ADC_N];

// Инициализация млдуля данных.
//   - инициализация массива буферов данных
extern void initData(void);

#endif		// TYPES_H


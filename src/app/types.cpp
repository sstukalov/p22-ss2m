// types.cpp

#include "types.h"
#include "debug.h"

TDeviceState DeviceState;

uint32_t 	R19,			// управление отладочной информацией
					R20,			// 
					R30;			// состояние операций с EEPROM
				

//-----------------------------------------------------------------------------
//                     Буферы для данных измерения
//-----------------------------------------------------------------------------

// Low level buffer
static uint8_t dbuffer[DATA_BUFFER_SIZE*DATA_BUFFERS_N];

/* TDataBuffer	*dataBuffers[DATA_BUFFERS_N] = 		// ptr буферы данных
	{
		(TDataBuffer*)dbuffer, 
		(TDataBuffer*)(dbuffer+MAX_DATA_BUFFER_SIZE*1),
    (TDataBuffer*)(dbuffer+MAX_DATA_BUFFER_SIZE*2), 
		(TDataBuffer*)(dbuffer+MAX_DATA_BUFFER_SIZE*3)
	}; */

TDataBuffer	*dataBuffers[DATA_BUFFERS_N]; 			// ptr буферы данных


//-----------------------------------------------------------------------------
//                                  Public
//-----------------------------------------------------------------------------

//
// Инициализация млдуля данных.
//   - инициализация массива буферов данных
//
void initData(void)
{
	for(int i=0; i<DATA_BUFFERS_N; i++)
		dataBuffers[i] = (TDataBuffer*)(dbuffer + DATA_BUFFER_SIZE*i);
}

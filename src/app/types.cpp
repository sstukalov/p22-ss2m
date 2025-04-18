// types.cpp

#include "types.h"
#include "debug.h"

TDeviceState 	deviceState;
NvSetup				setup;

uint32_t 	R14 = 0,			// управление доступом к защищенным регистрам
					R19 = 0,			// управление отладочной информацией
					R20 = 0,			// 
					R99 = 0;			// состояние операций с NV парамтерами


//-----------------------------------------------------------------------------
//                    Обслуживание ввода данных
//-----------------------------------------------------------------------------

// Low level buffer
__attribute__((aligned(4))) __attribute__((section(".noinit")))
uint8_t dbuffer[DATA_BUFFER_SIZE*DATA_BUFFERS_N];

TDataBuffer* dataBuffers[DATA_BUFFERS_N]; 			// ptr буферы данных

#if ADC_N == 1
	DataService	dataService[ADC_N] = 
	{
		DataService(dataBuffers, 0, DATA_BUFFERS_N, ADC1_PKT_MIN, ADC1_PKT_MAX)
	};
#elif ADC_N == 2
	DataService	dataService[ADC_N] = 
	{
		DataService(dataBuffers, 0,                DATA_BUFFERS_N/2-1, ADC1_PKT_MIN, ADC1_PKT_MAX),
		DataService(dataBuffers, DATA_BUFFERS_N/2, DATA_BUFFERS_N,     ADC2_PKT_MIN, ADC2_PKT_MAX)
	};
#endif

//-----------------------------------------------------------------------------
//                                  Public
//-----------------------------------------------------------------------------

//
// Инициализация модуля буферизации данных
// Выполняет размещение буферов данных в общем массиве
//
void initData(void)
{
	 for(int i=0; i<DATA_BUFFERS_N; i++)
	 	dataBuffers[i] = (TDataBuffer*)(dbuffer + DATA_BUFFER_SIZE*i);

		dataService[0].setOffset(setup.getOffsetN1());
#if ADC_N == 2
		dataService[1].setOffset(setup.getOffsetN2());
#endif
}

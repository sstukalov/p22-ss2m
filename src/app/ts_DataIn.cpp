// ts_DataIn.cpp
//                 
// Ввод даных с АЦП
//
// Выполнется ввод в буферы dataBuffers с нормированием к int32.
// Обработка буферов выполняется в data_buffers_io.cpp.

#include <stdio.h>
#include <string.h>
#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "types.h"
#include "debug.h"
#include "data_buffers_io.h"
#include "config/defines.h"


//*****************************************************************************
//                              Variables
//*****************************************************************************

namespace ts_data_in
{
bool active = false;								// разрешение ввода данных с АЦП

#ifdef DEBUG_SIMULATE_DATA		
#define SIM_DATA_MAX		 10000
#define SIM_DATA_MIN		-10000

static int32_t simData = 0;					// имитация данных АЦП
#endif
};


//*****************************************************************************
//                       Ввод с АЦП по прерываниям
//*****************************************************************************

namespace ts_data_in
{
// Чтение отсчета из буфера SPI, нормирование и коррекция смещения.
//
// ssp					указатель на используемый SSP
// coffset			код коррекции смещения
inline int32_t readSample(HAL::SSP *ssp, int32_t coffset)
{
	uint32_t d0, d1;
	int32_t i0;

	d0 = ssp->readDirect();
	d1 = ssp->readDirect();
	i0 = (d0 << 20) | (d1 << 8);
	return i0/256 - coffset;
}


// Чтение данных из буфера SPI и запись в выходной буфер.
// При заполнении текущего буфера выполняет переход на следующий буфер и
// устанавливает флаг готовности буфера. Номер заполненного буфера заносится в service.
//
// service		служебные данные для обработки буфера
inline void readData(DataService *service, HAL::SSP *ssp)
{
	int32_t o[NUMC];

	for(int i=0; i<NUMC; i++)
		o[i] = readSample(ssp, service->getCOffset(i));

	if(active)
	{
#ifdef DEBUG_SIMULATE_DATA		
		for(int i=0; i<NUMC; i++)
			o[i] = simData + 100 * i;

		simData++;
		if(simData >= SIM_DATA_MAX)
			simData = SIM_DATA_MIN; 
#endif
		dataBuffers[service->getIndex()]->write((uint8_t*)&o[0], sizeof(int32_t) * NUMC);

/*TDataBuffer *b = dataBuffers[service->getIndex()];
int32_t *p = (int32_t*)b->data;
int i = (b->dataSize - 1) * 3;
putd(b->dataSize); putc(' '); putd(i); putc(' ');
putl(p[i+0]); putc(';'); putl(p[i+1]); putc(';');	putl(p[i+2]); putc(' ');
putl(o[0]); putc(';'); putl(o[1]); putc(';');	putl(o[2]);
putc('\n'); */

		if(service->isBufferDone())			// буфер заполнен, переход к следующему
		{
// puts(">> done sim:"); putl(simData);
// puts(" index:"); putl(service->getIndex());
// puts(" size:");  putl(dataBuffers[service->getIndex()]->dataSize);
// puts("\n");

//			data_buffers::handleBufferUnlock(service->getIndex());
			service->nextBuffer(HAL::timestamp);
//			data_buffers::handleBufferLock(service->getIndex());

		}
	}
  return;
}	


// Инициализация: конфигурирование интерфейса, разрешение прерываний
void setupIrq(void)
{
	#if ADC_N == 1
	NVIC_DisableIRQ(EINT3_IRQn);
	LPC_SC->EXTINT 		= (1 << 3);				// clear EINT3 flag
	LPC_SC->EXTMODE 	|= (1 << 3);			// EINT3 edge sensitive
	NVIC_SetPriority(EINT3_IRQn, 6); 
	NVIC_EnableIRQ(  EINT3_IRQn);                            

#else
	NVIC_DisableIRQ(EINT2_IRQn);
	NVIC_DisableIRQ(EINT3_IRQn);
	
	LPC_SC->EXTINT 		= (1 << 2) | (1 <<3);				// clear EINT2 EINT3 flag
	LPC_SC->EXTMODE 	|= (1 << 2) | (1 <<3);			// EINT2 EINT3 edge sensitive
	
	NVIC_SetPriority(EINT2_IRQn, 7); 
	NVIC_SetPriority(EINT3_IRQn, 6);
	NVIC_EnableIRQ(  EINT2_IRQn);
	NVIC_EnableIRQ(  EINT3_IRQn);
	#endif
}


// Завершение работы, запрет прерываний
void shutdown(void)
{
	NVIC_DisableIRQ(EINT3_IRQn);
	NVIC_DisableIRQ(EINT2_IRQn);
}       
};		// namespace


// EINT3 - готовность данных АЦП1
extern "C" void EINT3_IRQHandler(void)
{
	using namespace ts_data_in;

	LPC_SC->EXTINT = (1 << 3);					// clear EINT3 flag

	readData(&dataService[0], &HAL::SSP0);

	if(HAL::SSP0.rxReady())			// Ошибка синхронизации интерфейса
	{
		dataService[0].sigError();
		HAL::SSP0.emptyRxFIFO();
	}

	// инициировать ввод 6-и слов x12 бит
	HAL::SSP0.writeDirect(0);
	HAL::SSP0.writeDirect(0);
	HAL::SSP0.writeDirect(0);
	HAL::SSP0.writeDirect(0);
	HAL::SSP0.writeDirect(0);
	HAL::SSP0.writeDirect(0);
	
	NVIC_ClearPendingIRQ(EINT3_IRQn);
  return;
} 


// EINT2 - готовность данных АЦП2
#if ADC_N == 2
extern "C" void EINT2_IRQHandler(void)
{
	using namespace ts_data_in;

	LPC_SC->EXTINT = (1 << 2);					// clear EINT2 flag

	readData(&dataService[1], &HAL::SSP1);

	if(HAL::SSP1.rxReady())			// Ошибка синхронизации интерфейса
	{
		dataService[1].sigError();
		HAL::SSP1.emptyRxFIFO();
	}

	// инициировать ввод 6-и слов x12 бит
	HAL::SSP1.writeDirect(0);
	HAL::SSP1.writeDirect(0);
	HAL::SSP1.writeDirect(0);
	HAL::SSP1.writeDirect(0);
	HAL::SSP1.writeDirect(0);
	HAL::SSP1.writeDirect(0);
	
	NVIC_ClearPendingIRQ(EINT2_IRQn);
  return;
} 
#endif



//*****************************************************************************
//                             TTaskDataIn
//*****************************************************************************

// Обработчик внешних команд модуля АЦП.
// code		kOpReadState  - чтение состояния задачи
//				kOpMeasStart	- выполнить старт измерения <синхронизацию> 
//				kOpMeasStop		- останов измерения
// При чтении состояния возвращает состояние задачи - см. TTaskDataIn::st..
uint32_t TTaskDataIn::tsDataInExecute(uint16_t code)
{                                       
	switch(code)
	{
		default: break;
		
		case kOpReadState:
			return state;
				
		case kOpMeasStart: 
#ifdef DEBUG_ADC_CONTROL				
			puts("cmd MeasStart\n");
#endif
			HAL::setADC_Sync(0);
			state = stWaitSync;
			timer = now;     

/*			// debug - вывод значений коррекции смещения
			for(int i=0; i<3; i++)
			{
				putl(dataService[0].getCOffset(i)); putc(' ');
			}
			putc('\n');
			for(int i=0; i<3; i++)
			{
				putl(dataService[1].getCOffset(i)); putc(' ');
			}
			putc('\n'); */
			break;

		case kOpMeasStop:
#ifdef DEBUG_ADC_CONTROL				
			puts("cmd MeasSop\n");
#endif
			state = stReset;
      ts_data_in::active = false;
			break;
	}
  return 0;
}


//
void TTaskDataIn::activate(void)
{
	TBaseTask::activate();            
	state = stIdle;
	ts_data_in::active = false;
	ts_data_in::setupIrq();
	tsDataInExecute(stDataIn);				// ПУСК ИЗМЕРЕНИЯ
}                       


//
void TTaskDataIn::deactivate(void)
{
	state = stIdle;
	ts_data_in::active = false;
	ts_data_in::shutdown();
	TBaseTask::deactivate();                      
}                       


//
void TTaskDataIn::handleEvent(TCMessage* msg)
{ 
}


//
void TTaskDataIn::process(void)
{         
	switch(state)
	{
		default: break; 

		case stReset:
			data_buffers_io::reset();
			state = stIdle;
			break;
			
		// Завершение синхронизации - пуск измерения
		case stWaitSync:				
			// длительность удержания SYNC=0 - мин. два периода Fclk
			// при Ft АЦП > 2 Гц это гарантированно менее 1 мс
			if(HAL::difftime(timer, now) >= MS_TO_TICKS(2))
			{
				HAL::setADC_Sync(1);
				HAL::SSP0.emptyRxFIFO();
#if ADC_N == 2
				HAL::SSP1.emptyRxFIFO();
#endif
			
				for(int i=0; i<ADC_N; i++)
					dataService[i].reset();

				ts_data_in::active = true;

				timer = now;
				state = stDataIn;

#ifdef DEBUG_ADC_CONTROL				
				puts("ADC control ->stDataIn\n");
#endif
#ifndef NDEBUG			
				putdw(now); puts(" ADC start\n");
#endif			
			}
			break;    
			
		// Ввод данных
		case stDataIn:							
			// При завершении ввода очередного буфера посылается сообщение msgDataBufferReady.
			// По сообщению выполняются вспомогательные действия по обработке буферов данных - вывод
			// отлдаочной информации и т.п.
			for(int i=0; i<ADC_N; i++)
				if(dataService[i].isOutBufferReady())
				{
#ifdef DEBUG_ADC_CONTROL				
					putdw(now); puts(" data"); putd(i); putc(' ');   putl(dataService[i].getOutIndex()); putc('\n');
#endif
					sendMessage(grpData, msgDataBufferReady, dataService[i].getOutIndex());
					dataService[i].clearReady();
				}

/*			if(HAL::difftime(timer, now) >= MS_TO_TICKS(1000))
			{
				HAL::setADC_Sync(0);
				timer = now;
				state = stWaitSync;
			} */
			break;
	}                   
}

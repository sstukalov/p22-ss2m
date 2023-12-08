// ts_DataIn.cpp
//                 
// Ввод даных с АЦП
//
// Выполнется ввод в буферы dataBuffers с нормированием к int32.
// Обработка буферов выполняется в data_buffers.cpp - информация о состоянии буферов
// передается вызовами data_buffers::handleBufferlock() data_buffers::handleBufferUnlock().
// Также при завершении ввода очередного буфера посылается сообщение msgDataBufferReady - 
// по сообщению выполняются вспомогательные действия по обработке буферов данных - вывод
// отлдаочной информации и т.п.

#include <stdio.h>
#include <string.h>
#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "types.h"
#include "debug.h"
#include "data_service.h"
#include "data_buffers_io.h"
#include "config/defines.h"


//*****************************************************************************
//                              Variables
//*****************************************************************************

#if ADC_N == 1
	DataService	service[ADC_N] = 
	{
		DataService(dataBuffers, 0, DATA_BUFFERS_N, ADC1_PKT_MIN, ADC1_PKT_MAX)
	};
#elif ADC_N == 2
	DataService	service[ADC_N] = 
	{
		DataService(dataBuffers, 0,                DATA_BUFFERS_N/2-1, ADC1_PKT_MIN, ADC1_PKT_MAX),
		DataService(dataBuffers, DATA_BUFFERS_N/2, DATA_BUFFERS_N,     ADC2_PKT_MIN, ADC2_PKT_MAX)
	};
#endif

bool active = false;								// разрешение ввода данных с АЦП

#ifdef DEBUG_SIMULATE_DATA		
static int32_t simData = 0;					// имитация данных АЦП
#endif


//*****************************************************************************
//                       Ввод с АЦП по прерываниям
//*****************************************************************************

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
#ifndef DEBUG_SIMULATE_DATA		
		for(int i=0; i<NUMC; i++)
			dataBuffers[service->getIndex()]->write(o[i]);
#else
		for(int i=0; i<NUMC; i++)
			dataBuffers[service->getIndex()]->write(simData + 100*i);

		simData++;
#endif

		if(service->isBufferDone())			// буфер заполнен, переход к следующему
		{
//			data_buffers::handleBufferUnlock(service->getIndex());
			service->nextBuffer(HAL::timestamp);
//			data_buffers::handleBufferLock(service->getIndex());

#ifdef DEBUG_SIMULATE_DATA		
			simData = 0;
#endif			
		}
	}
  return;
}	


// EINT3 - готовность данных АЦП1
extern "C" void EINT3_IRQHandler(void)
{
	LPC_SC->EXTINT = (1 << 3);					// clear EINT3 flag

	readData(&service[0], &HAL::SSP0);

	if(HAL::SSP0.rxReady())			// Ошибка синхронизации интерфейса
	{
		service[0].sigError();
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
	LPC_SC->EXTINT = (1 << 2);					// clear EINT2 flag

	readData(&service[1], &HAL::SSP1);

	if(HAL::SSP1.rxReady())			// Ошибка синхронизации интерфейса
	{
		service[1].sigError();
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


// Инициализация: конфигурирование интерфейса, разрешение прерываний
static void setup(void)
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
static void shutdown(void)
{
	NVIC_DisableIRQ(EINT3_IRQn);
	NVIC_DisableIRQ(EINT2_IRQn);
}       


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
			break;

		case kOpMeasStop:
#ifdef DEBUG_ADC_CONTROL				
			puts("cmd MeasSop\n");
#endif
			state = stReset;
      ::active = false;
			break;
	}
  return 0;
}


//
void TTaskDataIn::activate(void)
{
	TBaseTask::activate();            
	state = stIdle;
	::active = false;
	setup();
//	tsDataInExecute(stDataIn);				// ПУСК ИЗМЕРЕНИЯ
}                       


//
void TTaskDataIn::deactivate(void)
{
	state = stIdle;
	::active = false;
	shutdown();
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
			if(HAL::difftime(timer, now) > MS_TO_TICKS(2))
			{
				HAL::setADC_Sync(1);
				HAL::SSP0.emptyRxFIFO();
#if ADC_N == 2
				HAL::SSP1.emptyRxFIFO();
#endif
				HAL::timestamp = 0;
				
				for(int i=0; i<ADC_N; i++)
				{
					service[i].reset();
//					data_buffers_io::handleBufferLock(service[i].getIndex());
				}

				::active = true;

				state = stDataIn;

#ifdef DEBUG_ADC_CONTROL				
				puts("ADC control ->stDataIn\n");
#endif
			}
			break;    
			
		// Ввод данных
		case stDataIn:							
			for(int i=0; i<ADC_N; i++)
				if(service[i].isOutBufferReady())
				{
#ifdef DEBUG_ADC_CONTROL				
					putdw(now); puts(" data"); putd(i); putc(' ');   putl(service[i].getOutIndex()); putc('\n');
#endif
					sendMessage(grpData, msgDataBufferReady, service[i].getOutIndex());
					service[i].clearReady();
				}
			break;
	}                   
}

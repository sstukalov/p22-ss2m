// ts_HiIO.cpp

#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "types.h"
#include "debug.h"
#include "config/defines.h"


#ifdef DEBUG_ADC_SAMPLES
// Управление выводом значений отсчетов
struct 
{
    uint16_t    buffer,     // индекс в dataBuffers[]
                index;      // индекс в текущем буфере
} data;
#endif

// Состояния задачи
enum
{
    StIdle,
    StOutSamples        // вывод значений отсчетов
};


//*****************************************************************************
//                             TTaskHiIO
//*****************************************************************************
//
void TTaskHiIO::activate(void)
{
    TBaseTask::activate();
    state = StIdle;
}                       

//
void TTaskHiIO::deactivate(void)
{
	TBaseTask::deactivate();                      
}                       

//
void TTaskHiIO::handleEvent(TCMessage* msg)
{ 
    switch(msg->msgNo)
	{
		default:	break;                           
		
		// Внимание: в текущем варианте выполняется вывод значений отсчетов 
        // только для одного АЦП - сообщения о готовности данных приходят
        // одно за другим, и параметры для вывода фиксируются по последнему.
        case msgDataBufferReady:
#ifdef DEBUG_ADC_DATA
            putdw(now);
            puts(" data n:");   putl(msg->Param1);
            puts(" p:");        putw(dataBuffers[msg->Param1]->packetNumber);
            puts(" sz:");       putw(dataBuffers[msg->Param1]->dataSize);
            putc('\n');
#endif
#ifdef DEBUG_ADC_SAMPLES
            data.index = 0;
            data.buffer = msg->Param1;
            state = StOutSamples;
#endif
			break;
	} 
}


//*****************************************************************************
//
void TTaskHiIO::process(void)
{                             
    switch(state)
    {
        default:
        case StIdle:
            break;

#ifdef DEBUG_ADC_SAMPLES
        case StOutSamples:
            if(TIMEOUT(timer, 10))
            {
                timer = now;
                int32_t *p = (int32_t*)dataBuffers[data.buffer]->data;
                for(int i=0; i<3 &&  data.index<dataBuffers[data.buffer]->dataSize; i++, data.index+=3)
                {
//                    putd(data.buffer); putc(';');
//                    putd(dataBuffers[data.buffer]->packetNumber); putc(';');
//                    putd(data.index);  putc(';');
                    putl(p[data.index + 0]);     putc(';');
                    putl(p[data.index + 1]); putc(';');
                    putl(p[data.index + 2]); putc('\n');
                }
                if(data.index >= dataBuffers[data.buffer]->dataSize)
                    state = StIdle;
            }
            break;
#endif            
    }
}


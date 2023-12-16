// ts_HiIO.cpp

#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "types.h"
#include "debug.h"
#include "config/defines.h"


#if defined(DEBUG_ADC_SAMPLES) || defined(DEBUG_ADC_AVERAGE)
// ”правление выводом значений отсчетов
struct 
{
    uint16_t    buffer,     // индекс в dataBuffers[]
                index;      // индекс в текущем буфере
} data;
#endif

// —осто€ни€ задачи
enum
{
    StIdle,
    StOutSamples,        // вывод значений отсчетов
    StOutAverage         // вывод средних значений по блоку данных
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
		
		// ¬нимание: в текущем варианте выполн€етс€ вывод значений отсчетов 
        // только дл€ одного ј÷ѕ - сообщени€ о готовности данных приход€т
        // одно за другим, и параметры дл€ вывода фиксируютс€ по последнему.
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
#ifdef DEBUG_ADC_AVERAGE
            data.index = 0;
            data.buffer = msg->Param1;
            state = StOutAverage;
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
                for(int i=0; i < 3  &&  data.index < dataBuffers[data.buffer]->dataSize; i++, data.index+=3)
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

#ifdef DEBUG_ADC_AVERAGE
        case StOutAverage:
            {
                int32_t* p = (int32_t*)dataBuffers[data.buffer]->data;
                int32_t sum[3] = {0, 0, 0};
                int size = dataBuffers[data.buffer]->dataSize / 3;
                for(int i=0; i < dataBuffers[data.buffer]->dataSize; i+=3)
                {
                    sum[0] += p[i];
                    sum[1] += p[i+1];
                    sum[2] += p[i+2];
                }
                for(int i=0; i<3; i++)
                {
                    putl(sum[i] / size); putc(' ');
                }
                putc('\n');
                state = StIdle;
            }
            break;
#endif            
    }
}

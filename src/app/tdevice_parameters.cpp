// tdevice_parameters.cpp
//
// Чтение/запись параметров - значения с доступом по номеру паарметра (регистра)
// 1. Чтение/запись различных данных и параметров
// 2. Управление выполнением к-л действий

#include <putx.h>

#include "config/defines.h"
#include "hal.h"
#include "tparameters.h"
#include "version.h" 
#include "types.h"
#include "tasks.h"
#include "taskdef.h"
#include "nv_setup.h"  

TDevice_Parameters Parameters;

//
bool TDevice_Parameters::__write(uint16_t n, int32_t v)
{        
#ifdef DEBUG_PARAMETERS_WR
	puts("#write n:"); putw(n); puts(" v:"); putdw(v); putc('\n');
#endif			

	switch(n)
	{
		default: return false;

		case 2:	
      if(R14 == (R14_MASK_WR_REG | 2))
      {
        setup.serialNumber = v;
        R14 = 0;
      }
      break;
			
		case 3:
			setup.address = v;
      break;

    case 14: R14 = v; break;

    case 15:
      if(R14 == 0xB2)
      {
        R14 = 0;
        if((uint32_t)v == 0x84000000)			// reset
          HAL::reset();
      }
      else return false;
      break;

		case 19: R19 = v;	break;
		case 20: R20 = v;	break;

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

		// Состояние измерения
		case 23:    
			if(v == kCmdMeasStart)
				((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStart);
			else if(v == kCmdMeasStop)
				((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStop);
      break;

		case 60: case 61: case 62: case 63: case 64: case 65:
			setup.offset[n - 60] = v;
			break;

		// Чтение/запись параметров в NV памяти
		// Поддерживается только блок #1
    case 99:
      if(v == 0x101)       
			{
        if(nv_setup::load(&setup) == nv_setup::kRcOk)
					R99 &= getBlockMaskRead(1);
				else 
					R99 |= getBlockMaskRead(1);
			}
      else if(v == 0x201)  
			{
        if(nv_setup::save(&setup) == nv_setup::kRcOk)
					R99 &= getBlockMaskWrite(1);
				else 
					R99 |= getBlockMaskWrite(1);
			}
      else
        return false;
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
		case 3:		*v = setup.address;					break;
		case 4:		*v = UART1_BAUD;						break;

		case 19:  *v = R19;										break;
		case 20:  *v = R20;										break;
		case 21:  *v = HAL::timestamp;				break;
		case 22:  *v = setup.fd;							break;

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

		case 60: case 61: case 62: case 63: case 64: case 65: case 66: 
			*v = setup.offset[n - 60];
			break;

		case 80:  *v = ADC_N;			break;
		case 81:  *v = ADC_ID;		break;
		case 82:  *v = SAMPLES_N;	break;
		case 83:  *v = DATA_BUFFER_SIZE;	break;
		case 84:  *v = DATA_BUFFERS_N;		break;

		case 99:  *v = R99;				break;
	}
	return true;
}

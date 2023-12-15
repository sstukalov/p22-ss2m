// ts_init.cpp

#include <port.h>
#include <putx.h>
#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "setup.h"  
#include "protocol.h"  
#include "periphery/eeprom1.h"
#include "debug.h"  
	
void loadSetup(void);

//
void TTaskInit::activate(void)
{
#ifdef DEBUG_INIT     
	puts("tsInit start\n");
#endif
	TBaseTask::activate();        
	state = 0;
	timer = now;           
}                       

//
void TTaskInit::deactivate(void)
{
	TBaseTask::deactivate();                      
}                       

//
void TTaskInit::handleEvent(TCMessage* msg)
{                   
	return;
}

//
void TTaskInit::process(void)
{ 
	switch(state)
	{     
		default: 
		case 0:
			initParameters();             
	
			Setup1.serialNumber = DEFAULT_SERIAL_N;
			Setup1.address			= PROTOCOL_DEFAULT_ADDRESS;
			Setup3.v[4] 				= ADC_FD_DEFAULT;
// @@			loadSetup();
			
			puts("s/n:"); putd(Setup1.serialNumber); 
			puts("  address:"); putd(Setup1.address); 
			puts("  ADC Fd:");  putd(Setup3.v[4]); 
			putc('\n');
  		
			Parameters.write(22, Setup3.v[4]); 		// установить тактовую частоту АЦП
			
			initData();
			
			protocol::init();
			protocol::configure(Setup1.address, PROTOCOL_BROADCAST_ADDRESS, PROTOCOL_RX_TIMEOUT);
			
			state = 1;
			timer = now;
			break;                                                       
			
		case 1:
      deactivate();
	    supervisor.activateTask(task_Monitor);
			supervisor.activateTask(task_HiIO);
	    supervisor.activateTask(task_DataIn);		

//			Parameters.write(21, 1); 		// пуск измерения

#ifdef DEBUG_INIT     
			puts("tsInit end\n");
#endif
			break;
	}
}


//
void loadSetup(void)
{
	puts("Init EEPROM: ");
	switch(initEEPROM())		// также выполняет инициализацию i2c
	{
		default:
		case -1:	DeviceState.EEPROM = 1;	puts("Error\n"); 		break;		// error
		case 0:		DeviceState.EEPROM = 0;	puts("Ok\n"); 			break;		// Ok
		case 1:		DeviceState.EEPROM = 2;	puts("No data\n"); 	break;		// empty
	}

	// чтение конфигурации из EEPROM
	if(DeviceState.EEPROM == 0)
	{           
		bool restoreBlock=false;
		
		puts("Load EEPROM data..\n");
		
		for(int i=0; i<SETUP_NUM_ITEMS; i++)
		{
			HAL::strobeWDT();
			switch(readEEPROM(i+1, Setup[i]->data(), Setup[i]->size()))
			{
				default:
					DeviceState.EEPROM = 1;		// error
  				DeviceState.SetupData = 1;
					restoreBlock = false;
					R30 |= 1 << i;						// установить флаг ошибки для блока
					puts("  block #"); putd(i+1); puts(": error\n");
					break;         
					
				case 1: break;							// Ok
					
				case 2:                    	// считано из резервной копии
					puts("  block #"); putd(i+1); puts(": load backup\n");
					if(restoreBlock)
					{                                                                           
						restoreBlock = false;
						// TODO: обработка частичного отказа EEPROM - ошибка записи основной копии  						
						break;
					}                      
					restoreBlock = true;
					HAL::strobeWDT(); 
					// записать основную копию и прочитать ещё раз;
					writeEEPROM(i+1,  Setup[i]->data(), Setup[i]->size());
					HAL::startEepromWrite();		// max 10 ms per page
					i--;
					break;
			}
		}                   
	}
	else
	{
		DeviceState.SetupData = 1;
//		Setup1.address	= 0;
  }
		
	if(Setup3.v[4] < ADC_FD_MIN  ||  Setup3.v[4] > ADC_FD_MAX)
		Setup3.v[4] = ADC_FD_DEFAULT;
}

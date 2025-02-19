// ts_init.cpp

#include <port.h>
#include <putx.h>
#include <supervisor.h>
#include "taskdef.h"
#include "hal.h"
#include "tparameters.h"
#include "types.h"  
#include "setup.h"  
#include "protocol.h"  
#include "debug.h"  
#include "config/defines.h"
	
void l_initSetup(void);
void l_loadSetup(void);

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
			l_initSetup();
			l_loadSetup();

			puts(" ADC_N:"); 	putd(ADC_N);  putc('\n');
			puts(" ADC_ID:");	putd(ADC_ID); putc('\n');

			puts("s/n:"); putd(setup.serialNumber); 
			puts("  address:"); putd(setup.address); 
			puts("  ADC Fd:");  putd(setup.fd); 
			putc('\n');
  		
			initData();													// выполнять после загрузки setup
			initParameters();             

			protocol::init();
			protocol::configure(setup.address, PROTOCOL_BROADCAST_ADDRESS, PROTOCOL_RX_TIMEOUT);
			
			state = 1;
			timer = now;
			break;                                                       
			
		case 1:
      deactivate();
	    supervisor.activateTask(task_Monitor);
			supervisor.activateTask(task_HiIO);
	    supervisor.activateTask(task_DataIn);		

//			Parameters.write(22, setup.fd); 				// установить тактовую частоту АЦП
//			Parameters.write(23, kCmdMeasStart);		// пуск измерения

#ifdef DEBUG_INIT     
			puts("tsInit end\n");
#endif
			break;
	}
}


//
void l_loadSetup(void)
{
	if(loadSetup() == -1)
	{
		deviceState.setupError = 1;
		puts("load setup error\n");
	}
}

//
void l_initSetup(void)
{
	setup.serialNumber 	= DEFAULT_SERIAL_N;
	setup.address				= PROTOCOL_DEFAULT_ADDRESS;
	setup.fd						= ADC_FD_DEFAULT;

	for(auto& v : setup.offset)
		v = 0;
}

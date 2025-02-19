// ts_monitor.cpp

#include <stdio.h>
#include <supervisor.h>
#include "hal.h"
#include "taskdef.h"
#include "tasks.h"
#include "tparameters.h"
#include "setup.h"  
#include "types.h"  
#include "debug.h"

//-----------------------------------------------------------------------------
//                                Static data
//-----------------------------------------------------------------------------

namespace ts_monitor
{
	bool isMeasStarted;
};

//-----------------------------------------------------------------------------
//                               TaskMonitor
//-----------------------------------------------------------------------------

//
void TTaskMonitor::activate(void)
{
	TBaseTask::activate();        
	timer = 0;
	ts_monitor::isMeasStarted = false;
}                       

//
void TTaskMonitor::deactivate(void)
{
	TBaseTask::deactivate();                      
}                       

//
void TTaskMonitor::handleEvent(TCMessage* msg)
{ 
	switch(msg->msgNo)
	{
		default:	break;                           
		
		case msgSetSyncTimer:
			HAL::timestamp = msg->Param1;
			break;
	} 
}

//
void TTaskMonitor::process(void)
{
	// if(TIMEOUT(timer, 100)  &&  !supervisor.isTaskActive(task_DataIn))
	//   supervisor.activateTask(task_DataIn);		

	if(TIMEOUT(timer, 100)  &&  !ts_monitor::isMeasStarted)
	{
		Parameters.write(22, setup.fd); 				// установить тактовую частоту АЦП
		Parameters.write(23, kCmdMeasStart);		// пуск измерения

		ts_monitor::isMeasStarted = true;
	}
	
	if(HAL::getExtSyncFlag())			// выполнена внешняя синхронизация
	{
		HAL::clearExtSyncFlag();

		// перезапустить измерение
		if(supervisor.isTaskActive(task_DataIn))
			((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStart);

#ifndef NDEBUG			
		putdw(now); puts(" Ext SYNC\n");
#endif			
	}
}

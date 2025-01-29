// ts_monitor.cpp

#include <stdio.h>
#include <supervisor.h>
#include "hal.h"
#include "taskdef.h"
#include "tasks.h"
#include "debug.h"

//
void TTaskMonitor::activate(void)
{
	TBaseTask::activate();        
	timer = 0;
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

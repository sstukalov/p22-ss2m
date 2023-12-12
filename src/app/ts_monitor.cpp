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
	if(HAL::getExtSyncFlag())			// выполнена внешняя синхронизация
	{
		HAL::clearExtSyncFlag();

		// При сбросе таймера синхронизации перезапустить измерение
		if(HAL::timestamp == 0)
		{
			((TTaskDataIn*)getTask(task_DataIn))->tsDataInExecute(TTaskDataIn::kOpMeasStart);
#ifndef NDEBUG			
			putdw(now); puts(" Ext SYNC\n");
#endif			
		}
	}
}

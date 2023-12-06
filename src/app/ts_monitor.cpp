// ts_monitor.cpp

#include <stdio.h>
//#include <string.h>
#include <supervisor.h>
#include "hal.h"
#include "taskdef.h"
#include "tparameters.h"
#include "types.h"

#include <putx.h>


//*****************************************************************************
//                             TTaskMonitor
//*****************************************************************************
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

//*****************************************************************************
//
void TTaskMonitor::process(void)
{                             
}


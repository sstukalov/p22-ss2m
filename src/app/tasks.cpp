#include <supervisor.h>
#include "tasks.h"
#include "taskdef.h"
#include "hal.h"
#include "config/defines.h"

//*****************************************************************************
static TTaskInit				tsInit;							     
static TTaskMonitor			tsMonitor;
static TTaskDataIn			tsDataIn;
static TTaskHiIO				tsHiIO;

static TBaseTask*		tasks[tasksNum] = 
{                                   
  &tsMonitor,                      
  &tsDataIn,
  &tsHiIO,
  //---- tsInit должна быть последней в списке
  &tsInit
};


#if defined USE_MESSAGES
	static unsigned char messageBuffer[sizeof(TCMessage)*MESSAGE_QUEUE_SIZE];

	TSupervisor supervisor(tasks, tasksNum, messageBuffer, MESSAGE_QUEUE_SIZE);
#else
	TSupervisor 	supervisor(tasks, tasksNum);
#endif
 
//*****************************************************************************

void initTasks(void)
{      
	supervisor.activateTask(task_Init);
}

void processTasks(void)
{                                   
	supervisor.processTasks();
#if defined USE_MESSAGES
	supervisor.processMessages();
#endif
}

TBaseTask* getTaskPtr(uint16_t taskID)
{
	return taskID < tasksNum ? tasks[taskID] : 0;
}


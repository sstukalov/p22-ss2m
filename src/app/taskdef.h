#ifndef __TASKDEF_H
#define __TASKDEF_H

#include <basetask.h>
#include <port.h>
#include "events.h"

static const TMsgMask	TaskMask	=	0xffffffff;

//*****************************************************************************

#define DECLARE_TASK(TaskName, msgMask)							\
	class TaskName : public TBaseTask									\
	{																									\
		public: 																				\
			TaskName(void) : TBaseTask(msgMask) {};				\
			virtual void activate(void);									\
			virtual void deactivate(void);								\
			virtual void handleEvent(TCMessage* msg);			\
			virtual void process(void);										\
	};                 
	
DECLARE_TASK(TTaskInit, 							TaskMask)
DECLARE_TASK(TTaskMonitor, 						TaskMask)
//DECLARE_TASK(TTaskDataIn,	 						TaskMask)
DECLARE_TASK(TTaskHiIO,								TaskMask)


class TTaskDataIn : public TBaseTask
{
	public:
		// Состояние задачи ввода данных
		enum {
			stIdle = 0,		// ввод данных не выполняется
			stReset,			// сброс
			stWaitSync,		// ожидание завершения синхронизации
			stDataIn};		// ввод данных

		// Аргументы при вызове tsDataInExecute()
		enum {
			kOpReadState=1,			// чтение состояния задачи
			kOpMeasStart,				// выполнить старт измерения <синхронизацию> 
			kOpMeasStop					// останов измерения
		};

		TTaskDataIn(void) : TBaseTask(TaskMask) {};
		virtual void activate(void);
		virtual void deactivate(void);
		virtual void handleEvent(TCMessage* msg);	
		virtual void process(void);

		// code - см. kOp..
		uint32_t tsDataInExecute(uint16_t code);
};                 


//*****************************************************************************

const unsigned short task_Monitor						= 0;    // 
const unsigned short task_DataIn						= 1;    // 
const unsigned short task_HiIO							= 2;    // 
const unsigned short task_Init							= 3;		// инициализация 

const unsigned short tasksNum	= task_Init+1;

extern TSupervisor supervisor;		// tasks.cpp


//*****************************************************************************


#endif

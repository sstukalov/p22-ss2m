// softtimers.c

#include <port.h>
//#include "defines.h"		SOFT_TIMERS_NUM â project settings
#include "softtimers.h"

/*typedef struct tagTimer
{
	int active;
	unsigned long ticks;
	PTRF_VOID handler;                                                          
}TIMER; */

volatile TIMER Timers[SOFT_TIMERS_NUM];

int initTimer(int timerN, PTRF_VOID handler)
{
	if(timerN >= SOFT_TIMERS_NUM) return 0;
	Timers[timerN].active = 0;
	Timers[timerN].handler = handler;
	return 1;
}  

void startTimer(int timerN, unsigned long ticks)
{
	if(timerN >= SOFT_TIMERS_NUM) return;
	Timers[timerN].ticks = ticks;
	Timers[timerN].active = 1;
} 

int isTimerActive(int timerN)
{
	if(timerN >= SOFT_TIMERS_NUM) return -1;
	return Timers[timerN].active ? 1 : 0;
}




// softtimers.h

#ifdef __cplusplus
extern "C" {
#endif
	
typedef void (*PTRF_VOID)(void);

typedef struct tagTimer
{
	int active;
	unsigned long ticks;
	PTRF_VOID handler;                                                          
}TIMER;

extern volatile TIMER Timers[SOFT_TIMERS_NUM];

int initTimer(int timerN, PTRF_VOID handler);
void startTimer(int timerN, unsigned long ticks);
int isTimerActive(int timerN);

#ifdef __cplusplus
}
#endif              


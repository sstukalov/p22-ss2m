#include <putx.h>

#include "hal.h"
#include "coninput.h"
#include "tasks.h"
#include "version.h"
#include "debug.h"
#include "config/defines.h"

void putInitState(void)
{
//	puts("\ndevice id:");		putdwx(DEVICE_ID);
	puts("\nreg3km");
	puts(" v.");						putl(VERSION_N);  putc(' ');
	puts(__DATE__); putc(' '); puts(__TIME__);
	puts("  FCCLK:");				putl(FCCLK);
  puts(" FPCLK:");				putl(FPCLK);
  putc('\n');

	puts(" ADC_N:"); putd(ADC_N); putc('\n');

#ifdef DEBUG_SIMULATE_DATA
  puts(" DEBUG_SIMULATE_DATA\n");
#endif	
}

int main(void)
{        
	HAL::init();
	putInitState();
  initTasks();  
  
	while(1)
	{              
  	HAL::process();
		processTasks();
		processConsoleInput();
		processConsoleOutput();
  }
	return 0;
}

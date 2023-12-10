#include <putx.h>

#include "hal.h"
#include "coninput.h"
#include "tasks.h"
#include "version.h"
#include "config/defines.h"

void putInitState(void)
{
	puts("\ndevice id:");		putdwx(DEVICE_ID);
	puts(" v.");						putl(VERSION_N);  putc(' ');
	puts(__DATE__); putc(' '); puts(__TIME__);
	puts("  FCCLK:");				putl(FCCLK);
  puts(" FPCLK:");				putl(FPCLK);
  putc('\n');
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

#include <putx.h>

#include "hal.h"
#include "coninput.h"
#include "version.h"
#include "tasks.h"
//#include "types.h"

void putInitState(void)
{
	puts(VERSION);  putc(' '); puts(__DATE__); putc(' '); puts(__TIME__);
	puts("  FCCLK:");
  putl(FCCLK);
  puts(" FPCLK:");
  putl(FPCLK);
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

#include <stdio.h>
#include <string.h>

#include <constrinput.h>
#include <putx.h>

#include "hal.h"
#include "coninput.h"
#include "tparameters.h"
#include "types.h"
#include "version.h"

static bool processCmd_Write(char *s);

// обрабатываемые команды
const char* const UCommands =
	"?\\reset\\setv\\set\\setx\\setwr\\offs1\\offs2\\out\\r\\w";
	
// параметры для processConsoleOutput()
static uint32_t out=0, outp0=0, outp1=0, outp2=0;

//-------------------------------------------------------------------
//
void processConsoleInput(void)
{
	static short command=0;
	int i, i1, i2;
	char *sp;       
  int32_t v;                 

	if(cgetc()=='~') out = 0;

	sp=cgets();

	if(sp)
	{         
		switch(cparse(UCommands, sp))
		{
			default: break;

			case -1:
				puts("?\n>");
				break;

			case 0:									// "?" - help
				puts(UCommands);
				puts("\n>");
				break;

			case 1:									// "reset"
				HAL::reset();

			// вывод значений из Setup
			case 2:									// "setv"
				puts("\n");
				printSetup();
				puts(">");
				break;

			// установка значения отдельного элемента из Setup
			case 3:									// "set"
				puts("\n");
				if(sscanf(sp, " set %d %d", &i, &i1) == 2  &&  i < NvSetup::kNumItems)
				{        
					switch(i)
					{
						case 0:		setup.serialNumber = i1;	break;
						case 1:		setup.address = i1;				break;
						case 2:		setup.fd = i1;						break;
						case 3:		setup.offset[0] = i1;			break;
						case 4:		setup.offset[1] = i1;			break;
						case 5:		setup.offset[2] = i1;			break;
						case 6:		setup.offset[3] = i1;			break;
						case 7:		setup.offset[4] = i1;			break;
						case 8:		setup.offset[5] = i1;			break;
					}
					puts("\n>");
				}
				else puts("?\n>");
				break;

			// установка значения отдельного элемента из Setup - hex format
			case 4:									// "setx"
				puts("\n");
/*				if(sscanf(sp, " setx %d %d %x", &i, &i1, &i2)==3 && i<SETUP_NUM_ITEMS)
				{        
				}
				else puts("?\n>"); */
				break;

			// сохранение Setup
			case 5:								// "setwr"
				puts("\nsave setup.. ");
				if(nv_setup::save(&setup) == 0)
					puts("Ok\n>");
				else
					puts("error\n>");
				break;

			// установка значений offset по каналам 1 2 3
			// формат:
			// "offs1 <v0> <v1> <v2>"
			// v0 v1 v2 - смещение по каналам АЦП 1 2 3, МЗР
			case 6:									// "offs1"
				puts("\n");
				if(sscanf(sp, " offs1 %d %d %d", &i, &i1, &i2) == 3)
				{        
					setup.offset[0] = i;
					setup.offset[1] = i1;
					setup.offset[2] = i2;
					putl(setup.offset[0]); putc(' ');
					putl(setup.offset[1]); putc(' ');
					putl(setup.offset[2]);
					puts("\n>");
				}
				else puts("?\n>");
				break;

			case 7:									// "offs2"
				puts("\n");
				if(sscanf(sp, " offs2 %d %d %d", &i, &i1, &i2) == 3)
				{        
					setup.offset[3] = i;
					setup.offset[4] = i1;
					setup.offset[5] = i2;
					putl(setup.offset[3]); putc(' ');
					putl(setup.offset[4]); putc(' ');
					putl(setup.offset[5]);
					puts("\n>");
				}
				else puts("?\n>");
				break;

			case 8:									// "out"
				if(sscanf(sp, " out %d %d %d %d", &i, &outp0, &outp1, &outp2) > 0) out = i;
				else puts("?");
				puts("\n>");   
				break;

			case 9:									// "r"  чтение регистра
				putc('\n');
				if(sscanf(sp, "r %d", &i) == 1)
				{
					if(Parameters.read(i, &v) == 0)
					{
						puts("p"); putd(i); putc(':'); putl(v); putc('\n');
					}
					else puts("??\n");
				} 
				else puts("?\n");
				break;

			case 10:									// "w"  запись в регистр(ы)
				putc('\n');
				processCmd_Write(sp); 
				break;       
 		}	// switch
 	}	// if(sp=cgets())
}


//
static bool processCmd_Write(char *s)
{   
	char buffer[64];
	uint16_t n=0;
	int32_t i, v;
	bool error=false; 
	
	while(1)
	{
		while(*s && !(*s >= '0' && *s <='9')) s++;
		if(*s == 0)
		{
			puts("Ok\n");	
			return true; 
		}
				
		for(i=0; *s && *s != ' ' && i<19; i++) buffer[i] = *s++;
		
		buffer[i] = 0;
		if(sscanf(buffer, "%u=%d", &i, &v) == 2)
		{
			if(Parameters.write(i, v) != 0) error = true;
		} 
		else error = true;
		
		if(error)
		{
			sprintf(buffer, "error:%d\n", n);
			puts(buffer);
			return false;
		}                                
		n++;
	}
}


//
void processConsoleOutput(void)
{
}

//
void printSetup(void)
{
	puts(" s/n: "); 				putw(setup.serialNumber);
	puts("\n address: "); 	putw(setup.address);
	puts("\n fd: "); 				putw(setup.fd);
	puts("\n offset[0][1][2]: "); 
	putl(setup.offset[0]); putc(' '); putl(setup.offset[1]); putc(' '); putl(setup.offset[2]);
	puts("\n offset[3][4][5]: "); 
	putl(setup.offset[3]); putc(' '); putl(setup.offset[4]); putc(' '); putl(setup.offset[5]); 
	putc('\n');
}

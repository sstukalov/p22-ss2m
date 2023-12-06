#include "hal.h"

#include <stdio.h>
#include <string.h>

#include <constrinput.h>
#include <putx.h>

#include "version.h"
#include "coninput.h"
#include "tparameters.h"
#include "types.h"
#include "setup.h"
#include "periphery/eeprom1.h"

static bool processCmd_Write(char *s);

//-------------------------------------------------------------------
// сообщения при выполнении команд обращения к EEPROM
const char
	UNKNOWN_RC[]=		"unknown retcode",
	WR_START[]=			"start writing",
	WR_NOTCOMP[]=		"writing not complete",
	DEV_NOTRDY[]=		"device not ready",
	NOROOM[]=				"no room",
	NOHNDLS[]=			"no more handles";

//-------------------------------------------------------------------
// команды по rs232, обрабатываемые программой
const char* const UCommands =
	"?\\reset\\eepgh\\eepdh\\setv\\set\\setx\\setwr\\out\\r\\w";
	
static uint32_t out=0, outp0=0, outp1=0, outp2=0;

//-------------------------------------------------------------------
//
void processConsoleInput(void)
{
	static short command=0;
	int i, i1, i2;
	char *sp;       
  int32_t v;                 

	//---------------------------------------------------------
	// обработка команд от PC
	//---------------------------------------------------------
	if(cgetc()=='~') out = 0;

	sp=cgets();
//	if(sp) 	processInputData(sp); 
//	return;

	if(sp)
	{         
		// '/' - повтор предыдущей команды
		if(*sp!='/') command=cparse(UCommands, sp);

		switch(command)
		{
			default: break;

			case -1:
				puts("?\n>");
				break;

			case 0:									// "?" - help
				puts(UCommands);
				puts("\n>");
				break;

			//---------------------------------------------------------
			case 1:									// "reset"
				HAL::reset();

			//---------------------------------------------------------
			// вывод handles для всех страниц eeprom
			case 2:									// "eepgh"
				for(i=i1=0; i1>=0; i++)
				{
					HAL::strobeWDT();
					i1=EEPROM_GetPgHandle(i);
					if(i1!=-1 /*&& i1!=0xff*/)	
					{
						puts("page:"); putd(i); puts(" handle:"); putwx(i1); puts("\n");
					}              
					else i1 = -1;
				}
				puts(">");
				break;

			// удаление handle из eeprom
			case 3:									// "eepdh"
				if(sscanf(sp,"eepdh %x", &i)>0)
				{
					switch(EEPROM_DeleteHandle(i))
					{
						default:	sp=(char*)UNKNOWN_RC;		break;

						case 1:
							sp = (char*)"deleted\n";
  						HAL::startEepromWrite();
							break;

						case 0:		sp = (char*)"no such handle\n";	break;
						case -1:	sp = (char*)WR_NOTCOMP;		break;
					}
					puts("\nhandle #"); putd(i); puts(" : "); puts(sp);
					puts(">");
				}
//				else puts("?\r>");
				break;

			//---------------------------------------------------------
			// просмотр Setup
			case 4:									// "setv"
				puts("\n");
				if(sscanf(sp, " setv %d", &i)==1 && i<SETUP_NUM_ITEMS)
				{
					for(i1=0; i1<Setup[i]->nitems(); i1++)
					{
						putd(i1); puts(i1<10 ? "  " : " ");	// индекс
						puts(Setup[i]->name(i1));						// имя параметра
//						putdwx(Setup[i]->get(i1));						// значение
						putl(Setup[i]->get(i1));						// значение
//						puts("  0x"); putdwx(Setup[i]->get(i1));
						puts("\n");
					}
					puts(">");
				}
				else puts("?\n>");
				break;

			// установка значения отдельного элемента из Setup
			case 5:									// "set"
				puts("\n");
				if(sscanf(sp, " set %d %d %d", &i, &i1, &i2)==3 && i<SETUP_NUM_ITEMS)
				{        
					putd(i1); puts(i1<10 ? "  " : " ");	// индекс
					puts(Setup[i]->name(i1));						// имя параметра
					putl(Setup[i]->set(i1, i2));				// значение
					puts("\n>");
				}
				else puts("?\n>");
				break;

			// установка значения отдельного элемента из Setup - hex format
			case 6:									// "setx"
				puts("\n");
				if(sscanf(sp, " setx %d %d %x", &i, &i1, &i2)==3 && i<SETUP_NUM_ITEMS)
				{        
					putd(i1); puts(i1<10 ? "  " : " ");	// индекс
					puts(Setup[i]->name(i1));						// имя параметра
					putl(Setup[i]->set(i1, i2));				// значение
					puts("  (0x"); putdwx(Setup[i]->get(i1));
					puts(")\n>");
				}
				else puts("?\n>");
				break;

			// запись Setup в EEPROM
			case 7:								// "setwr"
				puts("\n");
				if(sscanf(sp, " setwr %d", &i)==1 && i<SETUP_NUM_ITEMS)
				{				
  				switch(writeEEPROM(i+1, Setup[i]->data(), Setup[i]->size()))
  				{
  					default:	sp=(char*)UNKNOWN_RC;	break;
  					
  					case 1:
  						sp=(char*)WR_START;		
  						HAL::startEepromWrite();
							break;           
							
  					case 0:		sp=(char*)WR_NOTCOMP;	break;
  					case -1:	sp=(char*)DEV_NOTRDY;	break;
  					case -2:	sp=(char*)NOROOM;			break;
  					case -3:	sp=(char*)NOHNDLS;		break;
  				}
  				puts(sp); puts("\n>");
  			}
				else puts("?\n>");
				break;

			//---------------------------------------------------------
			case 8:									// "out"
				if(sscanf(sp, " out %d %d %d %d", &i, &outp0, &outp1, &outp2) > 0) out = i;
				else puts("?");
				puts("\n>");   
				break;

			case 9:									// "r"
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

			case 10:									// "w"
				putc('\n');
				processCmd_Write(sp); 
				break;       

		//---------------------------------------------------------
 		}	// switch
 	}	// if(sp=cgets())
}

//*****************************************************************************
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

//*****************************************************************************
//
void processConsoleOutput(void)
{
/*	static uint32_t ticks=0;
	
	if(out == 0) return;
		
	if(HAL::difftime(ticks, NOW) >= MS_TO_TICKS(500))
	{
		ticks = NOW;                
		if(out == 1)		// вывод значений I Mean и RMS в кодах АЦП 
		{
			puts("mean;"); putw(adcSum[0].mean); putc(';'); putw(adcSum[1].mean); putc(';'); putw(adcSum[2].mean); putc(';');
			puts("rms;");  putw(adcSum[0].rms);  putc(';'); putw(adcSum[1].rms);  putc(';'); putw(adcSum[2].rms);  putc('\n');
		}
		if(out == 2)		// вывод значений Irms [мА] по трем группам
		{
			putw(rms[0]);  putc(';'); putw(rms[1]); putc(';'); putw(rms[2]);  putc('\n');
		}	
		if(out == 3)		// вывод битовых флагов ОС
		{      
			for(uint16_t i=DO_NUMBER; i; i--)
				putc(dOutsState & (1<<(i-1)) ? '1' : '0');
			putc('\n');
		}	
	}*/
	static uint32_t ticks=0;
	
	if(out == 0) return; 
	else if(HAL::difftime(ticks, NOW) >= MS_TO_TICKS(1000))
	{
		ticks = NOW;                
		if(out == 1)	
		{
      putc('\n');
		}
		else if(out == 2)
		{
/*			putdw(dataTicks);	putc(';');
			putdw(dataCnt);	putc(';');
			putl(outData[0]);	putc(';');
			putl(outData[1]);	putc(';');
			putl(outData[2]);
			if(dataInErrors)
			{                 
				putc(';');
				putl(dataInErrors);
			}
			putc('\n'); */
		} 
	}
}

// eeprom1.c
//
// revision: 2
//-----------------------------------------------------------------------------
// revision 2/10.11.09:
// - в eeprom_rd_page и eeprom_wr_page изменен способ доступа к массиву 
//   при операциях с CRC блока - при переносе на ARM возникли проблемы с
//   выравниванием при доступе к байтовому массиву через указатель на uint16_t.
//-----------------------------------------------------------------------------

/*
 *	EEPROM1.C
 *
 *	Организация чтения/записи EEPROM в виде логических блоков с проверкой CRC.
 *
 *	Для обращения к EEPROM используются функции
 *	EEPROM_INIT,EEPROM_RD_BLOCK,EEPROM_WR_BLOCK,
 *	определенные как вызовы соотв. функций для конкретного типа EEPROM.
 *
 *	Обращение выполняется к логическим блокам через дескриптор блока (handle).
 *	Блок может иметь любой дескриптор от 1 до (макс. значения для HNDL_T)-1, 
 *	Для неиспользуемых блоков handle=UNUSED.
 *
 *	Формат блока:
 *	0																- handle
 *	1 .. EEPROM_PG_SZ-2							- данные
 *	EEPROM_PG_SZ-2 .. EEPROM_PG_SZ	- CRC16 по handle+данные
 *
 *	Блок может занимать несколько смежных страниц.
 *	Все пространство EEPROM логически разбито на 2 половины - основную и резервную.
 *	Резервная часть полностью дублирует основную.
 *	При каждой операции записи данные записываются в основную и резервную части.
 *
 *	Для индексации блоков ведется каталог, каталог хранится в ОЗУ.
 *	Один элемент каталога соответсвует одной странице основной части EEPROM.
 *	В каждом элементе каталога хранится handle для соотв. страницы.
 *	При вызове initEEPROM считываются handle из всех страниц основной части и
 *	заносятся в каталог. При ошибке чтения основной страницы считывется резервная.
 *	
 *  03.06.08  Исключено обращение к ext. WDT
 */
 
#include <port.h>
#include <crc16.h>
#include "eeprom1.h"
#include "eeprom_def.h"

#include <putx.h>

//#define DEBUG_01
//#define		PUTS(s)	puts(s);		// debug
#define		PUTS(s)

// !!! ------------------------------------------------------------------------
//#pragma section DATA=eeprom1, locate=0x152		// <<<
// !!! ------------------------------------------------------------------------

typedef unsigned char PN_T;				// исп. для нумерации страниц
typedef unsigned char PSZ_T;			// исп. для нумерации байтов в пределах страницы
                                
// !!! ------------------------------------------------------------------------
#define WR_TICKS		12	// число вызовов timeslice в течение цикла записи flash (10мс + запас)
// !!! ------------------------------------------------------------------------

// состояние операции EEPROM - см. eeprom_state
#define	ST_WR_ERR		0x01					// ошибка записи
#define	ST_WR_FPG		0x02					// запись свободной страницы (данных нет)

#define HNDL_SZ		sizeof(HNDL_T)	// число байт для хранения handle

#define UNUSED			0xff
#define CAT_SZ_B		(EEPROM_PG_N>>1)			// размер каталога, байт = число страниц/2
#define RES_PAGE(p)	(p+(EEPROM_PG_N>>1))	// номер резервной страницы для p

//-----------------------------------------------------------------------------
uint8_t eeprom_rd_page(PN_T p);
uint8_t eeprom_wr_page(PN_T p, PSZ_T n);
PN_T eeprom_getpg(HNDL_T handle);
PN_T eeprom_getfreepg(PN_T n);

//-----------------------------------------------------------------------------
uint8_t	eeprom_buf[EEPROM_PG_SZ],		// буфер для чтения/записи 
        eeprom_cat[CAT_SZ_B];				// каталог
uint8_t eeprom_state;								// состояние операции, см. ST_..

PN_T		wr_p,			// начальный номер страницы для записи
				wr_pn,		// общее число страниц для записи
				wr_pc;		// счетчик числа записанных страниц
HNDL_T	wr_hndl;	// handle для текущего записываемого блока
uint8_t		*wr_data;	// данные для записи
uint16_t	wr_bn,		// число байт для записи          handle в начале страницы не считается
          wr_bc;		// счетчик числа записанных байт  -//-//-

uint16_t	wr_ticks;	// счетчик кол-ва вызовов timeslice с момента 
                    // начала последней записи - см. WR_TICKS_LIM

//-----------------------------------------------------------------------------
// Write to EEPROM request routine, 
// it's return since write initiated immediatly
// Paremeters :
// handle - unique data identificator 
// data - data for storing
// n - data size 
// Return :
// > 0 if request is start successly
//  0 - in process (other request executing)
// -1 - malfunction
// -2 - no room 
// -3 - no more handles available
int writeEEPROM( HNDL_T handle, const uint8_t* data, uint16_t n )
{
	PSZ_T	i;

	if(wr_p != UNUSED) return 0;				// write in process
	
PUTS("/wr0");
	wr_pn = n/(EEPROM_PG_D_SZ-HNDL_SZ) + (n%(EEPROM_PG_D_SZ-HNDL_SZ) ? 1 : 0);	// число страниц
	wr_p = eeprom_getpg(handle);			// получить номер начальной страницы для handle
	if(wr_p == UNUSED) 								// handle ранее не использовался
	{
PUTS("/wr1");
		wr_p = eeprom_getfreepg(wr_pn);	// выделить блок из pn свободных страниц
		if(wr_p == UNUSED) return -2;
PUTS("/wr2");
		for(i=wr_p; i<wr_pn+wr_p; i++)	// зафиксировать изменения в каталоге
			eeprom_cat[i] = handle;
	}
	              
	wr_hndl = handle;
	wr_pc = 0;	wr_bn = n; wr_bc = 0; wr_data = (uint8_t*)data;
	wr_ticks = WR_TICKS;
	eeprom_state &= ~1;		// сбросить флаг ошибки записи
	return 1;
}

//-----------------------------------------------------------------------------
// End of write awaiting routine,
// it's check for complete and return immediatly
// Return last request state:
// > 0 if write complete ( or not executed since power up )
//  0 - in process
// -1 - malfunction
// -2 - no room 
int awaitWriteEEPROM( void )
{
	if(eeprom_state & 1)	return -1;	// ошибка записи
	return wr_p==UNUSED ? 1 : 0;
}
                             
//-----------------------------------------------------------------------------
// Read from EEPROM request routine, 
// it's not returning while data reading
// Paremeters :
// handle - unique data identificator 
// data - data for storing
// n - data size 
// Return :
// 2	- данные считаны из резервного блока, требуется перезапись данных для handle
// 1	- Ok
// 0	- устройство не готово
// -1 - handle не обнаружен
// -2	- ошибка CRC для основного и резервного блоков
int readEEPROM( HNDL_T handle, uint8_t* data, uint16_t n )
{                      
	PN_T	p,		// номер страницы
				pn,		// число страниц для обработки
				i, i0;
	uint8_t	b, ret=1;
	uint16_t	bc;		// счетчик скопированных байт
	
	pn = n/(EEPROM_PG_D_SZ-HNDL_SZ) + (n%(EEPROM_PG_D_SZ-HNDL_SZ) ? 1 : 0);
	p = eeprom_getpg(handle);					// получить номер начальной страницы для handle
	if(p == UNUSED) return -1;				// handle не обнаружен
	
	for(i=0, bc=0; i<pn; i++, p++)		// по всем страницам
	{             
		b = eeprom_rd_page(p);					// чтение страницы в eeprom_buf
		if(b==1) return 0;							// устройство не готово
		if(b==2)												// ошибка CRC
		{
			if(eeprom_rd_page(RES_PAGE(p)))		// чтение резервной страницы
				return -2;											// полный облом
		}
			else ret=2;	// резервная считалась, уведомить вызывающего
		
		// копирование очередного считанного блока в польз. буфер
		for(i0=HNDL_SZ; i0<EEPROM_PG_D_SZ && bc<n; i0++, bc++)	
			data[bc] = eeprom_buf[i0];										
	}                            
	return ret;
}

//-----------------------------------------------------------------------------
//
// Инициализация аппаратного интерфейса и заполнение каталога.
// 1	- чистая м/сх
// 0	- Ok
// -1 - устройство не готово
//
int initEEPROM(void)
{
	int ret=1;
	PN_T	i;
	uint8_t	b;

	EEPROM_INIT();	// инициализация аппаратного интерфейса
	eeprom_state=0; wr_p=UNUSED;
	                                     
#ifdef DEBUG_01
	// чтение каталога
	for(i=0; i<1; i++)		// читаем одну страницу
	{             
PUTS("/i0");
		b = eeprom_rd_page(i);					// чтение страницы в eeprom_buf
		if(b==1) return -1;							// устройство не готово
		if(b==0)
		{
			eeprom_cat[i] = eeprom_buf[0];			// handle
			if(eeprom_cat[i] != UNUSED)
			{
				PUTS("+");	                    
				ret=0;	// что-то есть
			}
		}
		else
		{
			PUTS("-");	                    
			eeprom_cat[i] = UNUSED;					// чистая страница
		}
	}                                 
#else
	// чтение каталога
	for(i=0; i<CAT_SZ_B; i++)		// по всем байтам каталога
	{             
//		STROBE_EXT_WDT;
PUTS("/i0");
		b = eeprom_rd_page(i);					// чтение страницы в eeprom_buf
		if(b==1) return -1;							// устройство не готово
		if(b==2)												// ошибка CRC
			if(eeprom_rd_page(RES_PAGE(i))==0)	// чтение резервной страницы
			{
PUTS("/i1");	                    
				b=0;	// Ok
			}            
		if(b==0)
		{
			eeprom_cat[i] = eeprom_buf[0];			// handle
			if(eeprom_cat[i] != UNUSED)
			{
				PUTS("+");	                    
				ret=0;	// что-то есть
			}
		}
		else
		{
			PUTS("-");	                    
			eeprom_cat[i] = UNUSED;					// чистая страница
		}
	}                                 
#endif
	return ret;
}

/*
#define ID_SZ	20	// identify size

// check EEPROM identify up to 20 chars 
// (program name and version usually) and CRC 
// If real identify stored in EEPROM not coincided
// then EEPROM is initialized for further use (e.q. erased)
// with new identify string
// This routine not returning while all needed operations 
// fully  completed (and not use EEPROMtimeSlice )
// identify имеет фиксированную длину (см. ID_SZ);
// Return :
// 2	- выполнена инициализация EEPROM
// 1	- считаны имеющиеся данные
// -1 - malfunction
int initEEPROM( const char* identify )
{
	int ret=1;
	uint16_t	i, i0, l;
	PSZ_T	bc;
	uint8_t	b;

	EEPROM_INIT();	// инициализация аппаратного интерфейса
	eeprom_state=0; wr_p=UNUSED;
	                                     
	// чтение каталога
	for(i=0, bc=0; i<CAT_SZ_P; i++)		// по всем страницам
	{             
PUTS("/i0");	
		b = eeprom_rd_page(i);					// чтение страницы в eeprom_buf
		if(b==1) return -1;							// устройство не готово
		if(b==2)												// ошибка CRC
			if(eeprom_rd_page(RES_PAGE(i)))		// чтение резервной страницы
			{
PUTS("/i1");	
				// инициализация каталога
				for(i=0; i<CAT_SZ_B; i++) eeprom_cat[i] = UNUSED;	// пустой каталог
				// а записывать сейчас не будем, т.к. это будет сделано автоматически
				// после записи initstring
				break;
			}
			else
			{
PUTS("/i3");	
				// резервная считалась, записать в основной блок
				if(eeprom_wr_page(i, EEPROM_PG_D_SZ)) return -1;
PUTS("/i4");	
				// задержка на время записи страницы - 12 мс
				for(l=0; l<12000; l++){__wait_nop();__wait_nop();__wait_nop();}
			}
		
PUTS("/i5");	
		for(i0=0; i0<EEPROM_PG_D_SZ && bc<CAT_SZ_B; i0++, bc++)	// копирование очередного считанного
			eeprom_cat[bc] = eeprom_buf[i0];											// блока 
	}                            
	
PUTS("/i6");	
	if(readEEPROM(0, (uint8_t*)identify, ID_SZ) > 0) return 1;
	
PUTS("/i7");	
	// начало записи
	if(writeEEPROM(0, (uint8_t*)identify, ID_SZ) <= 0) return -1;
             
  i0=ID_SZ/EEPROM_PG_D_SZ + (ID_SZ%EEPROM_PG_D_SZ ? 1 : 0);	// число страниц под identify
//	for(i=0; i<(i0+CAT_SZ_P)<<1; i++)		// пишется identify+каталог и резервные блоки к этому
	while(1)
	{
PUTS("/i8");	
		STROBE_EXT_WDT;
		wr_ticks = WR_TICKS;
		EEPROMtimeSlice();
		// задержка на время записи страницы - 12 мс
		// ЭТОТ ЦИКЛ ВЫПОЛНЯЕТСЯ РОВНО 1 мкc
		for(l=0; l<12000; l++){__wait_nop();__wait_nop();__wait_nop();}
		ret = awaitWriteEEPROM();
		if(ret>0) return 2;
		if(ret<0) return -1;
	};
}
*/
//-----------------------------------------------------------------------------
// periodically called routine given time quantum for 
// some internal processing (e.q. for write process) 
// must be use minimal possible runtime
void EEPROMtimeSlice( void )
{               
	register PSZ_T i;

	if(wr_p == UNUSED) return;				// запись не выполняется
	if(++wr_ticks < WR_TICKS) return;	// прошло недостаточно времени с начала записи
	
	if(wr_pc == wr_pn)							// текущий блок записан полностью
	{
		if(wr_p < (EEPROM_PG_N>>1))		// это был основной блок
		{
PUTS("/ts1");
			wr_p = RES_PAGE(wr_p);			// теперь запись резервного блока
			wr_bc = 0; wr_pc = 0;
		}           
		else													// все выполнено
		{
PUTS("/ts3");
			wr_p = UNUSED;
			eeprom_state &= ~(ST_WR_ERR | ST_WR_FPG);
			return;			// запись завершена
		}
	}

PUTS("/ts4");
	if(!(eeprom_state & ST_WR_FPG))	// FPG->write free page
	{
PUTS("/ts5");
		// запись очередной страницы
		((HNDL_T*)eeprom_buf)[0]=wr_hndl;		// первый элемент - handle
		for(i=HNDL_SZ; i<EEPROM_PG_D_SZ && wr_bc<wr_bn; i++)	// копировать данные в буфер
			eeprom_buf[i] = wr_data[wr_bc++];
	}
	else
	{	// запись страницы с handle=UNUSED
PUTS("/ts6");
		((HNDL_T*)eeprom_buf)[0] = (HNDL_T)UNUSED;
		wr_bc+=EEPROM_PG_D_SZ;			
		i=sizeof(HNDL_T);
	}

	if(eeprom_wr_page(wr_p+wr_pc, i))			
	{         
PUTS("/ts7");
		wr_p = UNUSED;
		eeprom_state |= 1;					// ошибка записи
		return;	
	}
	wr_ticks = 0;		// сбросить счетчик после записи
	wr_pc++;			
	return;
}

//-----------------------------------------------------------------------------
//
// Удаление handle. 
// Помечает блок, занятый под handle, как неиспользуемый.
// Возврат:
// 1	- Ok
// 0	- handle не обнаружен
// -1	- не окончен предыдущий цикл записи
//
int EEPROM_DeleteHandle(HNDL_T handle)
{
	register PSZ_T i,pc;
	PN_T pn;
	                
	for(i=pc=0; i<CAT_SZ_B; i++)
		if(eeprom_cat[i]==handle)
		{     
			if(!pc) pn=i;							// номер первой страницы для handle
			eeprom_cat[i] = UNUSED;
			pc++;											// счетчик страниц
		}
	if(!pc) return 0;
	if(awaitWriteEEPROM() == 0) return -1;

//	for(i=0; i<EEPROM_PG_D_SZ; i++)	// данные для чистой страницы
//		eeprom_buf[i] = UNUSED;

	eeprom_state |= ST_WR_FPG;	// write free page
	wr_hndl = UNUSED;
	wr_p = pn;									// инициировать запись каталога
	wr_pn = pc;									// число страниц
	wr_bn = pc*EEPROM_PG_D_SZ;	// общее число байт
	wr_data = 0;
	wr_bc = 0; wr_pc = 0;
	return 1;
}

//-----------------------------------------------------------------------------
//
// Возвращает handle для страницы с номером pgn
// При некорректном pgn возвращает -1 
//
int EEPROM_GetPgHandle(unsigned pgn)
{
	if(pgn>=CAT_SZ_B) return -1;
	return eeprom_cat[pgn];
}

//=============================================================================
//				ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
//=============================================================================
// 
// Чтение страницы в eeprom_buf с проверкой CRC.
// p		- номер страницы для чтения
// Возврат:
// 0		- Ok
// 1		- устройство не готово
// 2		- ошибка CRC
//
uint8_t eeprom_rd_page(PN_T p)
{
	register PSZ_T cc;
	register uint16_t crc;
	uint16_t crc1;
	
PUTS("/rdp0");	
	if(EEPROM_RD_BLOCK(EEPROM_PG_SZ*p, eeprom_buf, EEPROM_PG_SZ)!=0) return 1;
PUTS("/rdp1");	
	
	for(cc=0, crc=0; cc<EEPROM_PG_D_SZ; cc++)
		crc = UpdateCRC16(eeprom_buf[cc], crc);
	
	crc1 = eeprom_buf[cc+1];
	crc1 <<= 8;
	crc1 |= eeprom_buf[cc];
	
#ifdef DEBUG_01
	for(cc=0; cc<EEPROM_PG_SZ; cc++)
	{
		PUTS(" "); putbx(eeprom_buf[cc]);
	}

	PUTS(" CRC="); putwx(crc);
//	PUTS("/"); putwx(((uint16_t*)eeprom_buf)[EEPROM_PG_D_SZ>>1]);
	PUTS("/"); putwx(crc1);
#endif
		
//	return crc==((uint16_t*)eeprom_buf)[EEPROM_PG_D_SZ>>1] ? 0 : 2;
	return crc == crc1 ? 0 : 2;
}

//-----------------------------------------------------------------------------
// 
// Запись страницы из eeprom_buf с добавлением CRC.
// p		- номер страницы для записи
// n		- число байт для записи, максимум EEPROM_PG_D_SZ
// Возврат:
// 0		- Ok
// 1		- устройство не готово
//
uint8_t eeprom_wr_page(uint8_t p, PSZ_T n)
{
	register PSZ_T cc;
	register uint16_t crc;  
	
//	assert(n<=EEPROM_PG_D_SZ);
	
	for(cc=0, crc=0; cc<n; cc++)							// подсчет crc по данным
	{
PUTS("/wrp0");	
		crc = UpdateCRC16(eeprom_buf[cc], crc);
	}

	for(; cc<EEPROM_PG_D_SZ; cc++)						// дополнить до страницы
	{        
PUTS("/wrp1");	
		eeprom_buf[cc] = 0xff;		// естественное состояние для flash
		crc = UpdateCRC16(0xff, crc);
	}
//	((uint16_t*)eeprom_buf)[EEPROM_PG_D_SZ>>1] = crc;
	eeprom_buf[cc++] = crc & 0x00ff;
	eeprom_buf[cc]   = crc >> 8;
	
PUTS("/wrp2");	
	if(EEPROM_WR_BLOCK(EEPROM_PG_SZ*p, eeprom_buf, EEPROM_PG_SZ)!=0) return 1;
PUTS("/wrp3");	
	return 0;
}

//-----------------------------------------------------------------------------
//     
// Поиск начальной страницы для handle
// Возврат:
// UNUSED - handle в каталоге не найден
// иначе - номер страницы
//
PN_T eeprom_getpg(HNDL_T handle)
{
	register PSZ_T i;
	for(i=0; i<CAT_SZ_B; i++)
		if(eeprom_cat[i]==handle) return i;
	return UNUSED;
}
                
//
// Поиск n последовательно расположенных свободных страниц
// Возврат:
// UNUSED - не найдено
// иначе - номер первой страницы в блоке
//
PN_T eeprom_getfreepg(PN_T n)
{
	register PSZ_T i=0;
	register PN_T p, pn;
                                 
  do
  {                                   
  	// найти первую свободную страницу
		for(; i<CAT_SZ_B; i++)					
			if(eeprom_cat[i]==UNUSED)
			{
				p=i; break;
			}
PUTS("/gfp0");			                                
		// подсчет числа следующих свободных страниц
		for(pn=1; ; i++, pn++)
		{
			if(i==CAT_SZ_B) return UNUSED;		// конец каталога
			if(eeprom_cat[i]!=UNUSED) break;	// страница используется
			if(pn==n) return p;								// найдено дост. кол-во свободных страниц
		}
	}while(1);
}

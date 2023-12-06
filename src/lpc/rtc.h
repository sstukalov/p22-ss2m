// rtc.h
//
// –абота с RTC LPC1xxx 
//
// Target: LPC1xxx
//
// 09.12.11  ћодификаци€ под Cortex:
//   - обращение к регистрам через указатель;
//   - исключено setupPrescaler ввиду отсутстви€ соотв. регистров;
//
// 11.12.11 ѕоле dayOfMonth переименовано в date.
//
// 08.01.12 - правка init - исключен второй аргумент дл€ выбора источника Fclk;
//            в LPC17xx изменено значение бита CCR.4 - в LPC2xxx выбирал источник
//            тактировани€, теперь - разрешение калибровки;
//          - правка setDateTime - операции выполн€ютс€ с сохранением бита CCALEN.
//   
// TODO:
// - поддержка калибровки;
//
// 

#ifndef RTC_H
#define RTC_H


#include <port.h>

#if !defined(__T_DATE_TIME)
#define __T_DATE_TIME
typedef struct tagDateTime
{
	uint16_t	year;
	uint8_t		month, 
				date,
				hours,
				minutes,
				seconds,
				reserved;
}TDateTime;                
#endif

namespace HAL
{
	class T_LPC1xxx_RTC
	{                    
		protected:
			union T_CTIME0
			{
				struct 
				{
					unsigned long	seconds		:6;
					unsigned long						:2;
					unsigned long	minutes		:6;
					unsigned long						:2;
					unsigned long	hours			:5;
					unsigned long						:3;
					unsigned long	dayOfWeek	:3;
					unsigned long						:5;
				}bits;      
				unsigned long data;
				T_CTIME0(const unsigned long v) : data(v) {}
			  operator unsigned long() const { return data;}
			};
			
			union T_CTIME1
			{
				struct 
				{
					unsigned long	date	:5;
					unsigned long							:3;
					unsigned long	month				:4;
					unsigned long							:4;
					unsigned long	year				:12;
					unsigned long							:4;
				}bits;      
				unsigned long data;
				T_CTIME1(const unsigned long v) : data(v) {}
			  operator unsigned long() const { return data;}
			};

		public:                            

			// инициализаци€                                   
			// clckEnable		- разрешить работу RTC
			void init(bool clckEnable)
			{
				LPC_RTC->CCR = 0x10;					// сбросить CLKEN
				if(clckEnable)
					LPC_RTC->CCR = 0x11;
			}         

			void reset(void)
			{
				LPC_RTC->CCR = 2;

				LPC_RTC->SEC 		= 0;
				LPC_RTC->MIN 		= 0;
				LPC_RTC->HOUR 		= 0;
				LPC_RTC->DOM			= 1;
				LPC_RTC->MONTH 	= 1;
				LPC_RTC->YEAR 		= 0;  
			}                                        
			
			// 
/*			void setupPrescaler(uint32_t preint, uint32_t prefrac)
			{  
				LPC_RTC->PREINT = preint;
				LPC_RTC->PREFRAC = prefrac;
			} */
				
			
			inline void getDateTime(TDateTime* dt)
			{      
				T_CTIME0 ct0(LPC_RTC->CTIME0);
				T_CTIME1 ct1(LPC_RTC->CTIME1);
				dt->year 				= ct1.bits.year;
				dt->month				= ct1.bits.month;
				dt->date	= ct1.bits.date;
				dt->hours				= ct0.bits.hours;
				dt->minutes			= ct0.bits.minutes;
				dt->seconds			= ct0.bits.seconds; /*
				dt->year 				= YEAR;
				dt->month				= MONTH;
				dt->date	= DOM;
				dt->hours				= HOUR;
				dt->minutes			= MIN;
				dt->seconds			= SEC; */
			}

			inline void setDateTime(TDateTime* dt)
			{      
				uint32_t r = LPC_RTC->CCR, mask;
				mask = r & 0x10;									// определить состо€ние бита CCALEN
				LPC_RTC->CCR = 0x02 | mask;				// reset RTC
				LPC_RTC->SEC 		= dt->seconds;
				LPC_RTC->MIN 		= dt->minutes;
				LPC_RTC->HOUR 	= dt->hours;
				LPC_RTC->DOM		= dt->date;
				LPC_RTC->MONTH 	= dt->month;
				LPC_RTC->YEAR 	= dt->year;
				LPC_RTC->CCR = mask;							// останов 
				LPC_RTC->CCR = 0x01 | mask;				// пуск
			}
	};
};

#endif

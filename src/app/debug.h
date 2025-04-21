// debug.h
                    
#ifndef DEBUG_H
#define DEBUG_H

#if !defined	NDEBUG

	#include <putx.h>

//	#define	DEBUG_INIT
//	#define DEBUG_ADC_CONTROL					// TaskDataIn - управление измерением
	#define DEBUG_ADC_DATA							// информация о данных измерения
	#define DEBUG_ADC_SAMPLES					// вывод значений отсчетов
//	#define DEBUG_ADC_AVERAGE					// вывод усредненных значений для блока данных
//	#define DEBUG_PROTOCOL_MESSAGES
	#define DEBUG_DATA_HIIO						// передача данных на ВУ


	#define DEBUG_SIMULATE_DATA				// имитация данных АЦП
	
#endif	// NDEBUG

// Вывод в лог: <ticks: строка>
#define putlog(s) { putdw(TICKS_TO_MS(now)); puts(s); }
 
#endif	// DEBUG_H

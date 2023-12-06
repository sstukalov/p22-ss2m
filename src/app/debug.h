// debug.h
                    
#if !defined __DEBUG_H
#define      __DEBUG_H

#define	DEBUG_INIT							// выносим за NODEBUG

#if !defined	NDEBUG

extern "C" {
#include <putx.h>
}

	#define DEBUG_ADC_CONTROL			// TaskDataIn - управление измерением
	#define DEBUG_ADC_DATA				// информация о данных измерения
//	#define DEBUG_ADC_SAMPLES				// вывод значений отсчетов
	#define DEBUG_PROTOCOL_MESSAGES

//	#define DEBUG_SIMULATE_DATA			// имитация данных АЦП
	
#else 
	#ifdef	DEBUG_INIT
		extern "C" {
		#include <putx.h>
		}
	#endif
#endif	// NDEBUG
 
#endif	// __DEBUG_H

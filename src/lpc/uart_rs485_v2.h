// uart_rs485_v2.h
//
// target: LPC2xxx
//            
// UART с поддержкой управления передатчиком RS485.
//
// 08.04.2013  iss4  добавлен класс T_UART_RS485_RE_DE с поддержкой раздельного
//                   управления приемником и передатчиком

#ifndef UART_RS485_H
#define UART_RS485_H

#include <uart_v2.h>


namespace HAL
{
	//***************************************************************************
	// RS485 с совмещенным управлением приемником и передатчиком
	//***************************************************************************

	class T_UART_RS485 : public T_UART
	{
		protected:
			bool deActive;			// активный уровень для вывода pDE, соотв. включенному передатчику
			Pin		pDE;					// разрешение передатчика RS485, активный уровень задается значением deActive

			// Вызывается перед началом передачи
			virtual void onTransmit(void)
			{
				pDE.set(deActive); 							// Tx on
			}
				
			// Вызывается при завершении передачи
			virtual void onTransmitEnd(void)
			{
				pDE.set(!deActive);
			}
			
		public:
			T_UART_RS485(uint8_t* aTxBuffer, uint16_t size, TBuffer* aRxBuffer, bool deActiveLevel, Pin de) :
				T_UART(aTxBuffer, size, aRxBuffer),                        
				deActive(deActiveLevel),
				pDE(de)
				{
					pDE.set(!deActive);		pDE.out();
				}
	};


	//***************************************************************************
	// RS485 с раздельным управлением приемником и передатчиком
	// Дополнительно поддерживаются операции перевода в powerDown и выхода из PD.
	//***************************************************************************

	class T_UART_RS485_RE_DE : public T_UART
	{
		protected:
			bool 	deActive,			// активный уровень для вывода pDE, соотв. включенному передатчику
						reActive;			// активный уровень для вывода pRE, соотв. включенному выходу приемника
			Pin		pDE,					// разрешение передатчика RS485, активный уровень задается значением deActive
						pRE;					// разрешение выхоада приемника RS485, активный уровень задается значением reActive

			// Вызывается перед началом передачи
			virtual void onTransmit(void)
			{
				pRE.set(!reActive);							// Rx off
				pDE.set(deActive); 							// Tx on
			}
				
			// Вызывается при завершении передачи
			virtual void onTransmitEnd(void)
			{
				pDE.set(!deActive);
				pRE.set(reActive);
			}

		public:
			T_UART_RS485_RE_DE(uint8_t* aTxBuffer, uint16_t size, TBuffer* aRxBuffer, bool deActiveLevel, Pin de, bool reActiveLevel, Pin re) :
				T_UART(aTxBuffer, size, aRxBuffer),                        
				deActive(deActiveLevel),
				reActive(reActiveLevel),
				pDE(de),
				pRE(re)
				{
					pDE.set(!deActive);		pDE.out();
					pRE.set(reActive);		pRE.out();
				}

			// Перевод драйвера в powerdown
			void powerDown(void)
			{
				pDE.set(!deActive);
				pRE.set(!reActive);
			}
      
      // Выход из powerdown
			void release(void)
			{
				pDE.set(!deActive);
				pRE.set(reActive);
			}
	};
};			// HAL
    
#endif	// __UART_RS485_H


// defines.h                           
//
// Project: reg3km

#ifndef DEFINES_H
#define DEFINES_H

//-----------------------------------------------------------------------------
//                         Идентификаторы устройства
//-----------------------------------------------------------------------------

#define DEVICE_ID            0x00220900
#define DEFAULT_SERIAL_N     0


//-----------------------------------------------------------------------------
//                         Аппаратная конфигурация
//-----------------------------------------------------------------------------

// ID используемого АЦП

#define ADC_ID_ADS1271      1271
#define ADC_ID_AD7767       7767

#ifndef ADC_ID
  #define ADC_ID            ADC_ID_ADS1271
//  #define ADC_ID            ADC_ID_AD7767
#endif

// Отношение выходной частоты дискретизации АЦП к внешней тактовой частоте АЦП:
//   Fd = Ft / ADC_FD_SCALE
#if (ADC_ID == ADC_ID_AD7767)
  #define ADC_FCLK_FD_SCALE    8
#else  
  #define ADC_FCLK_FD_SCALE    512
#endif


//-----------------------------------------------------------------------------
//                               Timing
//-----------------------------------------------------------------------------

#define FCCLK		          SystemCoreClock
#define FPCLK             (FCCLK/4)               // MCU peripherial clock
#define FPCLK_SSP         (FCCLK/4)               // SSP0 SSP1 peripherial clock
#define FPCLK_TIM1        (FCCLK/2)               // Timer1 peripherial clock

#define TICK_US						1000UL		              // tick period, microseconds
#define CLCK_T						1000UL		              // ticks per second
#define MS_TO_TICKS(ms)		((unsigned long)(ms))
#define TICKS_TO_MS(t)		(t)				


//-----------------------------------------------------------------------------
//                       Настройки периферии МК
//-----------------------------------------------------------------------------

// SSP clock, Hz

// При FCCLK=18.432 MHz и FPCLK_SSP=FCCLK/4 получаем ряд SSP_CLK:
//   384000 460800 576000 768000 1152000
// Проверено 1152000 с подключением к контроллеру через разъем и по кабелю.
// Время ввода данных с АЦП (12 bit * 6):
//   1152000  -  70 мкс
//    460800  - 170 мкс
#define ADC_SSP_CLK			  460800	        // ADS1271/AD7767

#define ADC_SSP_CLCK_DIV  (FPCLK_SSP/ADC_SSP_CLK)
// Для ввода данных с АЦП по прерываниям - длина слова 12 бит
#define SSP_CONFIG	      (11 | SSP_FF_SPI | SSP_CPOL0 | SSP_CPHA0) 


//-----------------------------------------------------------------------------
//                            Каналы связи
//-----------------------------------------------------------------------------
#define UART0_BAUD		  	115200
#define UART1_BAUD		  	115200
#define UART2_BAUD		  	115200

// размер буферов приема/передачи
#define UART0_TX_BUFFER_SIZE		 512      // RS232
#define UART0_RX_BUFFER_SIZE		  64
#define UART1_TX_BUFFER_SIZE		2048      // RS485 основной
#define UART1_RX_BUFFER_SIZE		 512
#define UART2_TX_BUFFER_SIZE		 128
#define UART2_RX_BUFFER_SIZE		 128

// Обмен с ВУ

#define PROTOCOL_DEFAULT_ADDRESS	  1		    // default self address
#define PROTOCOL_BROADCAST_ADDRESS	0xFF		// broadcast address
#define PROTOCOL_RX_TIMEOUT					3			  // таймаут приема, мс

// ID физических каналов связи
#define LINK_ID_RS232       0
#define LINK_ID_RS485       1
#define LINK_ID_RS485_2     2

// ID канала свзяи с ВУ - вынесен за диапазон физических каналов связи
#define LINK_ID_HI_IO				10


//-----------------------------------------------------------------------------
//                                  Система
//-----------------------------------------------------------------------------

#define MESSAGE_QUEUE_SIZE			16					// размер очереди сообщений 

//-----------------------------------------------------------------------------
//                               Буферизация данных
//-----------------------------------------------------------------------------

// Размер одного буфера данных - (SAMPLES_N * 3) x int32 + 8 байт заголовок TDataBuffer
#define SAMPLES_N					50				                          // число отсчетов (Int32 * NUMC) в буфере
#define DATA_N						(SAMPLES_N * NUMC)	                // число отсчетов Int32 в буфере
#define DATA_BUFFER_SIZE	((DATA_N)*(sizeof(int32_t)) + 8)		// размер TDataBuffer, байт
// 32768 - размер региона IRAM2
#define DATA_BUFFERS_N    (32768 / DATA_BUFFER_SIZE)          // число буферов данных

#define MAX_DATA_BUFFER_SIZE	DATA_BUFFER_SIZE                // для TDataBuffer и dataio

//-----------------------------------------------------------------------------
//                               Ввод данных
//-----------------------------------------------------------------------------

// Количество модулей АЦП
#define ADC_N				      2

// Количество каналов АЦП в одном модуле
#define NUMC				      3

// Даиапазоны номеров пакетов для АЦП1 и АЦП2
#define ADC1_PKT_MIN         1          
#define ADC1_PKT_MAX      1000
#define ADC2_PKT_MIN      1001
#define ADC2_PKT_MAX      2000

#define ADC_FD_MIN				 10						// мин.  Fd АЦП
#define ADC_FD_MAX       4000						// макс. Fd АЦП
#define ADC_FD_DEFAULT		100						// Fd АЦП


//-----------------------------------------------------------------------------
//                       Внешняя синхронизация
//-----------------------------------------------------------------------------

// Внешняя синхронизация выполняется импульсом на входе ExtSync (Rxd2).
// Программа отсчитывает длительность активного уровня сигнала, по заднему 
// фронту импульса при допустимой длительности импульса выполняется синхронизация.

// Управление использованием UART2 - один из вариантов
#define UART2_AS_EXT_SYNC               // вход внешней синхронизации
//#define UART2_AS_RS485                // RS485-2

#if defined(UART2_AS_EXT_SYNC) && defined(UART2_AS_RS485)
  #error "UART2_AS_EXT_SYNC and UART2_AS_RS485 both defined!"
#endif

#define EXT_SYNC_ACTIVE_LEVEL   1       // активный уровень сигнала синхронизации

// Допустимые пределы длительности импульса синхронизации, мс
#define EXT_SYNC_MIN_T          4       
#define EXT_SYNC_MAX_T          12       


//-----------------------------------------------------------------------------
//                        Управление устройством
//-----------------------------------------------------------------------------

// Маска для кода разрешения операции "Запись в регистр".
// Используется для записи в регистры, default недоступные для записи.
// В R14 записывается значение (R14_MASK_WR_REG | RegNumber), где RegNumber - номер регистра.
#define R14_MASK_WR_REG             0x1017'0000

#endif

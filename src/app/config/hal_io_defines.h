// hal_io_defines.h
//
// project: REG3K-S1
//
// PCB: SS2M-CTRL
//
// CPU: LPC1768

/*
  Для управления и ввода данных АЦП используются сигналы:
  - MISOx   входные данные SSP
  - SCLKx   тактирование SSP
  - SYNCx   синхронизация/старт преобразования - подключены к SSEL0/1, используются как GPIO
*/


// External WDT
#define EWDT_BASE			LPC_GPIO3_BASE		
#define EWDT_BIT			26

// Управление драйверами RS485
#define DE1_BASE		LPC_GPIO2_BASE      // UART1
#define DE1_BIT			5
#define DE2_BASE		LPC_GPIO2_BASE      // UART2
#define DE2_BIT			7

// ISP
#define SDBG_BASE			LPC_GPIO2_BASE		
#define SDBG_BIT			10 

// Включение питания SD card active 0 
#define nSDCPWRON_BASE		LPC_GPIO1_BASE
#define nSDCPWRON_BIT			9

// АЦП:nSYNC
#define ASYNC_BASE		LPC_GPIO1_BASE		
#define ASYNC_BIT			21
// АЦП2:nSYNC
#define ASYNC2_BASE		LPC_GPIO0_BASE		
#define ASYNC2_BIT		6

// АЦП:nRDY
// #define ARDY_BASE		LPC_GPIO2_BASE		
// #define ARDY_BIT			13

// TXD2
#define TXD2_BASE		LPC_GPIO2_BASE		
#define TXD2_BIT		8

// Вход внешней синхронизации - Rxd2 как GPIO input
#define EXTSYNC_BASE	LPC_GPIO2_BASE		
#define EXTSYNC_BIT		9

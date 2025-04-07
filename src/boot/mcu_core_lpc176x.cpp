// mcu_core_lpc176x.h
//
// Системные операции с МК.


#include <port.h>
#include "mcu_core.h"

namespace boot
{

__attribute__(( naked, noreturn )) void BootJumpASM(uint32_t SP, uint32_t RH)
{
  __asm("MSR      MSP,r0");
  __asm("BX       r1");
}

//-----------------------------------------------------------------------------
//                              McuCore
//-----------------------------------------------------------------------------

void McuCore::reset(void)
{
  NVIC_SystemReset();
}

// Проверка контрольной суммы таблицы векторов.
//
// The reserved Cortex-M3 exception vector location 7 
// (offset 0x001C in the vector table) should contain the
// 2’s complement of the check-sum of table entries 0 through 6.
// This causes the checksum of the first 8 table entries to be 0.
//
// true     Ok
// false    ошибка
bool McuCore::checkVectorsCs(uint32_t address)
{
  uint32_t* p = reinterpret_cast<uint32_t*>(address);
  uint32_t cs = 0;

  for(int i=0; i<8; i++)
    cs += p[i];

  return cs == 0 ? true : false;
}


// Запуск прикладной программы с адреса appAddress.
//
// https://community.st.com/t5/stm32-mcu-products/solved-stm32h7-bootloader-jumping-to-app-compiled-with/td-p/264709
void McuCore::runApp(uint32_t appAddress)
{
  uint32_t appStack;
  uint32_t appEntry;
 
//  HAL_RCC_DeInit();

  LPC_SC->CLKSRCSEL  = 0x01;          // set sysclk (12MHz) as clock source 
  LPC_SC->PLL0CON  = 0;               // disable PLL
  LPC_SC->PLL0FEED = 0xAA;
  LPC_SC->PLL0FEED = 0x55;
 
  // Disable all enabled interrupts and pending interrupt requests in NVIC
  for(int i = 0; i < 8; i++)
  {
    NVIC->ICER[i] = 0xFFFFFFFF;       // Disable all enabled interrupts in NVIC 
    NVIC->ICPR[i] = 0xFFFFFFFF;       // Clear all pending interrupt requests in NVIC 
  }
 
  //  Disable SysTick and clear its exception pending bit,
  //  if it is used in the bootloader, e. g. by the RTX.
  SysTick->CTRL = 0;
  SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk;
 
  // Disable individual fault handlers if the bootloader used them.
  SCB->SHCSR &= ~(SCB_SHCSR_USGFAULTENA_Msk | \
      SCB_SHCSR_BUSFAULTENA_Msk | \
      SCB_SHCSR_MEMFAULTENA_Msk);
 
  // Activate the MSP, if the core is found to currently run with the PSP. 
  if (CONTROL_SPSEL_Msk & __get_CONTROL())
  {
    // MSP is not active 
    __set_MSP(__get_PSP());
    __set_CONTROL(__get_CONTROL() & ~CONTROL_SPSEL_Msk);
  }
 
//  __HAL_RCC_SYSCFG_CLK_ENABLE();

  SCB->VTOR = appAddress;            // set vector table
 
  appStack = (uint32_t)*((__IO uint32_t*)appAddress);
  appEntry = (uint32_t)*(__IO uint32_t*)(appAddress + 4);
 
  // The final part is to set the MSP to the value found in the user application vector table
  // and then load the PC with the reset vector value of the user application. This can't be
  // done in C, as it is always possible, that the compiler uses the current SP. But that
  // would be gone after setting the new MSP. So, a call to a small assembler function is done.
  BootJumpASM(appStack, appEntry);
 
  while (1);
}


/*
void McuCore::runApp(uint32_t address)
{
//  void (*SysMemBootJump)(void);

  uint32_t* p = reinterpret_cast<uint32_t*>(address);

//  NVIC_SetVectorTable(NVIC_VectTab_FLASH, address);

  disable();

  SCB->VTOR = address;            // set vector table

//  SysMemBootJump = (void (*)(void)) (*((uint32_t *)(addr + 4)));

  __set_MSP(*p);                                          // Set Main Stack Pointer
 __set_CONTROL(__get_CONTROL( ) & ~CONTROL_SPSEL_Msk);    // Set Control Register
}
*/


};

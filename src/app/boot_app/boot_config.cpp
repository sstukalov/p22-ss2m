// boot_config.cpp
//
// Настройки приложения 

#include "boot_config.h"

namespace boot
{

/*-----------------------------------------------------------------------------
Конфигурация для варианта с размещением Application в начале FLASH МК,  
botloader в последнем секторе.

  Область      Адрес         Сектора     Размер
-------------------------------------------------------------
Application    0x00000000     0..20      224 kB     (4k*16 + 32k*5)
ImageInfo      0x00038000     21         256 Bytes       
Image          0x00038200     21..28     255.5 kB   (32k*8 - 500 B)
Bootloader     0x00078000     29         32 kB

ImageInfo размещается с начала сектора. В этом же секторе по смещению 0x200
размещается образ прошивки.
-----------------------------------------------------------------------------*/

Config_t config = 
{
  .MCU_ID                 = 0x00001768,
  .imageAddress           = 0x00038200,
  .imageInfoAddress       = 0x00038000,
  .imageInfoSignature     = 0xEEAA0001,
  .applicationAddress     = 0x00000000,
  .bootloaderAddress      = 0x00078000,
  // RAM_TOP - ISP_RAM_reserved - sizeof(u32)*2
//  .bootStateAddress       = (0x20083FFF+1 - 20 - 8)
  .bootStateAddress       = (0x2007C000 + 0x8000 - 20 - 8)
};

};


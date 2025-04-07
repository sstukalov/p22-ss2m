// boot_config.h
//
// Ќастройки хранени€ прошивки

#ifndef BOOT_CONFIG_H
#define BOOT_CONFIG_H

#include <stdint.h>

namespace boot
{
using Config_t = struct config_t
{
  uint32_t
    MCU_ID,
    imageAddress,          // адрес прошивки на носителе
    imageInfoAddress,           // адрес ImageInfo на носителе
    imageInfoSignature,         // сигнатура используемой версии ImageInfo
    applicationAddress,            // адрес Application в RO ROM
    bootloaderAddress,			      // адрес загрузчика в RO ROM
    bootStateAddress;           // адрес состо€ни€_процесса_запуска в RAM
};

extern Config_t config;
};

#endif

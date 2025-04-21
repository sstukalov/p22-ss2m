// boot_app.h
//
// Выполнение действий при записи прошивки.

#ifndef BOOT_APP_H
#define BOOT_APP_H

#include <stdint.h>

#include <mcu_core.h>
#include <lpc_image_write.h>
#include <lpc_image_read.h>
#include <sectors_map_lpc17xx.h>
#include <image_info.h>
#include "boot_app_types.h"

namespace boot_app
{

class BootApp
{
private:
  static const uint16_t kRamBufferSize  = 512;

  boot::McuCore         core;
  boot::LpcImageWrite   imageWrite;
  boot::LpcImageRead    imageRead;

  uint8_t ramBuffer[kRamBufferSize];

  // Чтение ImageInfo в ii
  //
  // retval   true    Ok
  //          false   ошибка контроля crc
  bool loadImageInfo(boot::ImageInfo_t *ii);

public:
  // Способ контроля CRC прошивки
  static const uint16_t kCrcInImage       = 0,    // CRC32 в последних 4-х байтах образа
                        kCrcInImageInfo   = 1;    // ImageInfo.crc

  //
  BootApp(void)
  {
    imageWrite.init();
    imageWrite.setup(&sectorsMap_Lpc1768);
    imageRead.init();
  }

  // Получение структуры DeviceInfo
  bool getDeviceInfo(DeviceInfo_t* deviceInfo);

  // Стирание секторов
  bool erase(uint32_t start, uint32_t end);

  // Запись RAM буфер -> FLASH
  bool ramToFlash(uint32_t flashAddress, uint32_t size);

  // Контроль CRC образа
  //
  // Расчитывает CRC образа и сравнивает с контрольным значением CRC. 
  // Информация о размещении и размере образа считывается из ImageInfo.
  // При ошибке чтения ImageInfo (ошибка контроля CRC структуры) возвращает false.
  //
  // method     способ контроля CRC прошивки: kCrcInImage, kCrcInImageInfo
  //
  // return     true    Ok
  //            false   несоответствие CRC или ошибка контроля CRC для ImageInfo
  bool checkImageCrc(uint32_t method=kCrcInImage);

  // Запуск загрузчика - обновление прошивки - старт программы
  void runBootloader(void);

  // Запись данных в RAM буфер
  //
  // ramOffset        смещение в RAM буфере
  // data             данные для записи
  // size             размер данных
  bool writeToRam(uint16_t ramOffset, uint8_t* data, uint16_t size);

  // Возвращает номер версии загрузчика
  uint32_t getBootloaderVersion(void);
};

};    // namespace

#endif
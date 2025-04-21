// boot_loader.h

#ifndef BOOT_LOADER_H
#define BOOT_LOADER_H

#include <crc_calc.h>
#include "lpc_image_read.h"
#include "lpc_image_write.h"
#include "image_info.h"
#include "mcu_core.h"


namespace boot
{

class BootLoader
{
protected:
  McuCore       *core;
  I_Read        *srcRead;
  I_Write       *destWrite;
  ImageInfo_t   imageInfo;
  CrcCalc       *crcCalc;
  

  uint32_t      appAddress,             // адрес Application в FLASH МК
                bootStateAddress,       // адрес состояния_процесса_запуска в ОЗУ
                imageInfoAddress;       // адрес ImageInfo в srcRead


  // Чтение в imageInfo
  rcode_t loadImageInfo(void);
  
  // Запись прошивки в FLASH МК
  rcode_t writeImage(void);

  // Проверка наличия и корректности прошивки в FLASH МК
  rcode_t checkApp(void);

public:
  BootLoader(McuCore *acore, I_Read *asrcRead, I_Write *adestWrite, CrcCalc *acrcCalc) :
    core(acore),
    srcRead(asrcRead),
    destWrite(adestWrite),
    crcCalc(acrcCalc),
    imageInfoAddress(0)
  {
  }

  // Задание конфигурации приложения.
  //
  // aAppAddress            адрес Application в FLASH МК
  // aBootStateAddress      адрес состояния_процесса_запуска в ОЗУ
  // aImageInfoAddress      адрес ImageInfo в srcRead
  void setup(uint32_t aAppAddress, uint32_t aBootStateAddress, uint32_t aImageInfoAddress)
  {
    appAddress = aAppAddress;
    bootStateAddress = aBootStateAddress;
    imageInfoAddress = aImageInfoAddress;
  }

  // Получение текущего состояния процесса запуска.
  // См. kSt..
  uint32_t getBootState(void)
  {
    uint32_t* p = reinterpret_cast<uint32_t*>(bootStateAddress);
    return *p;
  }

  // Устанавливает состояние процесса запуска.
  // См. kSt..
  void setBootState(uint32_t newState)
  {
    uint32_t* p = reinterpret_cast<uint32_t*>(bootStateAddress);
    *p = newState;
  }

  // Отработка полного цикла бутлоадера.
  // Проверяет состояние_процесса_запуска и отрабатывает варианты:
  // a) запуск имеющейся прошивки
  // b) запись новой прошивки с носителя в FLASH
  // c) при отсутствии валидной прошивки - глухой цикл
  void run(void);

  // Бесконечный цикл на этапе старта.
  // Выполняется при отсутствии валидной прошивки.
  void idle(void);
};

};

#endif

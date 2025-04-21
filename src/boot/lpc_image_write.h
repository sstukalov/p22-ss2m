// lpc_image_write.h
//
// Запись в FLASH МК LPCxxxx

#ifndef LPC_IMAGE_WRITE_H
#define LPC_IMAGE_WRITE_H

#include "i_write.h"
#include "sectors_map.h"

namespace boot
{

//
// Реализация записи данных в FLASH МК с интерфейсом I_Write
//
class LpcImageWrite : public I_Write
{
protected: 
  SectorsMap_t*   sectorsMap;       // информация о секторах FLASH МК

  // Возвращает true, если address является началом сектора.
  bool isSectorStart(uint32_t address);

  // Возвращает номер сектора FLASH для адреса 
  // Если address не соответствует адресу в FLASH, возвращает 0xFFFFFFFF.
  uint32_t addressToSectorNum(uint32_t address);

public:
  virtual rcode_t init(void);

  // Стирание области памяти
  virtual rcode_t erase(uint32_t start, uint32_t size);

  // Запись данных из ОЗУ на носитель.
  //
  // start    начальный адрес в носителе
  // size     размер блока, байт -- 256 | 512 | 1024 | 4096
  // data     блок данных в ОЗУ  -- should be a word boundary
  //
  // return   kOk
  //          kBusy       
  //          kHwError    
  //          kRcInvalidData
  virtual rcode_t write(uint32_t start, uint32_t size, uint8_t* data);

  //
  void setup(SectorsMap_t* asectorsMap)
  {
    sectorsMap = asectorsMap;
  }

  // Стирание секторов с заданными номерами
  rcode_t eraseSectors(uint32_t startSec, uint32_t endSec);

};

};

#endif

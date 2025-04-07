// i_write.h

#ifndef I_WRITE_H
#define I_WRITE_H

#include "boot_common.h"

namespace boot
{

//
// Интерфейс записи на носитель
//
class I_Write
{
public:
  virtual rcode_t init(void) = 0;

  // Стирание области памяти
  virtual rcode_t erase(uint32_t start, uint32_t size) = 0;

  // Запись данных
  //
  // start    начальный адрес
  // size     размер блока, байт
  // data     указатель на блок данных
  //
  // return   kOk
  //          kBusy       
  //          kHwError    
  virtual rcode_t write(uint32_t start, uint32_t size, uint8_t* data) = 0;
};

};

#endif

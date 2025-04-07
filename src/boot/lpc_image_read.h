// lpc_image_read.h

#ifndef LPC_IMAGE_READ_H
#define LPC_IMAGE_READ_H

#include "i_read.h"

namespace boot
{

//
// Реализация чтения данных из FLASH МК с интерфейсом I_Read
//
class LpcImageRead : public I_Read
{
public:
  // Инициализация
  virtual rcode_t init(void)
  {
    return rcode_t::kRcOk;
  }

  
  // Возвращает тип носителя:
  // true     Прямой доступ к данным по адресу (FLASH МК) - 
  //          данные можно получать через getData().
  // false    Носитель требует операции чтения данных.
  //          Чтение выполняется через koadData().
  virtual bool isDirectAccess(void)
  {
    return true;
  }


  // Чтение данных из FLASH МК.
  // Просто возвращает указатель на блок памяти в FLASH.
  // Контроль значений аргументов не выполняется.
  //
  // start    начальный адрес
  // size     размер блока, байт
  // data     возвращает указатель на блок данных
  //
  // retval   kRcOk
  virtual rcode_t getData(uint32_t start, uint32_t size, uint8_t** data)
  {
    *data = reinterpret_cast<uint8_t*>(start);
    return rcode_t::kRcOk;
  }

  // Чтение данных с носителя.
  //
  // Для FLASH МК readData() используется для доступа к небольшим объемам,
  // поэтому реализовано через программное копирование.
  //
  // start    начальный адрес
  // size     размер блока, байт
  // data     буфер для приема данных
  //
  // retval   kOk
  //          kBusy
  //          kHwError    
  //          kCrcError
  virtual rcode_t readData(uint32_t start, uint32_t size, uint8_t* data)
  {
    uint8_t* dest = reinterpret_cast<uint8_t*>(start);
    uint8_t* src  = data;

    for(int i=0; i<size; i++)
      *dest++ = *src++;

    return rcode_t::kRcOk;
  }
};

};

#endif

// i_read.h

#ifndef I_READ_H
#define I_READ_H

#include "boot_common.h"

namespace boot
{

//
// Интерфейс чтения данных с носителя
//
class I_Read
{
public:
  // Инициализация
  virtual rcode_t init(void) = 0;

  // Возвращает тип носителя:
  // true     Прямой доступ к данным по адресу (FLASH МК) - 
  //          данные можно получать через getData().
  // false    Носитель требует операции чтения данных.
  //          Чтение выполняется через koadData().
  virtual bool isDirectAccess(void) = 0;

  // Получение данных с носителя.
  // При необходимости выполняет операции чтения данных.
  //
  // start    начальный адрес
  // size     размер блока, байт
  // data     возвращает указатель на блок данных
  //
  // retval   kOk
  //          kBusy
  //          kHwError    
  //          kCrcError
  virtual rcode_t getData(uint32_t start, uint32_t size, uint8_t** data) = 0;

  // Чтение данных с носителя.
  //
  // start    начальный адрес
  // size     размер блока, байт
  // data     буфер для приема данных
  //
  // retval   kOk
  //          kBusy
  //          kHwError    
  //          kCrcError
  virtual rcode_t readData(uint32_t start, uint32_t size, uint8_t* data) = 0;
};

};

#endif

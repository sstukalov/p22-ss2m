// mcu_core.h
//
// Системные операции с МК.

#ifndef MCU_CORE_H
#define MCU_CORE_H

#include <stdint.h>

namespace boot
{

class McuCore
{
protected:

public:
  void reset(void);

  // Проверка контрольной суммы таблицы векторов.
  //
  // true     Ok
  // false    ошибка
  bool checkVectorsCs(uint32_t address);

  // Запуск прикладной программы с адреса address.
  void runApp(uint32_t address);
};

};

#endif

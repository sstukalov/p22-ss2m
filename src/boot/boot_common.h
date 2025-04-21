// boot_common.h

#ifndef BOOT_COMMON_H
#define BOOT_COMMON_H

#include <stdint.h>

namespace boot
{

// Размер страницы для устройства хранения прошивки.
// Используется для задания минимального размера блока данных
// при записи в устройство хранения.
static const uint32_t kSourcePageSize   = 256;

// Состояние процесса запуска.
// Значение устанавливается прикладной программой или загрузчиком и
// заносится в ОЗУ по фиксированному адресу. 
// Неопределенное значение означает "холодный старт" - переход на загрузчик
// после включения устройства. В этом случае загрузчик переходит к проверке
// и запуску прикладной программы.
static const uint32_t
  kBootStateRunApp       = 0xB0AE0001,       // запуск программы
  kBootStateRunNewApp    = 0xB0AE0002,       // запуск программы после записи прошивки
  kBootStateWriteImage   = 0xB0AE0003,       // запись новой прошивки с носителя в FLASH
  kBootStateAppStarted   = 0xB0AE000F;       // программа запущена

// Адрес номера версии загрузчика относительно Config_t.bootloaderAddress.
// BootloaderVersion - значение Uint32, располагается в таблице векторов загручика.
static const uint32_t kBootloaderVersionOffset = 0x0020;

//
// Коды возврата функций модуля
//
enum class rcode_t
{
  kRcOk       = 0,          // успешное завершение
  kRcBusy,                  // устройство занято
  kRcHwError,               // аппаратная ошибка
  kRcCrcError,              // ошибка контроля CRC
  kRcInvalidData            // некорректные входные данные
};

};

#endif

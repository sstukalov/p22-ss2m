// image_info.h

#ifndef IMAGE_INFO_H
#define IMAGE_INFO_H

#include <stdint.h>
#include "boot_common.h"

namespace boot
{

// TODO устанавливать статус image:
// - новая прошивка         - требуется запись в FLASH МК
// - прошивка записана в FLASH МК
// - checked (опционально)  - Application запущено, выполнена проверка CRC прошивки 

// Информация об образе прошивки
using ImageInfo_t = struct image_info_t
{
  // Дополнение sizeof() до 64-х байт
  static const uint32_t kResSize = 9;

  uint32_t  signature,              // используется для определения версии и формата структуры
            version,                // версия прошивки
            size,                   // размер image, байт
            sourceAddress,          // адрес image в носителе
            destAddress,            // адрес для записи в FLASH МК
            imageCrc,               // CRC прошивки
            reserved[kResSize],     //
            crc;                    // CRC по всем полям структуры

  image_info_t(void)
  {
    for(int i=0; i<kResSize; i++)
      reserved[i] = 0xFFFFFFFF;
  }
};


// ImageInfo + дополнение до полной страницы при записи в FLASH МК
using ImageInfoWrapper_t = struct image_info_wrapper_t
{
  // Дополнение размера структуры до 256 байт
  static const uint32_t kResSize = (kSourcePageSize-sizeof(ImageInfo_t))/sizeof(uint32_t);

  ImageInfo_t   ii;                 // subj

  uint32_t  reserved[kResSize];     // дополнение до размера страницы

  image_info_wrapper_t(void)
  {
    for(int i=0; i<kResSize; i++)
      reserved[i] = 0xFFFFFFFF;
  }
};

};

#endif

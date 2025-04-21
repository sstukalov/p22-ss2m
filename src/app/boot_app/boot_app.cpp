// boot_app.cpp
//
// Выполнение действий при записи прошивки.


#include <string.h>     

#include <crc_calc.h>   

#include "boot_app.h"
#include "boot_config.h"

#include <putx.h> 
//#include "../hal.h"

namespace boot_app
{

// Чтение ImageInfo в ii
//
// retval   true    Ok
//          false   ошибка контроля crc
bool BootApp::loadImageInfo(boot::ImageInfo_t *ii)
{
  if(imageRead.readData(boot::config.imageInfoAddress, sizeof(boot::ImageInfo_t), reinterpret_cast<uint8_t*>(ii)) != boot::rcode_t::kRcOk)
    return false;

  CrcCalc_Crc32_IEEE_802_3 cc;

  if(cc.getCrc(cc.kInitCrc, reinterpret_cast<uint8_t*>(ii), sizeof(boot::ImageInfo_t)-sizeof(uint32_t)) == ii->crc)
    return true;
  else
    return false;
}


// Получение структуры DeviceInfo
bool BootApp::getDeviceInfo(DeviceInfo_t* di)
{
  di->mcuId                  = boot::config.MCU_ID;
  di->imageAddress           = boot::config.imageAddress;
  di->imageInfoStartAddress  = boot::config.imageInfoAddress;
  di->ramBufferSize          = kRamBufferSize;
  di->bootloaderVersion      = getBootloaderVersion();
  return true;
}


// Стирание секторов
bool BootApp::erase(uint32_t start, uint32_t end)
{
//  if(imageWrite.erase(start, end) == boot::rcode_t::kRcOk)
  if(imageWrite.eraseSectors(start, end) == boot::rcode_t::kRcOk)
    return true;
  else 
    return false; 
}


// Запись RAM буфер -> flash
bool BootApp::ramToFlash(uint32_t flashAddress, uint32_t size)
{
  if(imageWrite.write(flashAddress, size, ramBuffer) == boot::rcode_t::kRcOk)
    return true;
  else 
    return false; 
}


// Контроль CRC образа
//
// ВНИМАНИЕ: данная реализация расчитана на носитель с прямым доступом (FLASH МК)
//
// Расчитывает CRC образа и сравнивает с контрольным значением CRC. 
// Информация о размещении и размере образа считывается из ImageInfo.
// При ошибке чтения ImageInfo (ошибка контроля CRC структуры) возвращает false.
//
// method     способ контроля CRC прошивки: kCrcInImage, kCrcInImageInfo
//
// return     true    Ok
//            false   несоответствие CRC или ошибка контроля CRC для ImageInfo
bool BootApp::checkImageCrc(uint32_t method)
{
	using namespace boot;
	
  ImageInfo_t *ii = reinterpret_cast<ImageInfo_t*>(config.imageInfoAddress);

//  if(imageRead.getData(boot::config.imageInfoAddress, sizeof(ImageInfo_t), &ii) != rcode_t::kRcOk)
//    return false;

  CrcCalc_Crc32_IEEE_802_3 cc;

  if(cc.getCrc(cc.kInitCrc, reinterpret_cast<uint8_t*>(ii), sizeof(ImageInfo_t) - sizeof(uint32_t)) != ii->crc)
    return false;

  uint8_t *image = reinterpret_cast<uint8_t*>(boot::config.imageAddress);

  uint32_t crc; 

  if(method == kCrcInImage)
  {
    uint32_t *p = reinterpret_cast<uint32_t*>(boot::config.imageAddress + ii->size - sizeof(uint32_t));
    crc = *p;
  }
  else
    crc = ii->imageCrc;

  if(cc.getCrc(cc.kInitCrc, image, ii->size - sizeof(uint32_t)) == crc)
    return true;
  else
    return false;
}


// Запись данных в RAM буфер
//
// ramOffset        смещение в RAM буфере
// data             данные для записи
// size             размер данных
bool BootApp::writeToRam(uint16_t ramOffset, uint8_t* data, uint16_t size)
{
  if(ramOffset + size <= kRamBufferSize)
  {
    memcpy(ramBuffer + ramOffset, data, size);
    return true;
  }
  else 
    return false;
}


//
void BootApp::runBootloader(void)
{
  uint32_t* p = reinterpret_cast<uint32_t*>(boot::config.bootStateAddress);
  *p = boot::kBootStateWriteImage;

  core.runApp(boot::config.bootloaderAddress);
}


// Возвращает номер версии загрузчика
uint32_t BootApp::getBootloaderVersion(void)
{
  uint32_t* p = reinterpret_cast<uint32_t*>(boot::config.bootloaderAddress + boot::kBootloaderVersionOffset);
  return *p;
}

};    // namespace

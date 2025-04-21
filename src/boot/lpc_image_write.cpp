// lpc_image_write.cpp
//
// Запись в FLASH МК LPCxxxx


#include <port.h>
#include <iap.h>
#include "lpc_image_write.h"

#include <putx.h>


namespace boot
{
//-----------------------------------------------------------------------------
//                                 Private
//-----------------------------------------------------------------------------

// Возвращает true, если address является началом сектора.
bool LpcImageWrite::isSectorStart(uint32_t address)
{
  for(uint32_t i=0; i<sectorsMap->getSize(); i++)
    if(address == sectorsMap->startAddress[i])
      return true;

  return false;
}

// Возвращает номер сектора FLASH для address.
// Если address не соответствует адресу в FLASH, возвращает 0xFFFFFFFF.
uint32_t LpcImageWrite::addressToSectorNum(uint32_t address)
{
  for(uint32_t i=0; i<sectorsMap->getSize(); i++)
    if(address >= sectorsMap->startAddress[i]  &&
       address < sectorsMap->startAddress[i] + sectorsMap->size[i])
      return i;
  
  return 0xFFFFFFFF;
}

//-----------------------------------------------------------------------------
//                                 Public
//-----------------------------------------------------------------------------

rcode_t LpcImageWrite::init(void)
{
  return rcode_t::kRcOk;
}


// Стирание области памяти
rcode_t LpcImageWrite::erase(uint32_t start, uint32_t size)
{
  if(start & 0x000000FF)                // Для LPCxxxx выравнивание 256 байт
    return rcode_t::kRcInvalidData;

  uint32_t startSec = addressToSectorNum(start);
  uint32_t endSec   = addressToSectorNum(start + size);

  puts("\n erase startSec: "); putdw(startSec); puts(" endSect: "); putdw(endSec); putc('\n');

  disable();

  uint32_t rc = IAP_PrepareSec(startSec, endSec);

  if(rc == IAP_STA_CMD_SUCCESS)
    rc = IAP_EraseSec(startSec, endSec);

  enable(); 

  return rc == IAP_STA_CMD_SUCCESS ? rcode_t::kRcOk : rcode_t::kRcHwError;
}


// Стирание секторов с заданными номерами
rcode_t LpcImageWrite::eraseSectors(uint32_t startSec, uint32_t endSec)
{
  puts("\n eraseSectors startSec: "); putdw(startSec); puts(" endSec: "); putdw(endSec); putc('\n');

  disable();

  uint32_t rc = IAP_PrepareSec(startSec, endSec);

  if(rc == IAP_STA_CMD_SUCCESS)
    rc = IAP_EraseSec(startSec, endSec);

  enable(); 

  return rc == IAP_STA_CMD_SUCCESS ? rcode_t::kRcOk : rcode_t::kRcHwError;
}


// Запись данных из ОЗУ на носитель.
//
// start    начальный адрес в носителе
// size     размер блока, байт -- 256 | 512 | 1024 | 4096
// data     блок данных в ОЗУ  -- should be a word boundary
//
// return   kRcOk
//          kRcBusy       
//          kRcHwError    
//          kRcInvalidData
rcode_t LpcImageWrite::write(uint32_t start, uint32_t size, uint8_t* data)
{
  if(start & 0x000000FF)                // Для LPCxxxx выравнивание 256 байт
    return rcode_t::kRcInvalidData;

  uint32_t startSec = addressToSectorNum(start);
  uint32_t endSec   = addressToSectorNum(start + size);

  disable();

  uint32_t rc = IAP_PrepareSec(startSec, endSec);

  if(rc == IAP_STA_CMD_SUCCESS)
    rc = IAP_CopyRAMToFlash(start, reinterpret_cast<uint32_t>(data), size);

  enable(); 

  return rc == IAP_STA_CMD_SUCCESS ? rcode_t::kRcOk : rcode_t::kRcHwError; 
}

};    // namespace

// p_msgapp_boot_handler.cpp
//
// Обработка сообщения MsgAppType - подтипы BootService, BootRamData.

#include <string.h>

#include <dataio_app_types.h>
#include "protocol.h"
#include "p_msgapp_boot_handler.h"
#include "boot_app/boot_app.h"
#include "hal.h"
#include "debug.h"

//-----------------------------------------------------------------------------
// Адаптация модуля к реализации протокола в проекте p-ss2m

#define DataIO		dataio
#define Protocol	protocol
//-----------------------------------------------------------------------------


// Отправляет сообщение MsgApp_BootAck с двумя параметрами - код команды и резуьтат операции.
void MsgAppBootHandler::sendMsgBootAck(uint8_t cmdCode, uint8_t ackCode)
{
  DataIO::TMsgAppTypeHeader m;
  m.id							= DataIO::MsgAppType;
  m.sequenceNumber	= sequenceNumber;
  m.type					  = DataIO::MsgApp_BootAck;
  m.dataSize			  = 2;                // размер блока данных

  uint8_t data[2] = {cmdCode, ackCode};
  
  Protocol::addMessage((uint8_t*)&m, data);
  Protocol::sendPacket(srcAddress);
}


// Обработка сообщений MsgApp_BootService MsgApp_BootRamData
void MsgAppBootHandler::handleMsgApp_Boot(DataIO::TMsgAppTypeHeader* msg, uint16_t adestAddress, uint16_t asrcAddress)
{
  destAddress = adestAddress;
  srcAddress  = asrcAddress;
  dataSize    = msg->dataSize;
  sequenceNumber = msg->sequenceNumber;

  // Указатель на блок данных сообщения
  uint8_t* p = reinterpret_cast<uint8_t*>(msg) + sizeof(DataIO::TMsgAppTypeHeader);

  switch(msg->type)
  {
    default: break;

    case DataIO::MsgApp_BootService:
      handle_BootService(reinterpret_cast<uint32_t*>(p), msg->dataSize/sizeof(uint32_t));
      break;

    case DataIO::MsgApp_BootRamData:
      handle_BootRamData(p, msg->dataSize);
      break;
  }
}

// Обработка сообщения BootService.
//
// data     блок данных сообщения в виде массива uint32_t[]
//          data[0] содержит код команды
// size     кол-во элементов в data[] (слов u32)
void MsgAppBootHandler::handle_BootService(uint32_t* data, uint16_t size)
{
	using namespace boot_app;
	
  bool rc;
  switch(data[0])
  {
    default: break;
    
    case kCmdBootService_GetDeviceInfo:   // Запрос DeviceInfo
      {
        DeviceInfo_t di;

#ifdef DEBUG_MSG_APP_BOOT      
        putdw(now); puts(" getDeviceInfo\n");
#endif
        if(bootApp->getDeviceInfo(&di))
        {
          // Формирование сообщения MsgApp с блоком данных.
          // В data помещаются параметры сообщения MsgApp_BootAck + DeviceInfo
          uint8_t data[2 + sizeof(di)];

          data[0] = kBootAck_DeviceInfoExt;
          data[1] = kAckCodeOk;
          memcpy(data+2, &di, sizeof(di));

          DataIO::TMsgAppTypeHeader m;
          m.id							= DataIO::MsgAppType;
          m.sequenceNumber	= sequenceNumber;
          m.type					  = DataIO::MsgApp_BootAck;
          m.dataSize			  = sizeof(data);
          
          Protocol::addMessage((uint8_t*)&m, data);
          Protocol::sendPacket(srcAddress);
        }
        else
          sendMsgBootAck(kBootAck_DeviceInfo, kAckCodeError);
      }
      break;

    case kCmdBootService_Erase:           // Стирание секторов
#ifdef DEBUG_MSG_APP_BOOT      
      putdw(now); puts(" erase "); putdw(data[1]); putc(' '); putdw(data[2]); putc('\n');
#endif
      rc = bootApp->erase(data[1], data[2]);
      sendMsgBootAck(kBootAck_Erase, rc ? kAckCodeOk : kAckCodeError);
      break;
      
    case kCmdBootService_WriteRamToFlash: // Запись RAM -> FLASH
#ifdef DEBUG_MSG_APP_BOOT      
      putdw(now); puts(" ramToFlash 0x"); putdwx_zs(data[1]); putc(' '); putdw(data[2]); putc('\n');
#endif      
      rc = bootApp->ramToFlash(data[1], data[2]);
      sendMsgBootAck(kBootAck_WriteRamToFlash, rc ? kAckCodeOk : kAckCodeError);
      break;
      
    case kCmdBootService_CheckCrc:        // Контроль CRC образа
#ifdef DEBUG_MSG_APP_BOOT      
      putdw(now); puts(" CheckCrc..  ");
#endif      
      // Необходимость задержек перед и после checkImageCrc() обнаружена эмпирическим путем.
      // При отсутствии задержек не выполняется передача ответного сообщения - ???
      // Работает при задержках > 1 мс.
      // TODO разобраться с механизмом аномалии при передаче пдтверждения
      HAL::delay2(5);
      rc = bootApp->checkImageCrc(BootApp::kCrcInImageInfo);
      HAL::delay2(5);                    
      sendMsgBootAck(kBootAck_CheckCrc, rc ? kAckCodeOk : kAckCodeError);
#ifdef DEBUG_MSG_APP_BOOT      
      putdw(now); puts(rc ? " Ok\n" : " error\n");
#endif      
      break;

    case kCmdBootService_RunBootloader:   // Запуск загрузчика - обновление прошивки и запуск программы
#ifdef DEBUG_MSG_APP_BOOT      
      putdw(now); puts(" ******** Run Bootloader..\n\n");
#else		
      puts("\n******** Run Bootloader..\n\n");
#endif		
      // TODO проверка наличия и версии загрузчика
      sendMsgBootAck(kBootAck_RunBootloader, kAckCodeOk);
      // При отработке задержки требуется также обработка передачи сформированного сообщения по каналу связи.
      HAL::delay2(20);                   // пауза на передачу сообщения
      bootApp->runBootloader();
      break;
  }
}


// Обработка сообщения BootRamData - запись данных в RAM buffer.
//
// data     блок данных сообщения
// size     кол-во байт в data[]
//
// Формат data[]:
// data[1]:data[0]    адрес в RAM buffer для записи
// data[3]:data[2]    номер пакета
//
// Количество байт данных для записи в RAM buffer вычисляется как (size - sizeof(U16)*2)
void MsgAppBootHandler::handle_BootRamData(uint8_t* data, uint16_t size)
{
  using RamDataHdr_t = struct tagRamDataHdr
  {
    uint16_t ramOffset, packetNumber;
  };
  RamDataHdr_t *hdr = reinterpret_cast<RamDataHdr_t*>(data);

  uint16_t dataSize = size - sizeof(RamDataHdr_t);
  uint8_t* dataPtr = data + sizeof(RamDataHdr_t);

#ifdef DEBUG_MSG_APP_BOOT      
  putdw(now); puts(" writeToRam "); putw(hdr->ramOffset); putc(' '); putw(size); putc(' '); putw(hdr->packetNumber); putc('\n');
#endif  

  bool rc = bootApp->writeToRam(hdr->ramOffset, dataPtr, dataSize);
  
  // Формирование сообщения MsgApp с блоком данных.
  // В data помещаются параметры сообщения MsgApp_BootAck + PacketNumber
  uint8_t d[2 + sizeof(RamDataHdr_t::packetNumber)];

  d[0] = boot_app::kBootAck_RamData;
  d[1] = rc ? boot_app::kAckCodeOk : boot_app::kAckCodeError;
  d[2] = hdr->packetNumber & 0xFF;
  d[3] = (hdr->packetNumber >> 8) & 0xFF;

  DataIO::TMsgAppTypeHeader m;
  m.id							= DataIO::MsgAppType;
  m.sequenceNumber	= sequenceNumber;
  m.type					  = DataIO::MsgApp_BootAck;
  m.dataSize			  = sizeof(d);
  
  Protocol::addMessage((uint8_t*)&m, d);
  Protocol::sendPacket(srcAddress);
}

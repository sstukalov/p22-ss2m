// p_msgapp_boot_handler.h
//
// Обработка сообщения MsgAppType - подтипы BootService, BootRamData.

#include <dataio_types.h>
#include "boot_app/boot_app.h"


class MsgAppBootHandler
{
private:
	boot_app::BootApp   *bootApp;

  // Параметры из входящего сообщения
  uint16_t destAddress, srcAddress, dataSize;
  uint8_t  sequenceNumber;

  // Отправляет сообщение MsgApp_BootAck с двумя параметрами - код команды и результат операции.
  void sendMsgBootAck(uint8_t cmdCode, uint8_t ackCode);

  // Отправляет сообщение MsgApp_BootAck с двумя параметрами (код команды и резуьтат операции)
  // + блок данных.
  void sendMsgBootAck(uint8_t cmdCode, uint8_t ackCode, uint8_t* data, uint16_t dataSize);
  
  // Обработка сообщения BootService.
  //
  // data     блок данных сообщения в виде массива uint32_t[]
  //          data[0] содержит код команды
  // size     кол-во элементов в data[] (слов u32)
  void handle_BootService(uint32_t* data, uint16_t size);
  
  //
  void handle_BootRamData(uint8_t* data, uint16_t size);
  
public:
  MsgAppBootHandler(boot_app::BootApp* abootApp)
  {
    bootApp = abootApp;
  }

  //
  void handleMsgApp_Boot(dataio::TMsgAppTypeHeader* msg, uint16_t adestAddress, uint16_t asrcAddress);
};

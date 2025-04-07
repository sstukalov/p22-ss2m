// boot_app_types.h
//
// Типы и константы, используемые при передаче прошивки в устройство

/*-----------------------------------------------------------------------------
  Формат сообщений MsgApp_BootService MsgApp_BootRamData MsgApp_BootAck
-------------------------------------------------------------------------------

MsgApp_BootService

Контейнер для передачи различных команд, содержащих небольшой объем данных.
Блок данных MsgAppType.data[] представляется как массив uint32_t_t[] msgData.
Код команды передается в msgData[0].

Команды в сообщении MsgApp_BootService:
  
  kCmdBootService_GetDeviceInfo       Запрос DeviceInfo

  kCmdBootService_Erase               Стирание секторов
                                      msgData[1]   - start sector
                                      msgData[2]   - end sector

  kCmdBootService_WriteRamToFlash     Запись RAM -> FLASH
                                      msgData[1]   - FLASH address
                                      msgData[2]   - data size, bytes

  kCmdBootService_RunBootloader       Запуск загрузчика - обновление прошивки и запуск программы

-------------------------------------------------------------------------------
MsgApp_BootRamData

Передача данных в RAM буфер.
Формат блока данных:
--------------------------------------------
Тип    Размер    Описание
U16      2       Смещение в RAM буфере
U16      2       PacketNumber
U8       n       Данные для записи в буфер
--------------------------------------------
Размер данных определяется из поля MsgApp.dataSize.

-------------------------------------------------------------------------------
MsgApp_BootAck

Посылается устройством в ответ на сообщения MsgApp_BootService и kMsgApp_BootRamData.

Формат блока данных сообщения:
  data[0]     - код операции, на которую отправлено подтверждение
  data[1]     - результат: kAckCodeOk, kAckCodeError

Для kCmdBootAck_DeviceInfo начиная с data[2] размещается структура DeviceInfo.

Для kCmdBootAck_RamData в data[3]:data[2] передается packetNumber, для
которого сформировано сообщение - берется из входящего пакета.

Коды операции:
  kCmdBootAck_DeviceInfo
  kCmdBootAck_Erase
  kCmdBootAck_RamData
  kCmdBootAck_WriteRamToFlash
  kCmdBootAck_RunBootloader

-----------------------------------------------------------------------------*/

namespace boot_app
{
// Команды, передаваемые в сообщении MsgApp_BootService
static const uint32_t
  kCmdBootService_GetDeviceInfo   = 1,    // Запрос DeviceInfo
  kCmdBootService_Erase           = 2,    // Стирание секторов
  kCmdBootService_Res0            = 3,    // резерв
  kCmdBootService_WriteRamToFlash = 4,    // Запись RAM -> FLASH
  kCmdBootService_RunBootloader   = 5,    // Запуск загрузчика - обновление прошивки и запуск программы
  kCmdBootService_CheckCrc        = 6;    // Контроль CRC образа


// Коды операций для сообщения MsgApp_BootAck
static const uint8_t
  kBootAck_DeviceInfo      = 1,     // первоначальный вариант DeviceInfo - без ноемров версий
  kBootAck_DeviceInfoExt   = 11,    // актуальный DeviceInfo
  kBootAck_Erase           = 2,
  kBootAck_RamData         = 3,
  kBootAck_WriteRamToFlash = 4,
  kBootAck_RunBootloader   = 5,
  kBootAck_CheckCrc        = 6;

// Коды результата выполнения операции сообщения MsgApp_BootAck - передается в data[1]
static const uint8_t
  kAckCodeOk      = 1,
  kAckCodeError   = 0;

// Версия DeviceInfo_t
static const uint32_t kDeviceInfoVersion = 0x00000001;

using DeviceInfo_t = struct device_info_t
{
  uint32_t  
    mcuId,                      // ID МК
    imageAddress,               // адрес записи образа прошивки
    imageInfoStartAddress,      // адрес записи ImageInfo
    ramBufferSize,              // размер буфера RAM 
    bootloaderVersion,          // версия загрузчика
    deviceInfoVersion,          // версия DeviceInfo
    reserved[6];

	device_info_t(void)
	{
		deviceInfoVersion = kDeviceInfoVersion;
		bootloaderVersion = 0;
		for(auto &x : reserved) x = 0;
	}
};

};    // namespace
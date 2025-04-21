// boot_loader.cpp

/*-----------------------------------------------------------------------------
             Организация работы загрузчика в данной реализации.

1) Прикладная программа (Application) размещается по default адресу, на
   который передается управление после выполнения первичного ISP кода.

2) Загрузчик размещается по фиксированному смещению в старших адресах FLASH.

3) Порядок работы:
   - Application принимает прошивку по рабочему интерфейсу связи.
   - записывает прошивку в устройство хранения - FLASH МК или внешняя.
   - устанавливает в ОЗУ переменную bootState <- kStWriteImage.
   - передает управление загрузчику.
   - загрузчик переписывает прошивку в FLASH МК.
   - загрузчик устанавливает bootState <- kStRunNewApp.
   - загрузчик выполняет reset - Application запускается штатным образом.

4) Технические моменты:
   a) Инициализация HAL выполняется в Application. Следствия:
      - в отладочном режиме Application должно выполнять инициализацию UART
        с согласованными параметрами.
      - в загрузчике функции HAL не используются, инициализация HAL не 
        выполняется.
      - настройки тактирования?
   b) Порядок вызова загрузчика из Application: App вызывает bootApp::runApp().

5) Запись и зранение ImageInfo.
   Адрес II на носителе задается в конфигурации программы.
   При использовании внешней памяти размещение II значения не имеет.
   При хранении image в FLASH МК использование отдельного сектора для II 
   слишком накладно.
   -> II размещается с начала стартового сектора, используемого для хранения
   прошивки. Запись II выполняется _после_ записи всей прошивки, что гарантирует
   актуальность инфомации в II.

6) Иницализация HAL
   - При вызове из Application с состоянием WriteImage 
     <выполняется иницализаця HAL: SPI для доступа к внешнему носителю, UART
     для отладки, PLL.>
     Однако, HAL уже инициализирован приложением. 
     При вызове загрузчика через McuCore::runApp() выполняется запрет прерываний
     и Systick, остальные настройки HAL не меняются. Т.о., при необходимости 
     использования UART, необходимо только настроить прерывания UART.
   - После записи устанавливается состояние RunApp или RunNewApp и выполняется
     сброс.
   - При размещении загрузчика как вторичного приложения, запуск загрузчика
     может быть выполнен только в состояние WriteImage.
   
-----------------------------------------------------------------------------*/

#include "boot_loader.h"

namespace boot
{

// Чтение в imageInfo
rcode_t BootLoader::loadImageInfo(void)
{
  if(imageInfoAddress == 0)
    return rcode_t::kRcInvalidData;

  rcode_t rc = srcRead->readData(imageInfoAddress, sizeof(ImageInfo_t),
		reinterpret_cast<uint8_t*>(&imageInfo));

  if(rc != rcode_t::kRcOk)
    return rc;

  // CRC по структуре минус поле crc
  uint32_t crc = crcCalc->getCrc(reinterpret_cast<uint8_t*>(&imageInfo), 
    sizeof(ImageInfo_t)-sizeof(imageInfo.crc));

  if(crc == imageInfo.crc)
    return rcode_t::kRcOk;
  else
    return rcode_t::kRcCrcError;
}


// Запись прошивки в FLASH МК
rcode_t BootLoader::writeImage(void)
{
  return rcode_t::kRcOk;
}


// Проверка наличия и корректности прошивки в FLASH МК
rcode_t BootLoader::checkApp(void)
{
  if(core->checkVectorsCs(appAddress))
    return rcode_t::kRcOk;
  else
    return rcode_t::kRcCrcError;
}


// Отработка полного цикла бутлоадера.
// Проверяет состояние_процесса_запуска и отрабатывает варианты:
// a) запуск имеющейся прошивки
// b) запись новой прошивки с носителя в FLASH
// c) при отсутствии валидной прошивки - глухой цикл
void BootLoader::run(void)
{
/*
  switch(getBootState())
  {
    default:
    case kStRunApp:
      if(checkApp() == rcode_t::kRcOk)
        core->runApp(appAddress);
      idle();
      break;
    
    case kStWriteImage:
      if(loadImageInfo() == false)
        idle();

      if(writeImage() == rcode_t::kRcOk)
      {
        setBootState(kStRunNewApp);
//        core->runApp();
        core->reset();
      }
      else
        idle();
      break;
  }
*/
  while(1)
  {
    switch(getBootState())
    {
      // В текущей концепции использования загрузчика в остальных состояниях
      // кроме kStWriteImage выполняется reset, который приводит к старту
      // прикладной программы по default адресу.
      default:
      case kBootStateRunApp:
      case kBootStateRunNewApp:
        core->reset();
        idle();
        break;
      
      case kBootStateWriteImage:
        if(loadImageInfo() != rcode_t::kRcOk)
          idle();

        if(writeImage() == rcode_t::kRcOk)
        {
          setBootState(kBootStateRunNewApp);
          core->reset();
        }
        idle();
        break;
    }
  }
}


// 
void BootLoader::idle(void)
{
  while(1)
  {
  }
}

};

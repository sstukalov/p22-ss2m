// data_buffers_io.h

#include <dataio_app_types.h>

namespace data_buffers_io
{    
enum rc_t
{
  rcOk = 0,
  rcError,
  rcNoData,                   // нет данных для передачи
  rcIsFullBuffer,             // есть заполненный буффер с данными
  rcIsPartiallyBuffer         // есть неполный буффер с данными
};

// Обработка запроса на передачу блока данных.
// При наличии заполненного блока посылается очередной заполненный блок.
// При отсутствии данных сообщение DataAbsence посылается вышележащим уровнем.
//
// return		rcOk				выполнена передача блока данных
//					rcNoData		нет данных для передачи
rc_t handleMsgRequestData(dataio::TMsgAppTypeHeader* msg);

// Обработка сообщения TMsgDataAcknowledge - подтверждение получения данных
void handleMsgDataAcknowledge(dataio::TMsgAppDataAcknowledge* msg);

// Возвращает информацию о количестве данных для передачи.
// return		  rcNoData, rcIsFullBuffer
rc_t getDataReadyInfo(void);

// Обработка данных АЦП:
//   - получение данных от АЦП при готовности данных
//   - запись данных в буфер
//   - направление данных в модуль вывода
void processData(void);       

// Инициализация модуля буферизации данных
// - сброс буферов
// - сброс счетчиков R31..R34
void reset(void);
};

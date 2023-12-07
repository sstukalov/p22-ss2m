// data_buffers.cpp

#include "types.h"
#include "data_buffers.h"

namespace data_buffers
{    
// Обработка запроса на посылку блока данных.
// При наличии заполненного блока посылается очередной заполненный блок,
// если заполненных буферов нет, берется текущий используемый буфер при
// наличии в нем данных, иначе посылается сообщение об отсутствии данных.
//
// srcAddress   сетевой адрес источника запроса
void handleMsgRequestData(uint16_t srcAddress, dataio::TMsgAppTypeHeader* msg)
{

}


// Обработка сообщения TMsgDataAcknowledge - подтверждение получения данных
void handleMsgDataAcknowledge(uint16_t srcAddress, dataio::TMsgAppDataAcknowledge* msg)
{
  
}


// Возвращает информацию о количестве данных для передачи.
// return		  0 - нет данных
//            1 - менее одного полного буфера
//            2 - один или более заполненных буферов
int16_t getDataReadyInfo(void)
{
		return 0;
}


// Обработка данных АЦП:
//   - получение данных от АЦП при готовности данных
//   - запись данных в буфер
//   - направление данных в модуль вывода
void processData(void)
{
  
}


// Инициализация модуля буферизации данных
// - сброс буферов
// - сброс счетчиков R31..R34
void reset(void)
{
  
}


// Уведомление о начале использования буфера с индексом index.
void handleBufferLock(uint16_t index)
{
  
}


// Уведомление об освобождении буфера с индексом index.
void handleBufferUnlock(uint16_t index)
{
  
}

};

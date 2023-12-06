// dataio_app_types.h
//
// Прикладные типы данных протокола dataio     
//
// Прикладные сообщения, не имеющие данных, передаются в виде типа TMsgAppTypeHeader
// и идентифицируются значением поля type.
// Для сообщений, имеющих данные, определяются отдельные типы сообщений, содержащие
// поле header типа TMsgAppTypeHeader, и далее набор данных.
//
// MsgApp_RequestData  (данных не содержит)
//		Запрос от мастера на получение очередного блока данных.
//		В ответном сообщении используется sequenceNumber из исходящего сообщения.
//		При отсутствии заполненных буферов посылает сообщение MsgApp_DataAbsence.
//		При наличии заполненных буферов посылает сообщение MsgApp_Data<type T>.
//
// MsgApp_DataAcknowledge 
//		Команда от мастера на удаление блока (подтверждение получения данных).
//		Данные: packetNumber - номер пакета для удаления - берется из поля
//		packetNumber полученного мастером блока данных
//    При нормальном выполнении команды и sequenceNumber входящего запроса равном 0xff
//		ответ не посылатся.
//    При нормальном выполнении команды и sequenceNumber входящего запроса не равном 0xff
//		посылатся ответное сообщение MsgApp_DataAcknowledgeOk.
//    При ошибке выполнения команды (некорректный номер пакета) всегда посылается 
//		ответное сообщение MsgApp_DataAcknowledgeError.
//		В ответном сообщении используется sequenceNumber из исходящего сообщения.
//
// MsgApp_DataAbsence  (данных не содержит)
//		Сообщение мастеру об отсутствии данных.
//		sequenceNumber соответствует значению из входящего запроса
//                                                                       
// MsgApp_Data<type Т>
//		В поле данных сообщения передается блок данных типа TDataBuffer (см. tdatabuffer.h)
//		sequenceNumber берется из входящего запроса, либо равно 0xfe при
//		автоматической передаче.
//		TMsgData.dataSize = размер служебных полей из TDataBuffer + число байт,
//		содержащихся в TDataBuffer.data. TDataBuffer.dataSize = число ОТСЧЕТОВ данных
//		типа T в TDataBuffer.data. В настоящее время для хранения данных АЦП1 (отсчетов)
//		используем тип int32_t, т.о. устройство передает данные в сообщениях TMsgDataint32_t.
//		Отдельный тип структуры для сообщения не описан, использовать как
//		TMsgAppTypeHeader + блок данных типа TDataBuffer
//		                                                
// MsgApp_StateInfo
//		Передается информация о текущем состоянии устройства:
//			- напряжение аккумулятора
//			- состояние системы питания
//			- состояние модуля буферизации данных
//		Передается либо по запросу MsgApp_RequestStateInfo (sequenceNumber берется
//		из входящего запроса), либо посылается устройством в одном пакете с данными,
//		при этом sequenceNumber=0xfe                      
//
// MsgApp_RequestStateInfo
//	Запрос на передачу MsgApp_StateInfo
//
//*****************************************************************************
//
// MsgApp_RequestDateTime
//	Запрос на передачу MsgApp_DateTime
//
// MsgApp_DateTime 
//	В поле данных содержится дата и время.
//	При передаче от мастера в прибор выполняется установка RTC прибора по содержащимся данным.
//	При передаче от прибора мастеру по запросу содержит текущие значения RTC прибора.
//  
//*****************************************************************************
//
// MsgApp_RequestSvData  (данных не содержит)
//		Запрос от мастера на получение сохраненного блока данных из УХД.
//		В ответном сообщении используется sequenceNumber из исходящего сообщения.
//		При отсутствии несчитанных данных в УХД посылает сообщение MsgApp_SvDataAbsence.
//		При наличии данных посылает сообщение MsgApp_SvData, в поле page которого 
//    передается номер страницы УХД, из которой был считан блок. Page используется 
//    в сообщении от мастера, подтверждающем прием данных.
//    При наличии информации о дате/времени записи страницы, в пакете также 
//    передается сообщение MsgApp_SvDateTime, содержащее также номер страницы.
//
// MsgApp_SvData
//		Содержит номер страницы УХД и блок данных типа TDataBuffer.
//		sequenceNumber соответствует значению из входящего запроса.
//
// MsgApp_SvDateTime 
//	  Содержит номер страницы УХД и структуру TDateTime.
//		sequenceNumber соответствует значению из входящего запроса.
//    ВНИМАНИЕ: в текущей версии ПО датчиков ДСА сообщение содержит календарное
//    время выполнения синхронизации (считанное по RTC устройства).
//
// MsgApp_SvDataAbsence  (данных не содержит)
//		Сообщение мастеру об отсутствии данных в УХД для чтения.
//		sequenceNumber соответствует значению из входящего запроса.
//
// MsgApp_SvDataReadError
//		Сообщение мастеру об ошибке чтения из УХД.
//    Содержит номер страницы, из которой производилось чтение и код ошибки.
//		sequenceNumber соответствует значению из входящего запроса.
//    Значения кода ошибки:
//      -1 - УХД не готово к выполнению операции
//      -2 - страница не содержит данных (ошибка CRC заголовка страницы)
//      -3 - нет данных для чтения
//      -4 - ошибка CRC блока данных
//      -5 - неизвестный тип блока данных
//
// MsgApp_SvDataAcknowledge 
//		Команда от мастера на очистку страницы УХД.
//    Может посылаться в ответ на сообщения MsgApp_SvData или MsgApp_SvDataReadError.
//		Содержит номер страницы УХД, который берется из сообщения MsgApp_SvData.
//    При нормальном выполнении команды и sequenceNumber входящего запроса равном 0xff
//		ответ не посылатся.
//    При нормальном выполнении команды и sequenceNumber входящего запроса не равном 0xff
//		посылатся ответное сообщение MsgApp_SvDataAcknowledgeOk.
//    При ошибке выполнения команды всегда посылается ответное сообщение
//    MsgApp_SvDataAcknowledgeError. Возможные причины ошибки:
//      - УХД не готово - либо при аппаратной неисправности либо при выполнении операции
//        параллельно с вводом данных от АЦП и сохранением в УХД;
//      - УХД не содержит данных;
//      - текущий номер страницы для чтения не соответствует номеру страницы во
//        входящем запросе.
//    В двух последних случаях необходимо повторить запрос на получение данных из УХД.
//		В ответном сообщении используется sequenceNumber из исходящего сообщения.
//
// MsgApp_FlashGoBusy
//    Посылается в ответ на MsgApp_SvDataAcknowledge, если было запущено стирание сектора,
//    которое может выполняться до нескольких секунд.
//
//*****************************************************************************

#ifndef DATAIO_APP_TYPES_H
#define DATAIO_APP_TYPES_H

#include <dataio_types.h>
#include <dataio_app_const.h>
#include "tdatabuffer.h"


namespace dataio
{
// Подтверждение приеа блока данных
typedef struct tagMsgAppDataAcknowledge
{
	dataio::TMsgAppTypeHeader	header;			// dataSize = sizeof(uint16_t)
	uint16_t	packetNumber;
}TMsgAppDataAcknowledge;


// дата/время
typedef struct tagMsgAppDateTime
{
	dataio::TMsgAppTypeHeader	header;			// dataSize = sizeof(uint8_t)*2 + sizeof(uint16_t)
	uint16_t	year;
	uint8_t		month, 
					dayOfMonth,
					hours,
					minutes,
					seconds,
					reserved;

	tagMsgAppDateTime(void)
	{
		header.id 			= dataio::MsgAppType;
		header.type			= MsgApp_DateTime;
		header.dataSize = sizeof(struct tagMsgAppDateTime) - sizeof(dataio::TMsgAppTypeHeader);
	}                         
}TMsgAppDateTime;


// Блок параметров - ответ на MsgReadBlock
// Здесь определение заголовка блока данных прикладного сообщения, 
// после него должен размещаться массив значений параметров
typedef struct tagMsgParameterBlockHeader
{
	dataio::TMsgAppTypeHeader	header;			// sizeof(header) = 6
															//															#байта с 1	
	uint16_t		base;							// номер начального регистра		7 8
	uint8_t			size;							// число параметров							9
	uint8_t			errCount;					// счетчик ошибок								10
	uint16_t		reserved;					//															11 12

	tagMsgParameterBlockHeader(void)
	{
		header.id 			= dataio::MsgAppType;
		header.type			= MsgApp_RegBlock;
		errCount				= 0;
	}
	
	// b  - номер начального регистра
	// sz - число параметров     
	// Также заполняет поле dataSize в заголовке 
	void setParameters(uint16_t b, uint16_t sz)
	{
		base = b;
		size = sz;
		header.dataSize = size*sizeof(uint32_t) + sizeof(struct tagMsgParameterBlockHeader) - sizeof(dataio::TMsgAppTypeHeader);
	}      
	
	// возвращает указатель на блок данных прикладного сообщения для передачи в addMessage
	uint8_t* getAppDataPtr(void)
	{                                                                                     
		return (uint8_t*)&base;
	}                  

	// возвращает указатель на блок данных
	uint8_t* getDataPtr(void)
	{    
		return (uint8_t*)this + sizeof(struct tagMsgParameterBlockHeader);
	}
}TMsgParameterBlockHeader;     

};		// namespace

#endif

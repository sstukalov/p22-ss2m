// dataio_app_types.h
//
// Структуры данных для передачи в сообщениях прикладого типа

#ifndef DATAIO_APP_TYPES_H
#define DATAIO_APP_TYPES_H

#include <dataio_types.h>
#include <dataio_app_const.h>

namespace dataio
{
// Подтверждение приеа блока данных
typedef struct tagMsgAppDataAcknowledge
{
	TMsgAppTypeHeader	header;			// dataSize = sizeof(uint16_t)
	uint16_t	packetNumber;
}TMsgAppDataAcknowledge;


// дата/время
typedef struct tagMsgAppDateTime
{
	TMsgAppTypeHeader	header;			// dataSize = sizeof(uint8_t)*2 + sizeof(uint16_t)
	uint16_t	year;
	uint8_t		month, 
					dayOfMonth,
					hours,
					minutes,
					seconds,
					reserved;

	tagMsgAppDateTime(void)
	{
		header.id 			= MsgAppType;
		header.type			= MsgApp_DateTime;
		header.dataSize = sizeof(struct tagMsgAppDateTime) - sizeof(TMsgAppTypeHeader);
	}                         
}TMsgAppDateTime;


// Блок параметров - ответ на MsgReadBlock
// Здесь определение заголовка блока данных прикладного сообщения, 
// после него должен размещаться массив значений параметров
typedef struct tagMsgParameterBlockHeader
{
	TMsgAppTypeHeader	header;			// sizeof(header) = 6
																//															#байта с 1	
	uint16_t		base;							// номер начального регистра		7 8
	uint8_t			size;							// число параметров							9
	uint8_t			errCount;					// счетчик ошибок								10
	uint16_t		reserved;					//															11 12

	tagMsgParameterBlockHeader(void)
	{
		header.id 			= MsgAppType;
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
		header.dataSize = size*sizeof(uint32_t) + sizeof(struct tagMsgParameterBlockHeader) - sizeof(TMsgAppTypeHeader);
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

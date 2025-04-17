// types.h

#ifndef TYPES_H
#define TYPES_H

#include <port.h>
#include <dataio_app_const.h>
#include "config/defines.h"
#include "tdatabuffer.h"
#include "data_service.h"
#include "nv_setup.h"


typedef struct tagDeviceState
{
	unsigned	setupError		:1,
						reserved			:31;
	
}TDeviceState; 

extern TDeviceState deviceState;
extern NvSetup			setup;

//-----------------------------------------------------------------------------
extern uint32_t 
							R14,			// управление доступом к защищенным регистрам
							R19,			// управление отладочной информацией
							R20,
							R99;			// состояние операций с NV парамтерами

extern TDataBuffer* dataBuffers[DATA_BUFFERS_N];
extern DataService	dataService[ADC_N];

// Инициализация модуля буферизации данных
// Выполняет размещение буферов данных в общем массиве
extern void initData(void);


//-----------------------------------------------------------------------------
// Сервисные функции обработки состояния операций с NV параметрами
//-----------------------------------------------------------------------------

// Возвращает битовую маску в R99, соответствующую блоку с указанным id.
// Бит устанавливается в R99 при ошибке загрузки блока, сбрасывается при
// успешном выполнении операции.
constexpr uint32_t getBlockMaskRead(uint16_t id)
{
	return 1 << ((id - 1) * 2);
}

// Возвращает битовую маску в R99, соответствующую блоку с указанным id.
// Бит устанавливается в R99 при ошибке сохранения блока, сбрасывается при
// успешном выполнении операции.
constexpr uint32_t getBlockMaskWrite(uint16_t id)
{
	return 2 << ((id - 1) * 2);
}


#endif		// TYPES_H

// dataio_app_const.h
//
// Определение значений подтипов для сообщений MsgAppType

#ifndef DATAIO_APP_CONST_H
#define DATAIO_APP_CONST_H

namespace dataio
{
// значения поля type для сообщений прикладного типа
const uint8_t MsgApp_RegBlock							= 0x08;		// M >> S				блок регистров
const uint8_t MsgApp_RegBlock2						= 0x09;		// M >> S				блок регистров минимальный вариант

const uint8_t MsgApp_RequestData					= 0x10;		// M >> S
const uint8_t MsgApp_DataAcknowledge			= 0x11;		// M >> S
const uint8_t MsgApp_DataAbsence					= 0x12;		// M << S
const uint8_t MsgApp_DataAcknowledgeOk		= 0x13;		// M << S
const uint8_t MsgApp_DataAcknowledgeError	= 0x14;		// M << S
const uint8_t MsgApp_RequestStateInfo			= 0x15;		// M >> S
const uint8_t MsgApp_StateInfo						= 0x16;		// M << S
const uint8_t MsgApp_DataAbsence2					= 0x17;		// M << S
const uint8_t MsgApp_Dataint32						= 0x20;		// M << S
const uint8_t MsgApp_Dataint16						= 0x21;		// M << S
const uint8_t MsgApp_DataEx							  = 0x22;		// M << S
const uint8_t MsgApp_RequestDateTime			= 0x30;		// M >> S
const uint8_t MsgApp_DateTime							= 0x31;		// M << >> S
const uint8_t MsgApp_Wakeup								= 0x32;		// M >> S

const uint8_t MsgApp_RequestSvData					= 0x40;		// M >> S
const uint8_t MsgApp_SvDataAcknowledge			= 0x41;		// M >> S
const uint8_t MsgApp_SvDataAbsence					= 0x42;		// M << S
const uint8_t MsgApp_SvDataAcknowledgeOk		= 0x43;		// M << S
const uint8_t MsgApp_SvDataAcknowledgeError	= 0x44;		// M << S
const uint8_t MsgApp_SvDateTime							= 0x45;		// M << S
const uint8_t MsgApp_SvData32								= 0x46;		// M << S
const uint8_t MsgApp_SvDataReadError				= 0x47;		// M << S
const uint8_t MsgApp_FlashGoBusy						= 0x48;		// M << S
const uint8_t MsgApp_SvData16								= 0x49;		// M << S

// Состояние устройства
const uint8_t MsgApp_StateInfo_31						= 0x51;		// M << S
const uint8_t MsgApp_StateInfo_32						= 0x52;		// ДСА-М БИЦ-1 БИЦ-2
const uint8_t MsgApp_StateInfo_9221					= 0x53;		// БИТ-1 БРЭПП
const uint8_t MsgApp_StateInfo_5430					= 0x54;		// ПРД

// идентификаторы сообщений с данными измерения
const uint8_t MsgApp_Dataint16_tx2	= 0x62;	
const uint8_t MsgApp_Dataint16_tx3	= 0x63;	
const uint8_t MsgApp_Dataint16_tx4	= 0x64;	
const uint8_t MsgApp_Dataint16_tx6  = 0x66;
const uint8_t MsgApp_Dataint16_tx8	= 0x68;	
const uint8_t MsgApp_Dataint32_tx2	= 0x6a;	
const uint8_t MsgApp_Dataint32_tx3	= 0x6b;	
const uint8_t MsgApp_Dataint32_tx4	= 0x6c;	
const uint8_t MsgApp_Dataint32_tx8	= 0x6d;	

// идентификаторы сообщений с данными УХД
const uint8_t MsgApp_SvData16x2		= 0x72;	
const uint8_t MsgApp_SvData16x3		= 0x73;	
const uint8_t MsgApp_SvData16x4		= 0x74;	
const uint8_t MsgApp_SvData16x6   = 0x76;
const uint8_t MsgApp_SvData16x8		= 0x75;	
const uint8_t MsgApp_SvData32x2		= 0x7a;	
const uint8_t MsgApp_SvData32x3		= 0x7b;	
const uint8_t MsgApp_SvData32x4		= 0x7c;	
const uint8_t MsgApp_SvData32x8		= 0x7d;	

// Данные от ДСУx: Сила + угол1 + угол2  (int32_t + int16_t + int16_t)
const uint8_t MsgApp_DataDevice9400					= 0x81;		
const uint8_t MsgApp_SvData9400							= 0x82;

//
// Сообщения, используемые модулем BootSender.
// Подробности в проекте DataIOTool/BootSender.cs
//
// Контейнер для передачи различных команд, содержащих небольшой объем данных.
// Блок данных MsgAppType.data[] представляется как массив uint32_t[] msgData.
const uint16_t MsgApp_BootService  = 0x100;
// Данные для записи в буфер RAM
const uint16_t MsgApp_BootRamData  = 0x101;
	// Ответ от устройства на команду или блок данных
const uint16_t MsgApp_BootAck      = 0x102;

//
// Кодированые идентификаторы для многоканальных блоков данных
// MsgApp_Dataint16_txBase - базовое значение идентификатора
// 
// id = MsgApp_Dataint16_txBase + N  
//
// N - количество каналов
//
const uint16_t MsgApp_Dataint16_txBase	= 0x200;		// данные int16_t
const uint16_t MsgApp_Dataint32_txBase	= 0x300;		// данные int32_t
};	// namespace

#endif

// comm.h
//
// common use types id const

#ifndef COMM_H
#define COMM_H

// Выделенные значения для номеров пакетов для идентификации состояния буферов данных
const uint16_t kPnBufferFree			= 0;				// буфер свободен
const uint16_t kPnBufferActive		= 0xFFFF;		// выполняется ввод данных в буфер

// Команды управления измерением для записи в R23
const uint16_t kCmdMeasStart      = 1;        // пуск измерения
const uint16_t kCmdMeasStop       = 2;        // останов измерения

// ID типа данных для передачи в сообщении с блоком данных
//const uint16_t kDataMessageId = dataio::MsgApp_DataInt32xBase + 3;
const uint16_t kDataMessageId = dataio::MsgApp_DataInt32x3;

#endif


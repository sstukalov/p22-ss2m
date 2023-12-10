// comm.h
//
// common use types id const

#ifndef COMM_H
#define COMM_H


// Выделенные значения для номеров пакетов для идентификации состояния буферов данных
const uint16_t kPnBufferFree			= 0;				// буфер свободен
const uint16_t kPnBufferActive		= 0xFFFF;		// выполняется ввод данных в буфер

// ID типа данных для передачи в сообщении с блоком данных
const uint16_t kDataMessageId = dataio::MsgApp_DataInt32xBase + 3;
// Размер одного многоканального отсчета данных, байт
const uint16_t kDataSizeOfSample = sizeof(int32_t) * 3;

#endif


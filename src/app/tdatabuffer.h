// tdatabuffer.h

#if !defined __TDATABUFFER_H
#define __TDATABUFFER_H

#include <stdint.h>

#if !defined MAX_DATA_BUFFER_SIZE
#define MAX_DATA_BUFFER_SIZE	200
#endif

// Содержит служебную информацию и блок данных, которые будут помещены в
// выходной пакет - для передачи или записи в УХД
class TDataBuffer
{   
  public:             
	// макс. число БАЙТ в буфере данных
  static const uint32_t MaxDataSize = MAX_DATA_BUFFER_SIZE-8;

	uint16_t	packetNumber,			// номер пакета - заполняется при переводе буфера из состояния
														// заполнение данными в состояние ожидания передачи в КС или УХД
														// циклическая нумерация от 0 до 0xffff
														
					dataSize;					// число ОТСЧЕТОВ ДАННЫХ ИСПОЛЬЗУЕМОГО ТИПА в буфере data
	uint32_t	sync;							// значение таймера синхронизации для первого отсчета в буфере
					
	uint8_t		data[MAX_DATA_BUFFER_SIZE-8];

	inline uint16_t getServiceInfoSize(void)	{ return sizeof(packetNumber) + sizeof(dataSize) + sizeof(sync); }

	inline void write(uint16_t v)	{ reinterpret_cast<uint16_t*>(data)[dataSize++] = v; }
	inline void write(int16_t v)	{ reinterpret_cast<int16_t*>(data)[dataSize++] = v; }
	inline void write(int32_t v)	{ reinterpret_cast<int32_t*>(data)[dataSize++] = v; }   

	//
	// Ref_T_Size     размер типа данных, который считает dataSize, в байтах
	//
	
	// запись _одного_отсчета_данных_ из байтового буффера
	// szOfDataT - размер одного отсчета данных, байт
	inline void writeData(uint8_t* b, const uint32_t RefT_Size)
	{
		uint8_t index = dataSize * RefT_Size;
		for(uint8_t i=0; i<RefT_Size; ) data[index++] = b[i++];
		dataSize++;
	}   

	// Методы с использованием RefT_Size применяются, когда dataSize
	// представляет количество многоканальных отсчетов, состоящих из
	// нескольких отсчетов базового типа.
	// Например, при использовании для каждого канала отсчетов типа int16_t
	// размер многоканального отсчета при N каналов:
	//   RefT_Size = N * sizeof(int16_t)

	// Возвращает размер свободного места в буфере в отсчетах типа T      
	// RefT_Size - sizeof типа, для которого считается datSize
	template<class T> inline uint32_t free(const uint32_t RefT_Size)
	{
	  return MaxDataSize/sizeof(T) - dataSize * RefT_Size/sizeof(T);
	}

	// Возвращает указатель на текущую позицию для записи данных
	// RefT_Size - sizeof типа, для которого считается datSize
	template<class T> inline T* getCurrentDataPtr(const uint32_t RefT_Size)
	{
    return ((T*)data) + dataSize * RefT_Size/sizeof(T);
	}

	// Возвращает указатель на текущую позицию для записи данных
	template<class T> inline T* getCurrentDataPtr(void)
	{
    return ((T*)data) + dataSize;
	}

	// Добавление n к dataSize после записи в буфер внешними методами
	inline void dataSizeAdd(uint32_t n)
	{
	  dataSize += n;
	}

};          


//
typedef struct tagTDataBufferEx
{                
	uint16_t	packetNumber,			// номер пакета - заполняется при переводе буфера из состояния
														// заполнение данными в состояние ожидания передачи в КС или УХД
														// циклическая нумерация от 0 до 0xffff
														
					dataSize,					// число ОТСЧЕТОВ ДАННЫХ ИСПОЛЬЗУЕМОГО ТИПА в буфере data
					format,						// описатель формата данных в data
					channels;					// битовые флаги каналов в data
	uint32_t	sync;							// значение таймера синхронизации для первого отсчета в буфере
					
	uint8_t		data[MAX_DATA_BUFFER_SIZE-12];

//	inline uint8_t getServiceInfoSize(void)	{ return sizeof(packetNumber) + sizeof(dataSize) + sizeof(sync); }
	inline uint8_t getMaxDataSize(uint8_t szOfDataT)	{ return sizeof(data)/szOfDataT; }
	
	inline void writeuint16_t(uint16_t v)	{ ((uint16_t*)data)[dataSize++] = v; }
	inline void writeint16_t(int16_t v)	{ ((int16_t*)data)[dataSize++] = v; }
	inline void writeint32_t(int32_t v)	{ ((int32_t*)data)[dataSize++] = v; }   
	
	// запись _одного_отсчета_данных_ из байтового буффера
	// szOfDataT - размер одного отсчета данных, байт
	inline void writeData(uint8_t* b, uint8_t szOfDataT)
	{
		uint8_t index = dataSize*szOfDataT;
		for(uint8_t i=0; i<szOfDataT; ) data[index++] = b[i++];
		dataSize++;
	}   
}TDataBufferEx; 

#endif              

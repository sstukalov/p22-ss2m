// tdatabuffer.h

#ifndef TDATABUFFER_H
#define TDATABUFFER_H

#include <stdint.h>

//#ifndef MAX_DATA_BUFFER_SIZE
//#define MAX_DATA_BUFFER_SIZE	200
//#endif

// Содержит служебную информацию и блок данных, которые будут помещены в
// выходной пакет - для передачи или записи в УХД
class TDataBuffer
{   
  public:             
	// Размер служебных полей структуры
  static const uint32_t kServiceSize = 8;
	// макс. число БАЙТ в буфере данных
  static const uint32_t kMaxDataSize = MAX_DATA_BUFFER_SIZE - kServiceSize;

	uint16_t	packetNumber,			// номер пакета
						dataSize;					// число ОТСЧЕТОВ ДАННЫХ ИСПОЛЬЗУЕМОГО ТИПА в data[]
	uint32_t	sync;							// значение таймера синхронизации для первого отсчета в буфере
					
	uint8_t		data[MAX_DATA_BUFFER_SIZE - kServiceSize];

	inline uint16_t getServiceInfoSize(void)	{ return sizeof(packetNumber) + sizeof(dataSize) + sizeof(sync); }

	inline void write(uint16_t v)	{ reinterpret_cast<uint16_t*>(data)[dataSize++] = v; }
	inline void write(int16_t v)	{ reinterpret_cast<int16_t*>(data)[dataSize++] = v; }
	inline void write(int32_t v)	{ reinterpret_cast<int32_t*>(data)[dataSize++] = v; }   

	//
	// Ref_T_Size     размер типа данных, который считает dataSize, в байтах
	//
	
	// запись _одного_отсчета_данных_ из байтового буффера
	// szOfDataT - размер одного отсчета данных, байт
	inline void write(uint8_t* b, const uint32_t RefT_Size)
	{
		uint32_t index = dataSize * RefT_Size;
		for(uint32_t i = 0; i < RefT_Size; )
		{
			data[index++] = b[i++];
		}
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
	  return kMaxDataSize/sizeof(T) - dataSize * RefT_Size/sizeof(T);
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

#endif              

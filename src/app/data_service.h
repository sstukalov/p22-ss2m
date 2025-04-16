// data_service.h
//
// Обслуживание ввода данных из АЦП в выходные буферы

#ifndef DATA_SERVICE_H
#define DATA_SERVICE_H

#include <port.h>
#include "config/defines.h"
#include "tdatabuffer.h"
#include "comm.h"

//
class DataService
{
private:
	static const uint32_t		MaxSamples = SAMPLES_N;		// макс. количество отсчетов (Int32 * NUMC) в выходном буфере

	TDataBuffer	**buffers;

	uint16_t
			indexMin,						// начальный индекс в buffers
			indexMax,						// конечный индекс в buffers
			pktMin,							// начальный номер пакета
			pktMax,							// конечный номер пакета
			index,							// оперативный индекс в buffers - текущий буфер для ввода данных
			outIndex,						// индекс заполненного буфера - передается вызывающему коду
			packet;							// текущий номер пакета

	uint32_t	errors;				// число аппаратных ошибок

	uint32_t	loss;					// счетчик отброшенных пакетов

	int32_t		coffset[NUMC];		// коды коррекции смещения

	volatile bool ready;		//  готовность очередного буфера

	public:

	DataService(TDataBuffer *abuffers[], uint16_t iMin, uint16_t iMax,  uint16_t pMin, uint16_t pMax, int32_t *acoffset=0) :
		buffers(abuffers),
		indexMin(iMin),
		indexMax(iMax),
		pktMin(pMin),
		pktMax(pMax),
		loss(0)
		{
			if(acoffset)
				for(int i=0; i<NUMC; i++)
					coffset[i] = acoffset[i];
			else
				for(int i=0; i<NUMC; i++)
					coffset[i] = 0;
		}

	// Установка значений коррекции смещения
	//
	// offset[]			коды коррекции смещения для каналов 0..NUMC
	void setOffset(int32_t* offset)
	{
		for(int i=0; i<NUMC; i++)
			coffset[i] = offset[i];
	}

	// Возвращает true, если текущий буфер заполнен полностью
	bool isBufferDone(void) { return buffers[index]->dataSize >= MaxSamples ? true : false; }

	// Возвращает true при готовности очередного выходного буфера
	bool isOutBufferReady(void)		{ return ready; }

	// Код коррекции смещения для канала n
	// n		0 .. ADC_N-1
	int32_t getCOffset(int n)			{ return coffset[n]; }

	// Индекс текущего буфера для ввода данных
	uint16_t getIndex(void) { return index; }

	// Индекс очередного выходного буфера
	uint16_t getOutIndex(void) { return outIndex; }

	// 
	uint32_t getErrors(void) { return errors; }

	// Сброс флага готовности выходного буфера
	void clearReady(void)	{ ready = false; }

	// Инкремент счетчика аппаратных ошибок
	void sigError(void) { errors++; }

	uint32_t getLostPackets(void) { return loss; }

	// Установка в начальное состояние перед пуском измерения.
	// Внимание: При вызове из конструктора объекта ранее должна быть выполнена
	// инициализация массива значений, передаваемых в buffers.
	void reset(void)
	{
		index 		= indexMin;
		outIndex 	= 0;
		packet 		= pktMin;
		errors 		= 0;
		ready			= false;

		for(int i=indexMin; i<indexMax; i++)
		{
			buffers[i]->dataSize = 0; 
			buffers[i]->packetNumber = kPnBufferFree; 
		}
  }

	//
	// Переход к следующему буферу при заполнении текущего. 
	// Присваивает текущему буферу packetNumber и устанавливает флаг готовности выходного буфера.
	//
	// ts		timestamp для нового буфера
	//
	void nextBuffer(uint32_t ts)
	{
		ready = true;
		outIndex = index;
		buffers[index]->packetNumber = packet;
			
		if(++packet >= pktMax)
			packet = pktMin;
		
		if(++index >= indexMax)
			index = indexMin;
			
		buffers[index]->dataSize = 0; 
		if(buffers[index]->packetNumber != kPnBufferFree)
			loss++;
		buffers[index]->packetNumber = kPnBufferActive;
		buffers[index]->sync = ts;
	}
};    // class

#endif 


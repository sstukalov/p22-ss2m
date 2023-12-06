// tdatabuffers.h

#include "tdatabuffer.h"

//template <class T> class TDataBuffersContainer
class TDataBuffersContainer
{
	public:
		// состояние буфера
		static const uint8_t stFree			= 0;	// свободен
		static const uint8_t stBusy			= 1;	// занят - идет запись
		static const uint8_t stFull			= 2;	// заполнен данными

	protected:
		TDataBuffer 	*buffers;
		uint8_t 				*state;
		
		uint16_t	size,									// количество элементов в buffers и state
						maxDataSize,					// макс. кол-во БАЙТ в одном буфере
						freeBuffersNumber,		// количество свободных буферов
						fullBuffersNumber,		// количество заполненных буферов
						indexFree,						// указатель на очередной свободный буфер
						indexFull,						// указатель на очередной заполненный буфер
						sizeofTData;					// размер одного отсчета данных АЦП
		
	public:
		TDataBuffersContainer(uint8_t* buffer, uint8_t* astate, uint16_t asize, uint16_t amaxDataSize) :
			buffers((TDataBuffer*)buffer),
			state(astate),
			size(asize),                                               
			maxDataSize(amaxDataSize),
			freeBuffersNumber(asize),
			fullBuffersNumber(0),
			indexFree(0),
			indexFull(0),
			sizeofTData(0)
		{}                        

		uint16_t getDataSize(void) {return sizeofTData; }
		
		// получение макс. числа отсчетов в буфере (capasity)
		inline uint16_t getBufferMaxDataSize(void) { return maxDataSize; }

		inline uint16_t getFreeBuffers(void)	{ return freeBuffersNumber; }
		inline uint16_t getFullBuffers(void)	{ return fullBuffersNumber; }

		// получение текущего числа отсчетов в буфере
		inline uint16_t getBufferDataSize(int n)	{ return buffers[n].dataSize; }
		
		//----------  Запись и управление состоянием буферов  ---------------------

		void reset(void)
		{
			for(uint16_t i=0; i<size; i++)
			{
				state[i] = stFree;
				buffers[i].dataSize = 0;
			}
			freeBuffersNumber = size;
			fullBuffersNumber = 0;
			indexFree = 0;
			indexFull = 0;      
		}
			
/*		inline uint16_t writeint32_t(uint16_t n, T v)
		{
			buffers[n].writeint32_t(v);
			return buffers[n].dataSize; 
		} */

		inline uint16_t writeBData(uint16_t n, uint8_t*data, uint8_t sz)
		{                                
			sizeofTData = sz;
			buffers[n].writeData(data, sz);
			return buffers[n].dataSize; 
		}

		// получить номер первого свободного буфера
		inline int16_t getFreeBuffer(void)
		{
			if(!freeBuffersNumber) return -1;
			else return indexFree;
		}
			
		// получить номер первого свободного буфера и пометить его как занятый
		// выполняет установку указателя на следующий свободный буфер
		inline int16_t lockFreeBuffer(void)
		{
			if(!freeBuffersNumber) return -1;
			int16_t result = indexFree;
			if(++indexFree == size) indexFree = 0;
			freeBuffersNumber--;
			buffers[result].packetNumber = 0;
			buffers[result].dataSize = 0;
			state[result] = stBusy;
			return result;
		}         

		// перевод буфера в состояние "Free"
		inline void releaseBuffer(uint16_t n)
		{
			if(state[n] == stFull)
			{                
				if(--fullBuffersNumber > 0)
					if(++indexFull == size) indexFull = 0;
			}
			if(state[n] != stFree)
			{
				state[n] = stFree;
				if(++freeBuffersNumber == 1) indexFree = n;
				buffers[n].dataSize = 0;
			}
		}         

		// снять статус "Busy" с буфера с номером n
		// если в буфере есть данные, он переводится в состояние "Full",
		// иначе "Free"
		inline void unlockBuffer(uint16_t n)
		{
			if(buffers[n].dataSize)
			{
				state[n] = stFull;
				if(++fullBuffersNumber == 1) indexFull = n;
			}
			else releaseBuffer(n);
		}                     
		
		// перевод буфера с packetNumber==pn в состояние "Free"
		// возврат: true  - Ok
		//          false - не найден буфер с заданным pn
		inline bool releaseBufferByPacketNumber(uint16_t pn)
		{                         
			uint16_t i=indexFull;
			for(uint16_t c=0; c<size; c++)       
			{
				if(buffers[i].packetNumber == pn)
				{
					releaseBuffer(i);
					return true;
				}
				if(++i == size) i = 0;
			}
			return false;
		}

		//----------  Чтение  ---------------------------------
		
		inline int16_t getFullBuffer(void)
		{
			if(!fullBuffersNumber) return -1;
			else return indexFull; 
		}
			
		inline TDataBuffer* getBuffer(int16_t n)
		{
			return &buffers[n];
		}
};

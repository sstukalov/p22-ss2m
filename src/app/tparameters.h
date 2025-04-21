// tparameters.h
//
// „тение/запись параметров - значени€ с доступом по номеру паарметра (регистра)

#ifndef TPARAMETERS_H
#define TPARAMETERS_H                                                 

//
class TDevice_Parameters
{
	protected:	 
		uint16_t base(void) { return 0; }
		                                  
		// переопредел€ютс€ в производных классах дл€ реализации функциональности
		bool __write(uint16_t n, int32_t v);
		bool __read(uint16_t n, int32_t* vptr);

	public:
		// «апись значени€ v в параметр с номером n
		int16_t write(uint16_t n, int32_t v)
		{
			return __write(n, v)  ? 0 : -1;
		}

		// „тение значени€ параметра с номером n в переменную по адресу vptr
		int16_t read(uint16_t n, int32_t* vptr)
		{
			return __read(n, vptr) ? 0 : -1;
		}
};

extern TDevice_Parameters Parameters;    

#endif


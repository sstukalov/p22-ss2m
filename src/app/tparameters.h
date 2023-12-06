//*****************************************************************************
// tparameters.h
//
// project: ISS31/Pult/MDRV
//
//
//*****************************************************************************

#ifndef __PARAMETERS_H
#define __PARAMETERS_H                                                 

//*****************************************************************************
//*****************************************************************************

#define PM_SIZE						        1			// число блоков параметров 

// базовые адреса блоков параметров
#define PM_BASE_DEVICE				    0			// базова€ плата

// размеры блоков параметров
#define PM_SIZE_DEVICE					40
	
//*****************************************************************************
//
// Ѕазовый класс дл€ инкапсул€ции обращени€ к параметрам
//
class TParametersHandler
{
	uint16_t	baseVal,		// базовый адрес
					sizeVal;		// число параметров в блоке
	
	protected:	                                   
		// переопредел€ютс€ в производных классах дл€ реализации функциональности
		virtual bool __write(uint16_t n, int32_t v)    { return false; };
		virtual bool __read(uint16_t n, int32_t* vptr) { return false; };

	public:
		TParametersHandler(uint16_t base, uint16_t size) :
			baseVal(base),
			sizeVal(size)
			{}

		inline uint16_t base(void) { return baseVal; }
		inline uint16_t size(void) { return sizeVal; }

		// проверка номера параметра n на принадлежность к данному блоку		
		inline bool have(uint16_t n)
		{
			if(n >= base() && n <base()+size()) return true;
			else return false;
		}
			
		// запись значени€ v в параметр с номером n
		int16_t write(uint16_t n, int32_t v)
		{
			return have(n) ? __write(n, v) : -1;
		}

		// чтение значени€ параметра с номером n в переменную по адресу vptr
		int16_t read(uint16_t n, int32_t* vptr)
		{
			return have(n) ? __read(n, vptr) : -1;
		}
};
 
//*****************************************************************************
//
//  онтейнер обработчиков параметров. —одержит ссылки на несколько блоков 
// параметров. –еализует унифицированный интерфейс read/write дл€ доступа к параметрам.
//
class TParametersContainer
{
	TParametersHandler	*parameters[PM_SIZE];
	bool isParameterNV[PM_SIZE];								// =1 - блок параметров может сохран€тьс€
																							// в энергонезависимой пам€ти
	public:
		// возврат:	 0: Ok
		//					-1: некорректный номер параметра
		//					-2: ошибка выполнени€ операции
		int16_t write(uint16_t n, int32_t v)
		{ 
			for(int i=0; i<PM_SIZE; i++)
				if(parameters[i]->have(n)) return parameters[i]->write(n, v) ? 0 : -2;
			return -1;
		}

		// возврат:	 0: Ok
		//					-1: некорректный номер параметра
		//					-2: ошибка выполнени€ операции
		int16_t read(uint16_t n, int32_t* vptr)
		{
			for(int i=0; i<PM_SIZE; i++)
				if(parameters[i]->have(n)) return parameters[i]->read(n, vptr) ? 0 : -2;
			return -1;
		}
		
		void set(uint16_t n, TParametersHandler* h, bool isNV)
		{
			if(n < PM_SIZE)
			{
				parameters[n] = h;
				isParameterNV[n] = isNV;
			}
		}
		
		TParametersHandler* get(uint16_t n)
		{
			return n < PM_SIZE ? parameters[n] : 0;
		}

		// запись/чтение блока параметров с номером n в энергонезависимую пам€ть		
		int16_t save(uint16_t n)		{ return -1; }
		int16_t restore(uint16_t n) { return -1; }
};
		

//*****************************************************************************
// 
class TDevice_Parameters : public TParametersHandler
{
	virtual bool __write(uint16_t n, int32_t v);
	virtual bool __read(uint16_t n, int32_t* vptr);
	public:
		TDevice_Parameters(void) :
			TParametersHandler(PM_BASE_DEVICE, PM_SIZE_DEVICE) {}
};

//*****************************************************************************

void initParameters(void);

extern TParametersContainer Parameters;

#endif


// setup.h
//
// project: KPP3

#if !defined __SETUP_H
#define      __SETUP_H

#if !defined __TYPES_H
#include "types.h"
#endif            

//*****************************************************************************
class TUnifiedData
{
	protected:
		const char* const *names;
		short numItems;
	
	public:        
		
		TUnifiedData(const char* const aNames[], short aNumItems) :
			names(aNames), numItems(aNumItems) {};

		bool check(uint16_t index) 				{return index < numItems ? true : false;};
		const char* name(uint16_t index)	{return check(index) ? names[index] : " ERROR! ";};
		short nitems(void) 							{return numItems;};

		virtual uint8_t* data(void) = 0;
		virtual uint16_t size(void) = 0;
			      
		virtual int32_t get(uint16_t index) = 0;
		virtual int32_t set(uint16_t index, int32_t value) = 0;
};

//*****************************************************************************
//
// Системные настройки устройства
//
class TudSystemSetup : public TUnifiedData
{                                         
	TSetup1* p;
	
	public:        
		TudSystemSetup(TSetup1* s);
		
		virtual uint8_t* data(void) {return (uint8_t*)(p);}
		virtual uint16_t size(void) {return sizeof(TSetup1);}
			      
		virtual int32_t get(uint16_t index);
		virtual int32_t set(uint16_t index, int32_t value);
};

//*****************************************************************************
//
// Калибровочные коэффициенты
//
class TudSetupMeas : public TUnifiedData
{                                         
	TSetup2* p;
	
	public:        
		TudSetupMeas(TSetup2* s);
		
		virtual uint8_t* data(void) {return (uint8_t*)(p);}
		virtual uint16_t size(void) {return sizeof(TSetup2);}
			      
		virtual int32_t get(uint16_t index);
		virtual int32_t set(uint16_t index, int32_t value);
};

//*****************************************************************************
//
// IP
//
class TudSetupIP : public TUnifiedData
{                                         
	TSetup3* p;
	
	public:        
		TudSetupIP(TSetup3* s);
		
		virtual uint8_t* data(void) {return (uint8_t*)(p);}
		virtual uint16_t size(void) {return sizeof(TSetup3);}
			      
		virtual int32_t get(uint16_t index);
		virtual int32_t set(uint16_t index, int32_t value);
};

//*****************************************************************************

#define SETUP_NUM_ITEMS		3

extern TUnifiedData *Setup[SETUP_NUM_ITEMS];

#endif	// __SETUP_H


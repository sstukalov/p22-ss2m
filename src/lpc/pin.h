// pin.h     
//
// target: LPC2xxx/CortexM0/CortexM3
//
// Для CortexM0 в проекте необходимо определить CORTEX_M0
//

#if !defined __PIN_H
#define      __PIN_H

#include <port.h>

namespace HAL
{
#if defined CORTEX_M0
	class Pin
  {                     
  	static const uint32_t	offsetPin	= 0x04;
  	static const uint32_t	offsetOut	= 0x08;
  	static const uint32_t	offsetSet	= 0x0c;
  	static const uint32_t	offsetClr	= 0x10;
  	static const uint32_t	offsetDir	= 0x20;
  	
  	// 
  	uint32_t regBase, bit;
  	
  	public:
  	
  	Pin(uint32_t baseAddr,uint32_t bitNumber, bool dummy=true) :
  		regBase(baseAddr),
  		bit(1<<bitNumber)
  		{};
  	
  	Pin(const Pin& pin) :
  		regBase(pin.regBase),
  		bit(pin.bit)
  		{};
  		
  	inline void in(void)    {*((volatile uint32_t*)(regBase + offsetDir)) &= ~bit;};
  	inline void out(void)   {*((volatile uint32_t*)(regBase + offsetDir)) |= bit;};
  
  	inline void set(void)   {*((volatile uint32_t*)(regBase + offsetSet)) = bit;};
  	inline void clear(void) {*((volatile uint32_t*)(regBase + offsetClr)) = bit;};
  
  	inline void set(bool s)
  	{ 
  		if(s) *((volatile uint32_t*)(regBase + offsetSet)) = bit;
  		else  *((volatile uint32_t*)(regBase + offsetClr)) = bit;
  	}; 
  
  	inline bool get(void) {return *((volatile uint32_t*)(regBase + offsetPin)) & bit ? true : false;};
  };

#else		// LPC2xxx  Cortex_M3

  class Pin
  {
  	volatile uint32_t regPin, regSet, regDir, regClr, bit, negBit;
  	
  	public:
  	
  	Pin(uint32_t baseAddr,uint32_t bitNumber, bool dummy=true) :
  		regPin(baseAddr+0x14),
  		regSet(baseAddr+0x18),
  		regDir(baseAddr+0x00),
  		regClr(baseAddr+0x1C),
  		bit(1<<bitNumber),
  		negBit(~(1<<bitNumber))
  		{};
  	
  	Pin(const Pin& pin) :
  		regPin(pin.regPin),
  		regSet(pin.regSet),
  		regDir(pin.regDir),
  		regClr(pin.regClr),
  		bit(pin.bit),
  		negBit(pin.negBit)
  		{};
  		
  		
  	inline void in(void)    {*((volatile uint32_t*)regDir) &= negBit;};
  	inline void out(void)   {*((volatile uint32_t*)regDir) |= bit;};
  
  	inline void set(void)   {*((volatile uint32_t*)regSet) = bit;};
  	inline void clear(void) {*((volatile uint32_t*)regClr) = bit;};
  
  	inline void set(bool s)
  	{ 
  		if(s) *((volatile uint32_t*)regPin) |= bit;
  		else  *((volatile uint32_t*)regPin) &= negBit;
  	}; 
  
  	inline bool get(void) {return *((volatile uint32_t*)regPin) & bit ? 1 : 0;};
  };
  
#endif

  //
  class PinOut : public Pin
  {                 
  	private:
  		void in(void) {}
  		        
  	public:
	  	PinOut(uint32_t baseAddr,uint32_t abitNumber, bool dummy, bool initState) :
 		  	Pin(baseAddr, abitNumber, dummy)
 		  	{
 		  		initState ? set() : clear();
 		  		out();
 		  	}
 	};
};
#endif

// ssp.h                        
//
// SSP в режиме master 

#if !defined SSP_H
#define      SSP_H

#include <port.h>

#define SSP_08BITS				0x07		// 8 bits
#define SSP_16BITS				0x0f		// 16 bits
#define SSP_FF_SPI				0x00		// Frame Format: SPI
#define SSP_FF_TI					0x10		// Frame Format: TI
#define SSP_FF_MICROWIRE	0x20		// Frame Format: Microwire
#define SSP_CPOL0					0x00		// clock forced low
#define SSP_CPOL1					0x40		// clock forced high
#define SSP_CPHA0					0x00		// data on the first clock edge transition
#define SSP_CPHA1					0x80		// data on the second clock edge transition

namespace HAL
{
  class SSP
  {
  	protected:
  		uint32_t base;		// base address
  
  	public:      
  		
  		SSP(uint32_t aBase) : base(aBase) {};
  		
  		// settings: Control register bits 0:7
  		// clockrate: FPCLK clocks per bit
  		void setup(uint16_t settings, uint16_t clockrate)
		  {
		  	REG(base+0x0000) = (settings & 0xff) | ((clockrate/2-1)<<8);
		  	REG(base+0x0010) = 2;				// CPSDVSR
		  	REG(base+0x0004) = 0x00;			// off SSP
		  	REG(base+0x0004) = 0x04;			// set Master mode
		  	REG(base+0x0004) = 0x02;			// on SSP
		  } 
		  
		  inline void fastSetup(uint16_t settings, uint16_t clockrate)
		  {
		  	REG(base+0x0000) = (settings & 0xff) | ((clockrate/2-1)<<8);
		  }
  		
#define SSP_SETUP(settings, clockrate) (((settings) & 0xff) | (((clockrate)/2-1)<<8))
  		
		  inline void fastSetup(uint16_t setup)
		  {
		  	REG(base+0x0000) = setup;
		  }

  		inline bool busy(void)
  		{
  			return REG(base+0x000c) & 0x10 ? true : false;
  		}

  		inline void wait(void)
  		{
  			while(REG(base+0x000c) & 0x10);
  		}
  		
  		inline void emptyRxFIFO(void)
		  {         
		  	uint32_t dummy;
		  	// считать имеющиеся данные из FIFO
		  	while(REG(base+0x000c) & 0x04) dummy = REG(base+0x0008);
		  }
  
  		// write word, return immediately
  		inline void write(uint16_t data)
 		  {
		  	while(!(REG(base+0x000c) & 0x02)); //	while(busy());
  			REG(base+0x0008) = data;
  		}

  		inline void writeDirect(uint16_t data)
 		  {
  			REG(base+0x0008) = data;
  		}

  		// read from Rx FIFO
  		inline uint16_t read(void)
		  {       
		  	//	if(!busy() && !(REG(0x000c) & 0x04)) return 0xff;
		  	while(!(REG(base+0x000c) & 0x04));
		  	return REG(base+0x0008);
		  }

  		// read from Rx FIFO
  		inline uint16_t readDirect(void)
		  {       
		  	return REG(base+0x0008);
		  }

  		// check data availability at Rx FIFO
  		inline bool rxReady(void)
		  {       
		  	return (REG(base+0x000c) & 0x04) ? true : false;
		  }
  };
};      

#endif

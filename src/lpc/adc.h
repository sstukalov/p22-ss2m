// adc.h
//
// Работа с АЦП LPC2xxx - программный пуск/ожидание готовности по одному каналу.
//
// 

#ifndef ADC_H
#define ADC_H

#include <port.h>

//#define REG(a)	(*(volatile uint32_t*)(a))

namespace HAL
{
	class T_LPC2xxx_ADC
	{
		protected:  
			uint32_t base;
			
		public:                            
			union T_ADDR
			{
				struct tagADDR
				{
					unsigned long	DATA		:16;
					unsigned long					:8;
					unsigned long	CHN			:3;
					unsigned long					:3;
					unsigned long	OVERRUN	:1;
					unsigned long	DONE		:1;
				}bits;      
				unsigned long data;
			
				T_ADDR(const unsigned long v) : data(v) {}
			  operator unsigned long() const { return data;}
			};
			              
			//
			union T_ADCR
			{
				struct tagADDR
				{
			    unsigned long SEL      :8;
			    unsigned long CLKDIV   :8;
			    unsigned long BURST    :1;
			    unsigned long CLKS     :3;
			    unsigned long          :1;
			    unsigned long PDN      :1;
			    unsigned long          :2;
			    unsigned long START    :3;
			    unsigned long EDGE     :1;
			    unsigned long          :4;
				}bits;      
				unsigned long data;
			
				T_ADCR(const unsigned long v) : data(v) {}
			  operator unsigned long() const { return data;}
			};
	
			T_LPC2xxx_ADC(uint32_t aBase) : base(aBase) {}
			
			
			// инициализация
			// adcClk - требуемая тактовая частота АЦП (1..4,5 МГц) 
			// adcPClk - тактовая частота, подаваемая на узел АЦП - задается в PCLKSEL0
			void init(uint32_t adcClk, uint32_t adcPClk)
			{
				T_ADCR adcr(0);
				adcr.bits.SEL			= 0;
				adcr.bits.CLKDIV	= adcPClk/adcClk;
				adcr.bits.BURST  	= 0;
				adcr.bits.CLKS   	= 0;
				adcr.bits.PDN    	= 1;
				adcr.bits.START		= 0;  
				adcr.bits.EDGE   	= 0;
				REG(base) = adcr.data;
			}
			
			inline void start(uint16_t channel)
			{
				T_ADCR adcr(REG(base));
				adcr.bits.SEL 	= (1<<channel) & 0xff;
				adcr.bits.START = 1;
				REG(base) = adcr.data;
			}       
			
			inline bool ready(void)
			{
				T_ADDR adgdr(REG(base+0x04));
				return adgdr.bits.DONE ? true : false;
			}
			
			inline uint16_t getData(void)
			{
				T_ADDR adgdr(REG(base+0x04));
				return adgdr.bits.DATA;
			}
	};
};

#endif

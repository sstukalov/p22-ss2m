// i2c_def.h

#define IDATA

#define I2C_OK		0
#define I2C_ERROR_NODEV	1

// FPCLK_I2C задавать в defines проекта
//#define FPCLK_I2C XTAL		// FPCLK_I2C = FPCLK/4

// @03.06.08 выбор используемого интерфейса для MCU с I2Cn>1
/* #define I2CONSET  I20CONSET  
#define I2STAT    I20STAT    
#define I2DAT     I20DAT     
#define I2ADR     I20ADR     
#define I2SCLH    I20SCLH    
#define I2SCLL    I20SCLL    
#define I2CONCLR  I20CONCLR  */

// @17.10.11 наименования регистров для LPC213x
/*#define I2CONSET  I2C0CONSET  
#define I2STAT    I2C0STAT    
#define I2DAT     I2C0DAT     
#define I2ADR     I2C0ADR     
#define I2SCLH    I2C0SCLH    
#define I2SCLL    I2C0SCLL    
#define I2CONCLR  I2C0CONCLR */

// @07.11.11 наименования регистров для Cortex (LPC17xx)
#define I2CONSET  LPC_I2C0->I2CONSET    
#define I2STAT    LPC_I2C0->I2STAT    
#define I2DAT     LPC_I2C0->I2DAT     
#define I2ADR     LPC_I2C0->I2ADR     
#define I2SCLH    LPC_I2C0->I2SCLH    
#define I2SCLL    LPC_I2C0->I2SCLL    
#define I2CONCLR  LPC_I2C0->I2CONCLR



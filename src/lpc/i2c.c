//
// i2c_lpc.c
//
// Реализация I2C для LPCxx. На базе i2c.c из ARMLIB.
// Прерывание от I2C не используется, производится опрос регистра состояния.
// Скорость задается через константу I2C_BIT_FREQ, делитель вычисляется по реальной FPCLK
//
// 04.06.08  При вычислении делителя используется значение FPCLK_I2C (ранее FPCLK),
// которое определяется в i2c_def.h - для возможности отдельной настройки частоты fpclk для I2C.
//
// 30.07.08  Программирование PINSELx вынесено из i2c в модуль инициализации программы

#include <port.h>
#include <i2c.h>

#ifndef BIT
#define BIT(n) (1 << (n))
#endif

/* Master */
#define TW_START						0x08
#define TW_REP_START				0x10
/* Master Transmitter */
#define TW_MT_SLA_ACK				0x18
#define TW_MT_SLA_NACK			0x20
#define TW_MT_DATA_ACK			0x28
#define TW_MT_DATA_NACK			0x30
#define TW_MT_ARB_LOST			0x38
/* Master Receiver */
#define TW_MR_ARB_LOST			0x38
#define TW_MR_SLA_ACK				0x40
#define TW_MR_SLA_NACK			0x48
#define TW_MR_DATA_ACK			0x50
#define TW_MR_DATA_NACK			0x58
/* Misc */
#define TW_NO_INFO					0xF8
#define TW_BUS_ERROR				0x00

// bit defines
#define I2CON_AA			2
#define I2CON_SI			3
#define I2CON_STO			4
#define I2CON_STA			5
#define I2CON_I2EN		6

// <<<  
#ifndef I2C_BIT_FREQ
	#define I2C_BIT_FREQ	100000L
#endif

//-----------------------------------------------------------------------------
//
#define i2cSendStart()	{I2CONCLR=BIT(I2CON_SI); I2CONSET=BIT(I2CON_STA);}
//#define i2cSendStop()		{I2CONCLR=BIT(I2CON_SI); I2CONSET=BIT(I2CON_STO);}
  
//
/*static void delay(short d)
{
	while(d--){NOP;}
} */

//
void i2cSendStop()
{
	I2CONCLR=BIT(I2CON_SI); I2CONSET=BIT(I2CON_STO);
//	delay(10);
	while((I2CONSET & BIT(3)) == 0);	// test SI flag
}
            
//
void i2cWaitForComplete(void)
{
//	delay(10);
	while((I2CONSET & BIT(3)) == 0);	// test SI flag
	while(I2STAT == TW_NO_INFO);	// wait for a valid status code
} 
  
//
void i2cSendByte(uint8_t data)
{
	I2DAT = data;
	I2CONCLR = BIT(I2CON_SI);			// clear SI bit to begin transfer
}

//
void i2cReceiveByte(uint8_t ackFlag)
{
	if(ackFlag)
	{
		// ackFlag = TRUE: ACK the recevied data
		I2CONSET = BIT(I2CON_AA);
	}
	else
	{
		// ackFlag = FALSE: NACK the recevied data
		I2CONCLR = BIT(I2CON_AA);
	}
	I2CONCLR = BIT(I2CON_SI);			// clear SI bit to begin transfer
}

//-----------------------------------------------------------------------------
//
uint8_t i2c_init(void)
{
/* @30.07.08
	// setup SCL pin P02
	PINSEL0 &= ~(3<<4);
	PINSEL0 |=   (1<<4);
	// setup SDA pin P03
	PINSEL0 &= ~(3<<6);
	PINSEL0 |=   1<<6; */

	// set bitrate
	I2SCLH = FPCLK_I2C/I2C_BIT_FREQ/2;
	I2SCLL = FPCLK_I2C/I2C_BIT_FREQ/2;

	// disable and reset interface
	I2CONCLR = 0xFF;
//	delay(10);
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();

	// enable interface
	I2CONSET = BIT(I2CON_I2EN);           

	// transmit stop condition
	i2cSendStop();
	return 1;
}
//-----------------------------------------------------------------------------
//
//uint8_t i2cMasterSendNI(uint8_t deviceAddr, uint8_t length, byte* data)
uint8_t i2c_write_block(uint8_t slave, uint8_t subAddr, uint8_t* buffer, uint8_t sz)
{
	register uint8_t i, *d;
	uint8_t retval = I2C_OK;

	i2cSendStart();								i2cWaitForComplete();
	I2CONCLR = BIT(I2CON_STA);
                              
	// send slave address with write
	i2cSendByte(slave & 0xFE );		i2cWaitForComplete();

	// check if device is present and live
	if(I2STAT == TW_MT_SLA_ACK)
	{
		i2cSendByte(subAddr);				i2cWaitForComplete();

		for(i=0,d=buffer; i<sz; i++, d++)
		{
			i2cSendByte(*d);					i2cWaitForComplete();
		}
	}
	else
	{
		retval = I2C_ERROR_NODEV;	// device did not ACK it's address, return error
	}

	// transmit stop condition
	i2cSendStop();

	return retval;
}

//-----------------------------------------------------------------------------
//
//uint8_t i2cMasterReceiveNI(uint8_t deviceAddr, uint8_t length, uint8_t *data)
uint8_t i2c_read_block(uint8_t slave, uint8_t subAddr, uint8_t *buffer, uint8_t sz)
{
	uint8_t retval = I2C_OK;
	register uint8_t i, *d;

	i2cSendStart();								i2cWaitForComplete();
	I2CONCLR = BIT(I2CON_STA);

	i2cSendByte(slave & 0xFE );		i2cWaitForComplete();
	i2cSendByte(subAddr);					i2cWaitForComplete();

	i2cSendStart();								i2cWaitForComplete();
	I2CONCLR = BIT(I2CON_STA);
	i2cSendByte(slave | 0x01 );		i2cWaitForComplete();

	// check if device is present and live
	if(I2STAT == TW_MR_SLA_ACK)
	{
		for(i=sz, d=buffer; i>1; d++, i--)
		{
			i2cReceiveByte(1);		i2cWaitForComplete();
			*d = I2DAT;
		}
		// accept receive data and nack it (last-uint8_t signal)
		i2cReceiveByte(0);			i2cWaitForComplete();
		*d = I2DAT;
	}
	else
	{
		retval = I2C_ERROR_NODEV;	// device did not ACK it's address, return error
	}

	// transmit stop condition
	i2cSendStop();
	return retval;
}



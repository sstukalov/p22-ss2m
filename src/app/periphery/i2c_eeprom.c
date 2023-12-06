//	i2c_eeprom.c
//
//	–абота с EEPROM типа 24C02..16 через функции модул€ i2c.
//	ѕоддерживаютс€ только устройства, требующие передачи одного байта адреса
//	(+старшие биты адреса страницы в адресе устройства). 
//	ƒл€ двухбайтного адреса см. i2c_eeprom2.c
//
//	‘ормат байта адреса устройства:
//
//  1010 xxx?
//  ---- ---|                  
//    |   | +-- 0/1: write/read op
//    |   +---- 1K/2K:  A2 A1 A0		A2-A0 - hardwired device address
//    |         4K:     A2 A1 P0		P2-P0 - page address high bits
//    |         8K:     A2 P1 P0        
//    |         16K:    P2 P1 P0            
//    +-------- I2C ID for AT24xx

#include <port.h>
#include "i2c.h"
  
#define I2C_ID		0xA0		// AT24xx I2C id.
  
//-----------------------------------------------------------------------------
//
//	Read from one byte to one page of data from an AT24Cxx.
//	Performs a Random Read which is extended into a Sequential Read
//	when more than one byte is read.
//	Returns 1 to indicate that the bus is
//	not available or that the addressed device failed to acknowledge.
//                                                                
//	ba - начальный адрес
//
uint8_t i2c_eeprom_read_block(uint16_t ba, uint8_t* buffer, uint8_t n)
{
	register uint8_t b;

	b = (((uint8_t*)&ba)[1] << 1) & ~I2C_ID | I2C_ID;
	return i2c_read_block(b, (uint8_t) ba, buffer, n);
}

//-----------------------------------------------------------------------------
//
//	Write from one byte to one page of data to an AT24Cxx.
//	«аписывает максимум 1 страницу.
//	ћожно писать с произвольного адреса, но только до конца страницы.
//	≈сли продолжать писать дальше, то адрес заворачиваетс€, и запись
//	продолжаетс€ с начала текущей страницы.
//	Does not wait for write cycle to complete.
//	Returns 1 to indicate that the bus is not available
//	or that the addressed device failed to acknowledge.
//  
uint8_t i2c_eeprom_write_block(uint16_t ba, uint8_t* buffer, uint8_t n)
{
	register uint8_t b;

	b = (((uint8_t*)&ba)[1] << 1) & ~I2C_ID | I2C_ID;
	return i2c_write_block(b, (uint8_t) ba, buffer, n);
}


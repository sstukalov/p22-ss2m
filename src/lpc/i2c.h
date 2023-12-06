
#if !defined(I2C_H)
#define I2C_H

#include <i2c_def.h>

//
//  Interface init.
// 	return:
//	1	- Ok
//	0	- bus is not available
//
uint8_t i2c_init(void);

//
//	Send "start", defined as high-to-low SDA with SCL high.
//	Return with SCL, SDA low.
//
void i2c_start(void);
  
//
//	Send "stop", defined as low-to-high SDA with SCL high.
//	SCL expected low on entry. Return with SCL, SDA high.
//
void i2c_stop(void);
  
//
//	Clock out an acknowledge bit (low).
//	SCL expected low on entry. Return with SCL, SDA low.
//
void i2c_ACK(void);

//
//	Clock out a negative acknowledge bit (high).
//	SCL expected low on entry. Return with SCL low, SDA high.
//
void i2c_NACK(void);
  
//
//	1. Execute "start"
//	2. Shift out a byte to the.., most significant bit first.
//	   SCL, SDA expected low on entry. Return with SCL low.
//	Returns 1 to indicate failure by slave to acknowledge.
//
uint8_t i2c_start_shout(uint8_t dat);

//
//	Shift out a byte to the.., most significant bit first.
//	SCL, SDA expected low on entry. Return with SCL low.
//
void i2c_shout(uint8_t dat);

//
//	Shift in a byte from the AT24Cxx, most significant bit first.
//	SCL expected low on entry. Return with SCL low.
//
uint8_t i2c_shin(void);

//
//	Byte Write function.
//	Does not wait for write cycle to complete.
//	Returns 1 to indicate that the bus is not available
//	or that the addressed device failed to acknowledge.
//
uint8_t i2c_write_byte(uint8_t slave, uint8_t subAddr, uint8_t dat);
                    
//	Byte read.
//	Returns 1  to indicate that the bus is not available
//	or that the addressed device failed to acknowledge.
//
uint8_t i2c_read_byte(uint8_t slave, uint8_t* dat);

//
//	Write from one byte to one page of data to slave.
//	Does not wait for write cycle to complete.
//	Returns 1 to indicate that the bus is not available
//	or that the addressed device failed to acknowledge.
//  
uint8_t i2c_write_block(uint8_t slave, uint8_t subAddr, uint8_t IDATA * buffer, uint8_t sz);

//
//	Read from one byte to one page of data from slave.
//	Performs a Random Read which is extended into a Sequential Read
//	when more than one byte is read.
//	Returns 1 to indicate that the bus is
//	not available or that the addressed device failed to acknowledge.
//
uint8_t i2c_read_block(uint8_t slave, uint8_t subAddr, uint8_t IDATA *buffer, uint8_t sz);
  
//
uint8_t i2c_write_block_wa(uint8_t slave, uint16_t subAddr, uint8_t IDATA *buffer, uint8_t sz);

//
uint8_t i2c_read_block_wa(uint8_t slave, uint16_t subAddr, uint8_t IDATA *buffer, uint8_t sz);

//
uint8_t i2c_write_block_ex(uint8_t slave, uint8_t subAddr, uint8_t IDATA *buffer, uint8_t sz, uint8_t ex);
//
uint8_t i2c_read_block_ex(uint8_t slave, uint8_t subAddr, uint8_t IDATA *buffer, uint8_t sz, uint8_t* ex);


#endif	// I2C_H

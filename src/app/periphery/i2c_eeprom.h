// i2c_eeprom.h

#ifdef __cplusplus
   extern "C" {
#endif

uint8_t i2c_eeprom_read_block(uint16_t ba, uint8_t* buffer, uint8_t n);
uint8_t i2c_eeprom_write_block(uint16_t ba, uint8_t* buffer, uint8_t n);

#ifdef __cplusplus
}
#endif


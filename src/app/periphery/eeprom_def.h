// eeprom_def.h  
// Project: reg3k-s1
// PCB:     reg-3k-p1
// AT24C16
           
#define EEPROM_PG_SZ            16    // размер страницы, байт
#define EEPROM_PG_D_SZ          14    // число байт данных в странице = EEPROM_PG_SZ-sizeof(CRC16)
#define EEPROM_PG_N             64    // число страниц 

#define EEPROM_INIT()                     i2c_init()
#define EEPROM_RD_BLOCK(ba, buf, n)       i2c_eeprom_read_block(ba, buf, n)
#define EEPROM_WR_BLOCK(ba, buf, n)       i2c_eeprom_write_block(ba, buf, n)

#include "i2c.h"      
#include "i2c_eeprom.h"      
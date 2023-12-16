// setup.cpp
//
// Хранение setup в FLASH МК

#include <string.h>

#include <port.h>
#include <iap.h>
#include <crc16.h>
#include <putx.h>
#include "hal.h"
#include "setup.h"

TSetup		setup;

static const uint32_t kSetupAddress = 0x00078000;		// адрес хранения setup в FLASH
static const uint32_t kSetupSector  = 29;						// номер сектора FLASH

static uint8_t buffer[256];


//
void dump(uint8_t* p, uint16_t size)
{
	puts("\n");
	for(int i=0; i<size; i++)
	{
		putbx(*p++); putc(' ');
	}
	puts("\n");
}


// return		 0  Ok
// 					-1  ошибка CRC
int16_t loadSetup(void)
{
	TSetup* p = (reinterpret_cast<TSetup*>(kSetupAddress));

	dump(reinterpret_cast<uint8_t*>(p), sizeof(TSetup));

	uint16_t crc = calcBlockCRC16i(reinterpret_cast<uint8_t*>(p), sizeof(TSetup)-sizeof(uint16_t), 0xFFFF);

	puts("\n crc: 0x"); putwx(crc); putc('\n');

	if(p->crc16 == crc)
	{
		memcpy(reinterpret_cast<uint8_t*>(&setup), reinterpret_cast<uint8_t*>(kSetupAddress), sizeof(TSetup));
		return 0;
	}
	else 
		return -1;
}


// return		 0  Ok
// 					-1  ошибка записи в FLASH
int16_t saveSetup(void)
{
//	uint8_t buffer[256];

	setup.crc16 = calcBlockCRC16i(reinterpret_cast<uint8_t*>(&setup), sizeof(TSetup)-sizeof(uint16_t), 0xFFFF);
	memcpy(buffer, reinterpret_cast<uint8_t*>(&setup), sizeof(TSetup));

	puts("\n crc: 0x"); putwx(setup.crc16); putc('\n');

//	dump(reinterpret_cast<uint8_t*>(&setup), sizeof(TSetup));

  disable();
  uint32_t rc = IAP_PrepareSec(kSetupSector, kSetupSector);
	puts(" PrepareSec rc:"); putdw(rc); putc('\n');
  if(rc == IAP_STA_CMD_SUCCESS)
	{
    rc = IAP_EraseSec(kSetupSector, kSetupSector);
		puts(" EraseSec rc:"); putdw(rc); putc('\n');
  }
  enable(); 

	if(rc != IAP_STA_CMD_SUCCESS) return -1;

  disable();
  rc = IAP_PrepareSec(kSetupSector, kSetupSector);
  puts(" PrepareSec rc:"); putdw(rc); putc('\n');
  if(rc == IAP_STA_CMD_SUCCESS)
	{
    rc = IAP_CopyRAMToFlash(kSetupAddress, reinterpret_cast<long>(&buffer[0]), 256);
		puts(" buffer: 0x"); putdwx(reinterpret_cast<long>(&buffer[0])); putc('\n');
		puts(" CopyRAMToFlash rc:"); putdw(rc); putc('\n');
  }
  enable(); 

  return rc == IAP_STA_CMD_SUCCESS ? 0 : -1;
}


//
void printSetup(void)
{
	puts(" s/n: "); 				putw(setup.serialNumber);
	puts("\n address: "); 	putw(setup.address);
	puts("\n fd: "); 				putw(setup.fd);
	puts("\n offset[0][1][2]: "); 
	putl(setup.offset[0]); putc(' '); putl(setup.offset[1]); putc(' '); putl(setup.offset[2]);
	puts("\n offset[3][4][5]: "); 
	putl(setup.offset[3]); putc(' '); putl(setup.offset[4]); putc(' '); putl(setup.offset[5]); 
	putc('\n');
}


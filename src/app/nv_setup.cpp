// nv_setup.cpp
//
// Хранение setup в FLASH МК

#include <string.h>

#include <port.h>
#include <iap.h>
#include <crc16.h>
#include <putx.h>
#include "hal.h"
#include "nv_setup.h"

namespace nv_setup
{
const uint32_t kSetupAddress = 0x00078000;		// адрес хранения setup в FLASH
const uint32_t kSetupSector  = 29;						// номер сектора FLASH

__attribute__((aligned(16))) uint8_t buffer[256];


// return		 kRcOk, kRcCrcError
int16_t load(NvSetup* setup)
{
	NvSetup* p = (reinterpret_cast<NvSetup*>(kSetupAddress));

	uint16_t crc = calcBlockCRC16i(reinterpret_cast<uint8_t*>(p), sizeof(NvSetup)-sizeof(uint16_t), 0xFFFF);

	if(p->crc16 == crc)
	{
		memcpy(reinterpret_cast<uint8_t*>(setup), reinterpret_cast<uint8_t*>(kSetupAddress), sizeof(NvSetup));
		return kRcOk;
	}
	else 
		return kRcCrcError;
}


// return		 kRcOk, kRcWriteError
int16_t save(NvSetup* setup)
{
//	uint8_t buffer[256];

	setup->crc16 = calcBlockCRC16i(reinterpret_cast<uint8_t*>(setup), sizeof(NvSetup)-sizeof(uint16_t), 0xFFFF);
	memcpy(buffer, reinterpret_cast<uint8_t*>(setup), sizeof(NvSetup));

  disable();
  uint32_t rc = IAP_PrepareSec(kSetupSector, kSetupSector);
  if(rc == IAP_STA_CMD_SUCCESS)
    rc = IAP_EraseSec(kSetupSector, kSetupSector);
  enable(); 

	if(rc != IAP_STA_CMD_SUCCESS) return kRcWriteError;

  disable();
  rc = IAP_PrepareSec(kSetupSector, kSetupSector);
  if(rc == IAP_STA_CMD_SUCCESS)
	{
		// source должен быть выравнен на 16
    rc = IAP_CopyRAMToFlash(kSetupAddress, reinterpret_cast<long>(&buffer[0]), 256);
//		puts(" buffer: 0x"); putdwx(reinterpret_cast<long>(&buffer[0])); putc('\n');
//		puts(" CopyRAMToFlash rc:"); putdw(rc); putc('\n');
  }
  enable(); 

  return rc == IAP_STA_CMD_SUCCESS ? kRcOk : kRcWriteError;
}


//
void print(NvSetup* setup)
{
	puts(" s/n: "); 				putw(setup->serialNumber);
	puts("\n address: "); 	putw(setup->address);
	puts("\n fd: "); 				putw(setup->fd);
	puts("\n offset[0][1][2]: "); 
	putl(setup->offset[0]); putc(' '); putl(setup->offset[1]); putc(' '); putl(setup->offset[2]);
	puts("\n offset[3][4][5]: "); 
	putl(setup->offset[3]); putc(' '); putl(setup->offset[4]); putc(' '); putl(setup->offset[5]); 
	putc('\n');
}

};		// namespace
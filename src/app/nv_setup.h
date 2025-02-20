// nv_setup.h

#ifndef NV_SETUP_H
#define NV_SETUP_H

typedef struct tagNvSetup
{ 
	static const uint16_t kNumItems = 9;		// число элементов структуры

	int32_t		offset[6];			
	uint16_t  serialNumber,			// S/N
						address,					// Net address
						fd;								// ADC Fd
	uint16_t	reserved[2];
	uint16_t	crc16;	

	// Массив offset[] для каналов 1 2 3
	int32_t* getOffsetN1(void) { return offset; }

	// Массив offset[] для каналов 4 5 6
	int32_t* getOffsetN2(void) { return &offset[3]; }
} NvSetup;


namespace nv_setup
{
// return codes
const int16_t		kRcOk					= 0;
const int16_t		kRcCrcError		= -1;
const int16_t		kRcWriteError	= -2;

// return		 kRcOk, kRcCrcError
int16_t load(NvSetup* setup);

// return		 kRcOk, kRcWriteError
int16_t save(NvSetup* setup);

//
void print(NvSetup* setup);
};

#endif	// NV_SETUP_H

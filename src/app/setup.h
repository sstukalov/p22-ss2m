// setup.h

#ifndef SETUP_H
#define SETUP_H

typedef struct tagSetup
{ 
	static const uint16_t kNumItems = 9;		// число элементов структуры

	int32_t		offset[6];			
	uint16_t  serialNumber,			// S/N
						address,					// Net address
						fd;								// ADC Fd
	uint16_t	reserved;
	uint16_t	crc16;	
} TSetup;

extern TSetup setup;


// return		 0  Ok
// 					-1  ошибка CRC
int16_t loadSetup(void);

// return		 0  Ok
// 					-1  ошибка записи в FLASH
int16_t saveSetup(void);

//
void printSetup(void);

#endif	// SETUP_H

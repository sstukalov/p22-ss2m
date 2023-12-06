// setup.cpp

#include "setup.h"

//*****************************************************************************

TSetup1		Setup1;
TSetup2		Setup2;
TSetup3 Setup3; 
                      
                      
static TudSystemSetup		s0(&Setup1);
static TudSetupMeas			s1(&Setup2);
static TudSetupIP				s2(&Setup3);

TUnifiedData *Setup[SETUP_NUM_ITEMS] = {&s0, &s1, &s2};
		
//*****************************************************************************

static const char* const namesSetup1[SETUP1_ITEMS]=
{                  
	"Serial Number :",
	"Net Address   :", 
	"MAC Lo        :",
	"MAC Hi        :",
	"p0 ","p1 "
};


static const char* const namesSetup2[SETUP2_ITEMS]=
{                  
	"CC 0     :",
	"CC 1     :",
	"CC 2     :",
	"acc X    :",
	"acc Y    :",
	"acc Z    :",
	"offset 0 :",
	"offset 1 :",
	"offset 2 :",
	"v9  ", "v10 ","v11 ","v12 ","v13 ","v14 ","v15 "
};

static const char* const namesSetup3[SETUP3_ITEMS]=
{                  
	"IP address  :",
	"subnet mask :",
	"gateway     :",
	"server      :",
	"ADC Fs (Hz) :",
	"v5  ","v6  ","v7  ","v8  ","v9  ",
	"v10 ","v11 ","v12 ","v13 ","v14 ","v15 "
};


//*****************************************************************************
//											         SystemSetup
//*****************************************************************************

TudSystemSetup::TudSystemSetup(TSetup1* s) :
	TUnifiedData(namesSetup1, SETUP1_ITEMS),
	p(s)
{
}

int32_t TudSystemSetup::get(uint16_t index)
{                   
	switch(index)
	{
		default:	return -1;
		case 0:		return p->serialNumber;
		case 1:		return p->address;
		case 2:		return p->MAC_lo;
		case 3:		return p->MAC_hi;
		case 4:		return p->r[0];
		case 5:		return p->r[1];
	}
}

int32_t TudSystemSetup::set(uint16_t index, int32_t v)
{               
	if(index > 1  &&  index < SETUP1_ITEMS) return p->r[index-2] = v;
	switch(index)
	{
		default:	return -1;
		case 0:		return p->serialNumber = v;
		case 1:		return p->address = v;
		case 2:		return p->MAC_lo;
		case 3:		return p->MAC_hi;
		case 4:		return p->r[0];
		case 5:		return p->r[1];
	}         
}


//*****************************************************************************
//		
//*****************************************************************************

TudSetupMeas::TudSetupMeas(TSetup2* s) :
	TUnifiedData(namesSetup2, SETUP2_ITEMS),
	p(s)
{
}

int32_t TudSetupMeas::get(uint16_t index)
{                   
	if(index < SETUP2_ITEMS) return p->v[index];
	switch(index)
	{
		default:	return -1;
	}                     
}                       
                        
int32_t TudSetupMeas::set(uint16_t index, int32_t v)
{                       
	if(index < SETUP2_ITEMS) return p->v[index] = v;
	switch(index)
	{
		default:	return -1;
	}         
}

//*****************************************************************************

TudSetupIP::TudSetupIP(TSetup3* s) :
	TUnifiedData(namesSetup3, SETUP3_ITEMS),
	p(s)
{
}

int32_t TudSetupIP::get(uint16_t index)
{                   
	if(index < SETUP3_ITEMS) return p->v[index];
	switch(index)
	{
		default:	return -1;
	}                     
}                       
                        
int32_t TudSetupIP::set(uint16_t index, int32_t v)
{                       
	if(index < SETUP3_ITEMS) return p->v[index] = v;
	switch(index)
	{
		default:	return -1;
	}         
}

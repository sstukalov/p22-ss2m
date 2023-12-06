// iap.h
// 
// Поддержка IAP для LPCxxx. На базе iap.c от NXP.
// Добавлены команды работы с отдельными страницами и readUID.
//

#ifndef __IAP_H
#define	__IAP_H

#ifdef __cplusplus
   extern "C" {
#endif

/* IAP Command */
#define		IAP_CMD_PrepareSec				50		//select sector
#define		IAP_CMD_CopyRAMToFlash		51		//copy data from ram to flash
#define		IAP_CMD_EraseSec					52		//erase sector
#define		IAP_CMD_BlankChkSec				53		//check if sector is blank
#define		IAP_CMD_ReadParID					54		//read chip ID
#define		IAP_CMD_ReadBootVer				55		//read BOOT version
#define		IAP_CMD_Compare						56		//compare
#define		IAP_CMD_REINVOKEISP				57		//reinvoke ISP command
#define		IAP_CMD_ReadUID						58		// read UID
#define		IAP_CMD_ErasePage					59		// erase page
#define		IAP_CMD_EraseInfoPage			60		// erase info page

/* IAP Status Codes */
#define IAP_STA_CMD_SUCCESS 								0
#define IAP_STA_INVALID_COMMAND							1
#define IAP_STA_SRC_ADDR_ERROR 							2
#define IAP_STA_DST_ADDR_ERROR 							3
#define IAP_STA_SRC_ADDR_NOT_MAPPED 				4
#define IAP_STA_DST_ADDR_NOT_MAPPED 				5
#define IAP_STA_COUNT_ERROR 								6
#define IAP_STA_INVALID_SECTOR 							7
#define IAP_STA_SECTOR_NOT_BLANK						8
#define IAP_STA_SECTOR_NOT_PREPARED_FOR_WRITE_OPERATION 	9
#define IAP_STA_COMPARE_ERROR 							10
#define IAP_STA_BUSY 												11

#define IAP_STA_INVALD_PARAM 								12

extern unsigned long IAP_PrepareSec (unsigned long,  unsigned long);
extern unsigned long IAP_CopyRAMToFlash (unsigned long dst,  unsigned long src, 
																		unsigned long number);
extern unsigned long IAP_EraseSec (unsigned long StartSecNum,  unsigned long EndSecNum);
extern unsigned long IAP_BlankChkSec (unsigned long StartSecNum,  unsigned long EndSecNum,
																		unsigned long * pResult);
extern unsigned long IAP_ReadParID (unsigned long * PartID);				
extern unsigned long IAP_ReadBootVer (unsigned long * MajorVer, unsigned long * MinorVer);
extern unsigned long IAP_Compare (unsigned long dst,  unsigned long src, 
	   															unsigned long number, unsigned long *offset);
extern void IAP_ReinvokeISP(void);	
extern unsigned long IAP_ErasePage (unsigned long StartPgNum,  unsigned long EndPgNum);
extern unsigned long IAP_EraseInfoPage (unsigned long StartPgNum,  unsigned long EndPgNum);

#ifdef __cplusplus
   }
#endif
	
#endif

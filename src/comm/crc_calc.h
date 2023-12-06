// crc_calc.h
//
// ќбъ€вление интерфейса вычислени€ CRC.

#ifndef CRC_CALC_H
#define CRC_CALC_H

#include <stdint.h>
#include <crc.h>

class CrcCalc
{
public:
  // ¬ычисление CRC массива U8.
  // 
  // crcVal   начальное значение CRC
  // data     указатель на данные
  // size     размер блока данных, байт
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint8_t* data, uint32_t size) = 0;

  // ¬ычисление CRC значени€ U8.
  // 
  // crcVal   начальное значение CRC
  // data     байт данных
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint8_t data) = 0;

  // ¬ычисление CRC значени€ U32.
  // 
  // crcVal   начальное значение CRC
  // data     слово данных
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint32_t data) = 0;
};


// ¬ычисление побайтовой контрольной суммы, результат в u32
class CrcCalc_CheckSum
{
public:
  // ¬ычисление  — блока пам€ти.
  // 
  // data     указатель на данные
  // size     размер блока, байт
  //
  // retval   значение  —
  virtual uint32_t getCrc(uint8_t* data, uint32_t size)
  {
    uint32_t cs = 0;
    for(int i=0; i<size; i++)
      cs += data[i];
    return cs;
  }
};


// CRC32 IEEE802.3 (CRC32 CCITT, CRC Ethernet)
//
// Poly: 0x04C11DB7
// Init: 0xFFFFFFFF
// RefIn: False
// RefOut: False
// XorOut: 0x00000000
class CrcCalc_Crc32_IEEE_802_3
{
public:
  static const uint32_t kInitCrc = 0xFFFFFFFF;
	
  // ¬ычисление CRC массива U8.
  // 
  // crcVal   начальное значение CRC
  // data     указатель на данные
  // size     размер блока данных, байт
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint8_t* data, uint32_t size)
  {
	  uint32_t crc = crcVal;
	  return crc32_ieee802_3_stream_check(&crc, data, size);
  }
  
  // ¬ычисление CRC значени€ U8.
  // 
  // crcVal   начальное значение CRC
  // data     байт данных
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint8_t data)
  {
	uint32_t crc = crcVal;
	return crc32_ieee802_3_check(&crc, data);
  }
  
  // ¬ычисление CRC значени€ U32.
  // 
  // crcVal   начальное значение CRC
  // data     слово данных
  //
  // retval   значение CRC
  virtual uint32_t getCrc(uint32_t crcVal, uint32_t data)
  {
	uint32_t crc = crcVal;
	crc32_ieee802_3_check(&crc, data & 0xFF);
	crc32_ieee802_3_check(&crc, (data >>  8) & 0xFF);
	crc32_ieee802_3_check(&crc, (data >> 16) & 0xFF);
	return crc32_ieee802_3_check(&crc, (data >> 24) & 0xFF);
  }
};

#endif

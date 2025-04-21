// sectors_map.h
//
// SectorsMap - адреса и размер секторов FLASH МК

#ifndef SECTORS_MAP_H
#define SECTORS_MAP_H

#include <stdint.h>

using SectorsMap_t = struct sectors_map_t
{
  uint32_t  startAddress[CPU_SECTORS_NUM],                    // начальный адрес сектора
            size[CPU_SECTORS_NUM];                            // размер, байт
	
	uint32_t getSize(void) { return CPU_SECTORS_NUM; }
};

#endif

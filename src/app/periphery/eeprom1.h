
#ifdef __cplusplus
   extern "C" {
#endif

typedef unsigned char HNDL_T;			// тип дл€ дескриптора блока (handle)

// NOTES: All data stored as logical blocks identified by unique handles
// Write and read requests by block available only 
// If the handle in write request is exist than old data block persisted
// (used as backup copy), and more old data block (if one exist) freed

// Write to EEPROM request routine, 
// it's return since write initiated immediatly
// Paremeters :
// handle - unique data identificator 
// data - data for storing
// n - data size 
// Return :
// > 0 if request is start successly
//  0 - in process (other request executing)
// -1 - malfunction
// -2 - no room 
// -3 - no more handles available
int writeEEPROM( HNDL_T handle, const uint8_t* data, uint16_t n );

// End of write awaiting routine,
// it's check for complete and return immediatly
// Return last request state:
// > 0 if write complete ( or not executed since power up )
//  0 - in process
// -1 - malfunction
// -2 - no room 
int awaitWriteEEPROM( void );

// Read from EEPROM request routine, 
// it's not returning while data reading
// Paremeters :
// handle - unique data identificator 
// data - data for storing
// n - data size 
// Return :
// 2	- данные считаны из резервного блока, требуетс€ перезапись данных дл€ handle
// 1	- Ok
// 0	- устройство не готово
// -1 - handle не обнаружен
// -2	- ошибка CRC дл€ основного и резервного блоков
int readEEPROM( HNDL_T handle, uint8_t* data, uint16_t n );

//
// »нициализаци€ аппаратного интерфейса и заполнение каталога.
// 1	- чиста€ м/сх
// 0	- Ok
// -1 - устройство не готово
//
int initEEPROM(void);

// periodically called routine given time quantum for 
// some internal processing (e.q. for write process) 
// must be use minimal possible runtime
void EEPROMtimeSlice( void );

// ”даление handle. 
// ѕомечает блок, зан€тый под handle, как неиспользуемый
// и инициирует запись блока. 
// ¬озврат:
// 1	- Ok
// 0	- handle не обнаружен
// -1	- не окончен предыдущий цикл записи
int EEPROM_DeleteHandle(HNDL_T handle);

// ¬озвращает handle дл€ страницы с номером pgn
// ѕри некорректном pgn возвращает -1 
int EEPROM_GetPgHandle(unsigned pgn);

#ifdef __cplusplus
}
#endif

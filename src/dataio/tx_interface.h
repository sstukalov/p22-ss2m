// tx_interface.h
//
// Интерфейс передачи данных в канал связи

#ifndef TX_INTERFACE_H
#define TX_INTERFACE_H

class TxInterface
{
public:                                   
	// Передача данных из buffer в канал связи
	// size     	кол-во байт для передачи
	// forceTx  	немедленная передача 
	// 
	// return			количествово переданных байт
	uint16_t write(uint16_t num, uint8_t *buffer, uint16_t size, bool forceTx=false);
	
	// Возвращает кол-во свободных байт в выходном буфере
	uint16_t getFree(uint16_t num);

	// Сброс выходного буфера
	void reset(uint16_t num);
};

#endif

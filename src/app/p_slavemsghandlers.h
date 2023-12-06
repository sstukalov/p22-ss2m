// p_slavemsghandlers.h
//
// Обработчики прикладных сообщений для ведомого устройства.
 
namespace protocol
{
	void RxMessageHandler(uint8_t* msg, uint16_t destAddress, uint16_t srcAddress);
};

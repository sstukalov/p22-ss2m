# Startup code для проекта iss9p-sk1768  (отладка проекта iss9p на плате SK-LPC1768)

Проект отлаживается на плате SK-MLPC1768, XTAL = 12.0 MHz.

## Настройки

### Clocking
XTAL  12.0 MHz

PCLCK = CCLK / 8 = 12 MHz

**Актуальная конфигурация**
MSEL     0x000C
NSEL     0x0001
CCLKSEL  0x0003
FCCLK -> 96 MHz


### Stack
Stack_Size  EQU  0x00000800

### Heap
Heap_Size  EQU  0x00000000
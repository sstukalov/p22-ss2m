// putx.h
 
#ifndef	PUTX_H
#define	PUTX_H

#ifdef __cplusplus
   extern "C" {
#endif

#define putc(c)		__putc(c)
#define puts(s)		__puts(s)

// hal_uarts.cpp
void __putc(const char c);
void __puts(const char* s);

void putbx(const unsigned char b);
void putwx(const unsigned w);
void putdwx(const unsigned long dw);
void putdwx_zs(const unsigned long dw);	// zero supression
void putd(int d);
void putl(long d);
void putw(unsigned short w);
void putdw(unsigned long dw);

void rprintfFloat(char numDigits, double x);

#ifdef __cplusplus
   }
#endif

#endif	// _PUTXX_H


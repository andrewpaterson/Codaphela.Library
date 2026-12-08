/* platform_generic.h: the differential runner's own, in place of Csmith's (difftest.py copies it into each run's
   runtime folder beside Csmith's csmith.h, random_inc.h and safe_math.h; csmith.h includes it in quotes, so a header
   elsewhere on the include path wouldn't be used).  DifferentialTestingPlan.txt steps 1 and 2 say why each part is
   here:
   - The checksum is printed as 8 hex digits, two 16 bit halves through %X (%X of a uint32_t is wrong where int is
     16 bits; Libc65's inttypes.h had no PRIX32 until step 12a): the same text from g++, avr-gcc and Libc65 whatever
     the width of int.
   - UNSAFE_FLOAT leaves out safe_math.h's float range checks (hex float literals, or ldexpf with __STDC__, both of
     which the targets had not until step 12): floats are off in every option set, so no program's meaning changes,
     and the programs stay those the runs so far made.
   - On the AVR (triage only), stdout is UART0, which simavr prints, and the program ends by sleeping with interrupts
     off, which ends simavr's run. */
#ifndef PLATFORM_GENERIC_H
#define PLATFORM_GENERIC_H

#include <stdio.h>
#include <stdint.h>

#define UNSAFE_FLOAT

#if defined(__AVR__)
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
static int platform_uart_putchar(char c, FILE* stream)
{
	(void)stream;
	while (!(UCSR0A & (1 << UDRE0)))
	{
	}
	UDR0 = c;
	return 0;
}
static FILE platform_uart_stdout;	/* Set up by platform_main_begin: FDEV_SETUP_STREAM's designated initialisers aren't C++. */
#endif

static void platform_main_begin(void)
{
#if defined(__AVR__)
	UCSR0B = (1 << TXEN0);
	fdev_setup_stream(&platform_uart_stdout, platform_uart_putchar, NULL, _FDEV_SETUP_WRITE);
	stdout = &platform_uart_stdout;
#endif
}

static void platform_main_end(uint32_t crc, int flag)
{
	(void)flag;
	printf("checksum = %04X%04X\n", (unsigned int)(crc >> 16), (unsigned int)(crc & 0xFFFFu));
#if defined(__AVR__)
	while (!(UCSR0A & (1 << TXC0)) && !(UCSR0A & (1 << UDRE0)))
	{
	}
	cli();
	sleep_mode();	/* simavr ends a run that sleeps with interrupts off. */
#endif
}

#define MB (1<<20)

#endif /* PLATFORM_GENERIC_H */

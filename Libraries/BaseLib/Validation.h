#ifndef __VALIDATION_H__
#define __VALIDATION_H__
#include <signal.h>

#ifdef _MSC_VER
#define BREAK()	__debugbreak();
#endif // _MSC_VER


#ifdef WIN_GNU_32
#define BREAK()	__asm__ volatile("int3\n\tnop");  //nop keeps the debugger on the breaking line.
#endif // WIN_GNU_32


#ifdef LINUX_GNU
#define BREAK()	__asm__ volatile("int3\n\tnop");  //nop keeps the debugger on the breaking line.
#endif // LINUX_GNU


#ifdef __LIBC65__
//Libc65's: under the HCP65 kernal it ends the program (exit code -1, the debugger told where), else it stops the processor.
extern "C" void __Break(void) noexcept;
//Libc65's: true and under the HCP65 kernal __Break goes on when no debugger watches (TestLib's, so a run counts its
//failures).
extern "C" void __BreakGoesOnUnwatched(bool bGoOn) noexcept;
#define BREAK()	__Break();
#endif // __LIBC65__


//What the environment variable BASELIB_BREAK asks of a run: "0" turns its breaks off (the logger's on an error or a
//warning, and a failed Validate's), "1" turns the logger's on, and anything else leaves them as the build has them.
enum EBreakSwitch
{
	BSW_AsBuilt,
	BSW_Off,
	BSW_On
};


EBreakSwitch	ParseBreakSwitch(const char* szValue);
EBreakSwitch	GetBreakSwitch(void);


//Breaks if the test, which can be any expression, is false.
#define Validate(test)	{ if (!(test) && (GetBreakSwitch() != BSW_Off)) { BREAK() } }


#endif // __VALIDATION_H__


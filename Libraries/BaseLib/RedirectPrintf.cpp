#include <stdio.h>
#include <stdarg.h>
#include "Chars.h"
#include "StackMemory.h"
#include "DebugOutput.h"
#include "RedirectPrintf.h"


PrintFunction	gPrintFunction = NULL;


//////////////////////////////////////////////////////////////////////////
//
// printf to the print function, or to the debug output if there is none.
// Returns how many characters were printed, negative if the format can't be.
//
//////////////////////////////////////////////////////////////////////////
int eprintf(const char* szFormat, ...)
{
	va_list				vaMarker;
	int					iLength;
	CStackMemory<1 KB>	cStack;
	char*				sz;

	va_start(vaMarker, szFormat);
	iLength = vsnprintf(NULL, 0, szFormat, vaMarker);
	va_end(vaMarker);
	if (iLength <= 0)
	{
		return iLength;
	}

	sz = (char*)cStack.Init((size)iLength + 1);
	va_start(vaMarker, szFormat);
	vsnprintf(sz, (size)iLength + 1, szFormat, vaMarker);
	va_end(vaMarker);

	if (gPrintFunction == NULL)
	{
		EngineOutput(sz);
	}
	else
	{
		gPrintFunction(sz);
	}
	cStack.Kill();
	return iLength;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SetPrintFunction(PrintFunction pPrintFunction)
{
	gPrintFunction = pPrintFunction;
}

#ifdef _WIN32
#include <stdio.h>
#include "WindowsError.h"


//////////////////////////////////////////////////////////////////////////
//
// Windows' text for the error, without the new line it ends with, or its
// number if Windows has none for it.
//
//////////////////////////////////////////////////////////////////////////
char* WindowsErrorCodeToString(DWORD errorMessageID)
{
	size	iCount = IncrementLogToStringCount();
	size	iLen;

	if (errorMessageID == 0)
	{
		gaszLogToStringScratchPad[iCount][0] = '\0';
	}
	else
	{
		LPSTR messageBuffer = nullptr;
		DWORD uiLength = FormatMessageA( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		                            NULL,
		                            errorMessageID,
		                            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		                            (LPSTR)&messageBuffer,
		                            0,
		                            NULL);

		if ((uiLength == 0) || (messageBuffer == NULL))
		{
			snprintf(gaszLogToStringScratchPad[iCount], LOG_TO_STRING_MAX_LENGTH, "Error %lu", errorMessageID);
			return gaszLogToStringScratchPad[iCount];
		}

		StrCpySafe(gaszLogToStringScratchPad[iCount], messageBuffer, LOG_TO_STRING_MAX_LENGTH);
		iLen = strlen(gaszLogToStringScratchPad[iCount]);
		while ((iLen > 0) && ((gaszLogToStringScratchPad[iCount][iLen - 1] == '\n') || (gaszLogToStringScratchPad[iCount][iLen - 1] == '\r')))
		{
			iLen--;
			gaszLogToStringScratchPad[iCount][iLen] = '\0';
		}

		LocalFree(messageBuffer);
	}
	return gaszLogToStringScratchPad[iCount];
}


#endif // _WIN32


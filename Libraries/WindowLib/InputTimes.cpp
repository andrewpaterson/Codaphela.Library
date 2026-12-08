/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/Chars.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/Timer.h"
#include "InputTimes.h"


#define INPUT_TIMES_FLUSH_LINES			1024  //Written to the file this often, when a window's loop ends,
#define INPUT_TIMES_FLUSH_MICROSECONDS	500000  //and this long after the last write, so a program killed keeps its times.


enum EInputTimesState
{
	ITS_Unknown,
	ITS_Off,
	ITS_On,
};


EInputTimesState	geInputTimesState = ITS_Unknown;
CDiskFile			gcInputTimesFile;
CChars				gszInputTimes;
size				guiInputTimesLines = 0;
int64				giInputTimesWritten = 0;


//////////////////////////////////////////////////////////////////////////
//
// Whether the times are being written, looking at WINDOWLIB_INPUT_TIMES
// the first time.
//
//////////////////////////////////////////////////////////////////////////
bool InputTimesOn(void)
{
	const char*	szFile;

	if (geInputTimesState == ITS_Unknown)
	{
		geInputTimesState = ITS_Off;
		szFile = getenv("WINDOWLIB_INPUT_TIMES");
		if (szFile && (szFile[0] != '\0'))
		{
			gcInputTimesFile.Init(szFile);
			if (gcInputTimesFile.Open(EFM_Write_Create))
			{
				gszInputTimes.Init();
				geInputTimesState = ITS_On;
			}
			else
			{
				gcInputTimesFile.Kill();
			}
		}
	}
	return geInputTimesState == ITS_On;
}


//////////////////////////////////////////////////////////////////////////
//
// A word of the detail; spaces in it (a key's name, a window's title)
// become underscores, so a line is always four words.
//
//////////////////////////////////////////////////////////////////////////
static void AppendWord(CChars* psz, const char* szWord)
{
	size	i;
	char	c;

	if ((szWord == NULL) || (szWord[0] == '\0'))
	{
		psz->Append("-");
		return;
	}
	for (i = 0; szWord[i] != '\0'; i++)
	{
		c = szWord[i];
		psz->Append(((c == ' ') || (c == '\t')) ? '_' : c);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InputTimesRecord(const char* szWhat, const char* szDetail, int64 iValue)
{
	int64	iNow;

	if (!InputTimesOn())
	{
		return;
	}

	iNow = GetDebugMicroseconds();
	gszInputTimes.Append(iNow);
	gszInputTimes.Append(' ');
	AppendWord(&gszInputTimes, szWhat);
	gszInputTimes.Append(' ');
	AppendWord(&gszInputTimes, szDetail);
	gszInputTimes.Append(' ');
	gszInputTimes.Append(iValue);
	gszInputTimes.AppendNewLine();
	guiInputTimesLines++;
	if ((guiInputTimesLines >= INPUT_TIMES_FLUSH_LINES) || (iNow - giInputTimesWritten >= INPUT_TIMES_FLUSH_MICROSECONDS))
	{
		InputTimesFlush();
		giInputTimesWritten = iNow;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InputTimesFlush(void)
{
	if (geInputTimesState != ITS_On)
	{
		return;
	}
	if (gszInputTimes.Length() > 0)
	{
		//Given to the system, not flushed to the disk (FlushFileBuffers takes milliseconds): the program's own times
		//mustn't be spent on them.
		gcInputTimesFile.Write(gszInputTimes.Text(), 1, gszInputTimes.Length());
		gszInputTimes.Clear();
	}
	guiInputTimesLines = 0;
}

/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "SegmentDisplayPins.h"


static const char* gaszSevenSegments[] = { "A", "B", "C", "D", "E", "F", "G", "DP" };
static const char* gaszFourteenSegments[] = { "A", "B", "C", "D", "E", "F", "G", "H", "J", "K", "L", "M", "N", "P", "DP" };


//////////////////////////////////////////////////////////////////////////
//
// The segments with the dot: 8 for seven segments and 15 for fourteen.
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplayPins::Init(size uiDigits, size uiSegments)
{
	size	i;
	size	j;

	PreInit();

	CPins::Init();
	mapcSegments.Init();
	mapcCommons.Init();
	muiSegments = uiSegments;
	for (i = 0; i < uiDigits; i++)
	{
		for (j = 0; j < uiSegments; j++)
		{
			mapcSegments.Add(AddPin(i, uiDigits, GetSegmentName(uiSegments, j)));
		}
		mapcCommons.Add(AddPin(i, uiDigits, SEGMENT_DISPLAY_PIN_COMMON));
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPort* CSegmentDisplayPins::AddPin(size uiDigit, size uiDigits, const char* szName)
{
	CPort*	pcPort;
	CChars	szPin;

	szPin.Init();
	CalculateGroupPortName(&szPin, uiDigit, uiDigits, szName, 0, 1);
	pcPort = NewMalloc<CPort>();
	pcPort->Init(PT_Input, szPin.Text(), this);
	szPin.Kill();
	return pcPort;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CSegmentDisplayPins::Class(void)
{
	CPins::Class();

	U_Unknown(CArrayPortPtr, mapcSegments);
	U_Unknown(CArrayPortPtr, mapcCommons);
	U_Size(muiSegments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplayPins::Free(void)
{
	mapcSegments.Kill();
	mapcCommons.Kill();
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A Kingbright display's names: I and O aren't used.
//
//////////////////////////////////////////////////////////////////////////
const char* CSegmentDisplayPins::GetSegmentName(size uiSegments, size uiSegment)
{
	return (uiSegments == sizeof(gaszSevenSegments) / sizeof(const char*)) ? gaszSevenSegments[uiSegment] : gaszFourteenSegments[uiSegment];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSegmentDisplayPins::NumDigits(void) const { return mapcCommons.NumElements(); }
size CSegmentDisplayPins::NumSegments(void) const { return muiSegments; }
CPort* CSegmentDisplayPins::GetSegment(size uiDigit, size uiSegment) { return mapcSegments.GetPtr(uiDigit * muiSegments + uiSegment); }
CPort* CSegmentDisplayPins::GetCommon(size uiDigit) { return mapcCommons.GetPtr(uiDigit); }


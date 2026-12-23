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
#include "BaseLib/Chars.h"
#include "StateXMLFields.h"
#include "KnownBits.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SKnownBits::Init(uint32 uiBits, uint32 uiUnknownBits)
{
	uiValue = uiBits & ~uiUnknownBits;
	uiUnknown = uiUnknownBits;
}


//////////////////////////////////////////////////////////////////////////
//
// The bits that aren't the same in both.
//
//////////////////////////////////////////////////////////////////////////
uint32 SKnownBits::GetChanges(const SKnownBits* psOther) const
{
	return (uiValue ^ psOther->uiValue) | (uiUnknown ^ psOther->uiUnknown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SKnownBits::WriteBit(CTimeline* pcTimeline, CLogicPort* pcPort, size uiBit) const
{
	if (((uiUnknown >> uiBit) & 1) != 0)
	{
		pcPort->WriteHalf(pcTimeline);
	}
	else
	{
		pcPort->WriteBool(pcTimeline, ((uiValue >> uiBit) & 1) != 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An attribute szName, and szName with "Unknown" after it if any aren't.
//
//////////////////////////////////////////////////////////////////////////
void SKnownBits::SaveXML(CXMLWriter* pcWriter, const char* szName) const
{
	CChars	szUnknown;

	pcWriter->Attribute(szName, (int64)uiValue);
	if (uiUnknown != 0)
	{
		szUnknown.Init(szName);
		szUnknown.Append("Unknown");
		pcWriter->Attribute(szUnknown.Text(), (int64)uiUnknown);
		szUnknown.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SKnownBits::LoadXML(CMarkupTag* pcTag, const char* szName, uint32 uiMask)
{
	CChars	szUnknown;
	int64	iValue;
	int64	iUnknown;
	bool	bLoaded;

	if (!LoadStateInt64(pcTag, szName, 0, uiMask, &iValue))
	{
		return false;
	}
	iUnknown = 0;
	szUnknown.Init(szName);
	szUnknown.Append("Unknown");
	bLoaded = !pcTag->GetInt64Attribute(szUnknown.Text(), &iUnknown) || LoadStateInt64(pcTag, szUnknown.Text(), 0, uiMask, &iUnknown);
	szUnknown.Kill();
	Init((uint32)iValue, (uint32)iUnknown);
	return bLoaded;
}


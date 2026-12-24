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
#include "StateXMLFields.h"
#include "ClockEdge.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockEdge::Init(void) { meLevel = CLV_None; }
void CClockEdge::InitLow(void) { meLevel = CLV_Low; }
bool CClockEdge::Rises(STraceValue sValue) { return Changes(sValue) && (meLevel == CLV_High); }
bool CClockEdge::Falls(STraceValue sValue) { return Changes(sValue) && (meLevel == CLV_Low); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the level is the other one from the last.  Neither high nor low
// leaves the last.
//
//////////////////////////////////////////////////////////////////////////
bool CClockEdge::Changes(STraceValue sValue)
{
	EClockLevel		eLast;

	if (!sValue.IsHigh() && !sValue.IsLow())
	{
		return false;
	}
	eLast = meLevel;
	meLevel = sValue.IsHigh() ? CLV_High : CLV_Low;
	return (eLast != CLV_None) && (eLast != meLevel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockEdge::IsHigh(void) const { return meLevel == CLV_High; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockEdge::SaveXML(CXMLWriter* pcWriter, const char* szName)
{
	pcWriter->Attribute(szName, (int64)meLevel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockEdge::LoadXML(CMarkupTag* pcTag, const char* szName)
{
	int64	iLevel;

	if (!LoadStateInt64(pcTag, szName, CLV_None, CLV_Count - 1, &iLevel))
	{
		return false;
	}
	meLevel = (EClockLevel)iLevel;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockEdge::LoadSavedXML(CMarkupTag* pcTag, const char* szName)
{
	if (!pcTag->GetAttribute(szName, NULL))
	{
		InitLow();
		return true;
	}
	return LoadXML(pcTag, szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockEdge::SaveNumberedXML(CXMLWriter* pcWriter, const char* szName, size uiNumber)
{
	CChars	szNumbered;

	szNumbered.Init(szName);
	szNumbered.Append((int32)uiNumber);
	SaveXML(pcWriter, szNumbered.Text());
	szNumbered.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a name with a number put after it and used, all it shares with the others.
bool CClockEdge::LoadSavedNumberedXML(CMarkupTag* pcTag, const char* szName, size uiNumber)
{
	CChars	szNumbered;
	bool	bLoaded;

	szNumbered.Init(szName);
	szNumbered.Append((int32)uiNumber);
	bLoaded = LoadSavedXML(pcTag, szNumbered.Text());
	szNumbered.Kill();
	return bLoaded;
}


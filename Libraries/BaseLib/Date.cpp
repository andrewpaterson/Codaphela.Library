/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "DateTime.h"
#include "Date.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDate::Init(void)
{
	Today();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDate::Init(int16 iYear, int8 iMonth, int8 iDay)
{
	miYear = iYear;
	miMonth = iMonth;
	miDay = iDay;
}


//////////////////////////////////////////////////////////////////////////
//
// The machine's local date.
//
//////////////////////////////////////////////////////////////////////////
void CDate::Today(void)
{
	CDateTime	cNow;

	cNow.Init();
	Init(cNow.mcDate.miYear, cNow.mcDate.miMonth, cNow.mcDate.miDay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDate::Equals(CDate* pcRight)
{
	return (miYear == pcRight->miYear) && (miMonth == pcRight->miMonth) && (miDay == pcRight->miDay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDate::After(CDate* pcRight)
{
	return pcRight->Before(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDate::Before(CDate* pcRight)
{
	if (miYear != pcRight->miYear)
	{
		return miYear < pcRight->miYear;
	}
	if (miMonth != pcRight->miMonth)
	{
		return miMonth < pcRight->miMonth;
	}
	return miDay < pcRight->miDay;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDate::Save(CFileWriter* pcFileWriter)
{
	return pcFileWriter->WriteInt16(miYear) && pcFileWriter->WriteInt8(miMonth) && pcFileWriter->WriteInt8(miDay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDate::Load(CFileReader* pcFileReader)
{
	return pcFileReader->ReadInt16(&miYear) && pcFileReader->ReadInt8(&miMonth) && pcFileReader->ReadInt8(&miDay);
}


/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "StandardLib/Objects.h"
#include "InputDataFormats.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDataFormats::Init(void)
{
	PreInit();
	maFormats.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDataFormats::Class(void)
{
	M_Embedded(maFormats);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDataFormats::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDataFormats::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDataFormats::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInputDataFormat* CInputDataFormats::Add(const char* szName)
{
	Ptr<CInputDataFormat>	pInputDataFormat;

	pInputDataFormat = OLMalloc<CInputDataFormat>(Lifetime(), szName);
	maFormats.Add(pInputDataFormat);
	return &pInputDataFormat;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInputDataFormat* CInputDataFormats::Add(void)
{
	Ptr<CInputDataFormat>	pInputDataFormat;

	pInputDataFormat = OLMalloc<CInputDataFormat>(Lifetime());
	maFormats.Add(pInputDataFormat);
	return &pInputDataFormat;
}


//////////////////////////////////////////////////////////////////////////
//
// The common format of the name.  Only the common formats, which are added
// before the others, are looked at.
//
//////////////////////////////////////////////////////////////////////////
CInputDataFormat* CInputDataFormats::Get(const char* szName)
{
	CInputDataFormat*	pcDataFormat;
	size				i;
	size				uiNumElements;

	uiNumElements = maFormats.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcDataFormat = &maFormats.Get(i);
		if (!pcDataFormat->IsCommon())
		{
			break;
		}
		if (pcDataFormat->IsCommonName(szName))
		{
			return pcDataFormat;
		}
	}
	return NULL;
}

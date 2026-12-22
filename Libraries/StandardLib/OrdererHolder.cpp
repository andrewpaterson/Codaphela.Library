/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ErrorTypes.h"
#include "ClassDefines.h"
#include "ObjectWriter.h"
#include "ObjectReader.h"
#include "OrdererHolder.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::Init(void)
{
	Init(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::Init(Ptr<CBaseObject> pObject)
{
	PreInit();
	mpObject = pObject;
	maszFulfilments.Init();
	maszRequirements.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::Free(void)
{
	maszRequirements.Kill();
	maszFulfilments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::Class(void)
{
	M_Pointer(mpObject);
	U_Unknown(CArrayChars, maszFulfilments);
	U_Unknown(CArrayChars, maszRequirements);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool COrdererHolder::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(maszFulfilments.Write(pcFile));
	return maszRequirements.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool COrdererHolder::Load(CObjectReader* pcFile)
{
	maszFulfilments.Init();
	maszRequirements.Init();
	ReturnOnFalse(maszFulfilments.Read(pcFile));
	return maszRequirements.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A name is only kept once.  The names are unmanaged, so a new one makes
// the holder dirty itself.
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::AddFulfilment(const char* szName)
{
	if (maszFulfilments.GetIndex(szName) == ARRAY_ELEMENT_NOT_FOUND)
	{
		maszFulfilments.Add(szName);
		SetDirty(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A name is only kept once.  The names are unmanaged, so a new one makes
// the holder dirty itself.
//
//////////////////////////////////////////////////////////////////////////
void COrdererHolder::AddRequirement(const char* szName)
{
	if (maszRequirements.GetIndex(szName) == ARRAY_ELEMENT_NOT_FOUND)
	{
		maszRequirements.Add(szName);
		SetDirty(true);
	}
}


Ptr<CBaseObject> COrdererHolder::GetObject(void) const { return mpObject; }
CArrayChars* COrdererHolder::GetFulfilments(void) { return &maszFulfilments; }
CArrayChars* COrdererHolder::GetRequirements(void) { return &maszRequirements; }


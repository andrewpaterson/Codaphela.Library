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
#include "BaseLib/Atomic.h"
#include "Unknowns.h"
#include "IndexUnknown.h"


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
void CIndexUnknown::_Init(void)
{
	muiFlags = 0;
	mcIndex._Init();
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
void CIndexUnknown::Init(bool bKillElements, bool bOverwriteExisting, EIndexKeyReverse eKeyReverse)
{
	muiFlags = 0;
	SetFlagShort(&muiFlags, INDEX_TREE_KILL_ELEMENT, bKillElements);
	SetFlagShort(&muiFlags, INDEX_TREE_NO_OVERWRITE, !bOverwriteExisting);
	mcIndex.Init(eKeyReverse);
	mcIndex.SetDataFreeCallback(this);
	mcIndex.SetDataIOCallback(this, this);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
void CIndexUnknown::Kill(void)
{
	mcIndex.Kill();
	muiFlags = 0;

	//Last: it frees this when this is in Unknowns.
	CUnknown::Kill();
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
void CIndexUnknown::ReInit(void)
{
	uint16	uiFlags;

	uiFlags = muiFlags;
	mcIndex.ReInit();
	muiFlags = uiFlags;

	//Does not call CUnknown::Kill, Init.
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Put(uint8* puiKey, size iKeySize, CUnknown* pcValue)
{
	void*		pvData;
	CUnknown*	pcOldValue;
	size		uiDataSize;

	if (mcIndex.Get(puiKey, iKeySize, &pcOldValue, &uiDataSize, sizeof(CUnknown*)))
	{
		if (!IsOverwriteExisting())
		{
			return false;
		}

		//The index frees the old value when it is replaced, so the value being put again mustn't be put.
		if (pcOldValue == pcValue)
		{
			return true;
		}
	}

	pvData = mcIndex.Put(puiKey, iKeySize, &pcValue, sizeof(CUnknown*));
	return pvData != NULL;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Put(const char* szKey, CUnknown* pcValue)
{
	return Put((uint8*)szKey, StrLen(szKey), pcValue);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
CUnknown** CIndexUnknown::PutNode(uint8* puiKey, size iKeySize)
{
	void* pvData;

	pvData = mcIndex.Put(puiKey, iKeySize, NULL, sizeof(CUnknown*));
	return (CUnknown**)pvData;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
CUnknown* CIndexUnknown::Get(uint8* puiKey, size iKeySize)
{
	size		uiDataSize;
	CUnknown*	pcUnknown;
	bool		bFound;

	bFound = mcIndex.Get(puiKey, iKeySize, &pcUnknown, &uiDataSize, sizeof(CUnknown*));
	if (bFound)
	{
		return pcUnknown;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
CUnknown* CIndexUnknown::Get(const char* szKey)
{
	size	uiLength;

	uiLength = StrLen(szKey);
	return Get((uint8*)szKey, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Remove(const char* szKey)
{
	size	uiLength;

	uiLength = StrLen(szKey);
	return Remove((uint8*)szKey, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Remove(uint8* puiKey, size iKeySize)
{
	return mcIndex.Remove(puiKey, iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::Remove(CUnknown* pcData)
{
	SIndexTreeMemoryIterator	sIter;
	CUnknown*					pcUnknown;
	CUnknown*					pcUnknownNext;
	bool						bExists;
	uint8						auiKey1[MAX_KEY_SIZE];
	uint8						auiKey2[MAX_KEY_SIZE];
	uint8*						puiKey;
	uint8*						puiKeyNext;
	uint8*						puiKeySwap;
	size						uiKeySize;
	size						uiKeySizeNext;
	bool						bResult;
	size						uiCount;

	uiCount = 0;
	puiKey = auiKey1;
	puiKeyNext = auiKey2;
	bExists = StartIteration(&sIter, puiKey, &uiKeySize, MAX_KEY_SIZE, &pcUnknown);
	while (bExists)
	{
		//Iterate must be called before the node is removed.  The next key is needed as well as the next value.
		bExists = Iterate(&sIter, puiKeyNext, &uiKeySizeNext, MAX_KEY_SIZE, &pcUnknownNext);
		if (pcUnknown == pcData)
		{
			bResult = Remove(puiKey, uiKeySize);
			if (!bResult)
			{
				sIter.Kill();
				gcLogger.Error2(__METHOD__, " Could not remove a key found holding the value.", NULL);
				return uiCount;
			}
			uiCount++;
		}
		pcUnknown = pcUnknownNext;
		uiKeySize = uiKeySizeNext;
		puiKeySwap = puiKey;
		puiKey = puiKeyNext;
		puiKeyNext = puiKeySwap;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::NumElements(void) const
{
	return mcIndex.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::NonNullElements(void)
{
	return mcIndex.NonNullElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::WriteIndexUnknownHeader(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(pcFileWriter->WriteInt16(muiFlags));
	return mcIndex.WriteIndexTreeHeader(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::ReadIndexUnknownHeader(CFileReader* pcFileReader)
{
	//The tree reads and frees its data itself, as CIndexTreeMemory::ReadIndexTreeHeader(pcFileReader) has it.
	return ReadIndexUnknownHeader(pcFileReader, &mcIndex, &mcIndex, NULL);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::ReadIndexUnknownHeader(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree)
{
	if (!pcFileReader->ReadInt16(&muiFlags))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return mcIndex.ReadIndexTreeHeader(pcFileReader, pcDataIO, pcDataSize, pcDataFree);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Save(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(WriteIndexUnknownHeader(pcFileWriter));
	return mcIndex.WriteElements(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Load(CFileReader* pcFileReader)
{
	size	iCount;

	iCount = ReadIndexUnknownHeader(pcFileReader, this, this, this);
	if (iCount == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	return mcIndex.ReadElements(pcFileReader, iCount);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::IsKillElements(void) const
{
	return FixBool(muiFlags & INDEX_TREE_KILL_ELEMENT);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::IsOverwriteExisting(void) const
{
	return !(muiFlags & INDEX_TREE_NO_OVERWRITE);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::IsEmpty(void) const
{
	return NumElements() == 0;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::IsNotEmpty(void) const
{
	return NumElements() != 0;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, CUnknown** ppcData)
{
	return mcIndex.StartIteration(psIterator, puiKey, piKeySize, iMaxKeySize, ppcData, NULL, sizeof(CUnknown*));
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, CUnknown** ppcData)
{
	return mcIndex.Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, ppcData, NULL, sizeof(CUnknown*));
}


//////////////////////////////////////////////////////////////////////////
//
// The value an unsafe iteration step found (if bExists; NULL if not) into
// *ppcData, when ppcData isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
static bool IndexUnknownValue(bool bExists, CUnknown** ppcValue, CUnknown** ppcData)
{
	//Read whole: a load on another thread may be rewriting it (IndexTreeCopyData).
	SafeAssign(ppcData, bExists ? (CUnknown*)AtomicLoadPointer((void**)ppcValue) : NULL);
	return bExists;
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, CUnknown** ppcData)
{
	CUnknown**	ppcValue;
	bool		bExists;

	bExists = mcIndex.StartIteration(psIterator, puiKey, piKeySize, iMaxKeySize, (void**)&ppcValue, NULL);
	return IndexUnknownValue(bExists, ppcValue, ppcData);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, CUnknown** ppcData)
{
	CUnknown**	ppcValue;
	bool		bExists;

	bExists = mcIndex.Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, (void**)&ppcValue, NULL);
	return IndexUnknownValue(bExists, ppcValue, ppcData);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, CUnknown** ppcData)
{
	CUnknown**	ppcValue;
	bool		bExists;

	bExists = mcIndex.StartIteration(psIterator, (void**)&ppcValue, NULL);
	return IndexUnknownValue(bExists, ppcValue, ppcData);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, CUnknown** ppcData)
{
	CUnknown**	ppcValue;
	bool		bExists;

	bExists = mcIndex.Iterate(psIterator, (void**)&ppcValue, NULL);
	return IndexUnknownValue(bExists, ppcValue, ppcData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexUnknown::FreeData(void* pvData)
{
	CUnknown**	ppcValue;

	if (muiFlags & INDEX_TREE_KILL_ELEMENT)
	{
		ppcValue = (CUnknown**)pvData;
		if (ppcValue && *ppcValue)
		{
			(*ppcValue)->Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::WriteData(CFileWriter* pcFileWriter, void* pvData)
{
	SIndexIOElement*	psElement;

	psElement = (SIndexIOElement*)pvData;
	return gcUnknowns.SaveUnknown(pcFileWriter, *((CUnknown**)psElement->pvData));
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
bool CIndexUnknown::ReadData(CFileReader* pcFileReader, void* pvData)
{
	SIndexIOElement*	psElement;
	CUnknown**			ppcUnknownValue;

	psElement = (SIndexIOElement*)pvData;
	ppcUnknownValue = (CUnknown**)mcIndex.Put((uint8*)psElement->pvData, psElement->iKeySize, NULL, psElement->iValueSize);
	if (!ppcUnknownValue)
	{
		return false;
	}

	*ppcUnknownValue = NULL;
	return gcUnknowns.LoadUnknown(pcFileReader, ppcUnknownValue);
}


//////////////////////////////////////////////////////////////////////////
//                                                                      //
//                                                                      //
//////////////////////////////////////////////////////////////////////////
size CIndexUnknown::AdjustDataSize(void* pvValue, size iValueSize)
{
	return iValueSize;
}


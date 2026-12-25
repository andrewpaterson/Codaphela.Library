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
#include "BaseLib/DataCompare.h"
#include "BaseLib/MapHelper.h"
#include "Unknowns.h"
#include "MapUnknownUnknown.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::_Init(void)
{
	CMapCommonUnknown::_Init();
	mcMap._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Init(bool bKillElements, bool bOverwriteExisting)
{
	Init(bKillElements, bOverwriteExisting, &ComparePtrPtr);
}


//////////////////////////////////////////////////////////////////////////
//
// Keys ordered by fKeyCompare (given pointers to two keys) rather than by
// address.
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Init(bool bKillElements, bool bOverwriteExisting, DataCompare fKeyCompare)
{
	CMapCommonUnknown::Init(bKillElements, bOverwriteExisting);
	mcMap.Init(&gcSystemAllocator, fKeyCompare);
	mcMap.SetDataFreeCallback(this);
	mcMap.SetDataIOCallback(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Kill(void)
{
	mcMap.Kill();
	CMapCommonUnknown::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::ReInit(void)
{
	mcMap.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Save(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(WriteMapUnknownHeader(pcFileWriter));
	return mcMap.WriteMapBlockElements(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Load(CFileReader* pcFileReader)
{
	bool	bResult;
	size	uiNumElements;

	ReturnOnFalse(ReadMapUnknownHeader(pcFileReader, &uiNumElements));
	bResult = mcMap.ReadMapBlockElements(pcFileReader, uiNumElements, MAP_POINTER_SIZE, MAP_POINTER_SIZE);
	if (bResult)
	{
		mcMap.Sort();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::WriteMapUnknownHeader(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(pcFileWriter->WriteInt16(muiFlags));
	return mcMap.WriteMapBlockHeader(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::ReadMapUnknownHeader(CFileReader* pcFileReader, size* puiNumElements)
{
	return ReadMapUnknownHeader(pcFileReader, &ComparePtrPtr, puiNumElements);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys to be ordered by fKeyCompare, as Init's.  The map is empty after
// it, whatever number of elements the file says it has.
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::ReadMapUnknownHeader(CFileReader* pcFileReader, DataCompare fKeyCompare, size* puiNumElements)
{
	ReturnOnFalse(pcFileReader->ReadInt16(&muiFlags));
	return mcMap.ReadMapBlockHeader(pcFileReader, fKeyCompare, this, this, puiNumElements);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Put(CUnknown* pcKey, CUnknown* pcValue)
{
	SMNode*		psNode;
	CUnknown**	ppcValue;

	if (!pcKey)
	{
		return false;
	}

	psNode = GetNode(pcKey);
	if (psNode)
	{
		if (!IsOverwriteExisting())
		{
			return false;
		}

		//Replace the value in place.  Removing the node and adding a new one would kill the key too when the map kills its elements.
		ppcValue = (CUnknown**)mcMap.GetValue(psNode);
		ReplaceValue(ppcValue, pcKey, pcValue);
		return true;
	}

	return mcMap.Put(pcKey, pcValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CMapUnknownUnknown::Get(CUnknown* pcKey)
{
	CUnknown* pcValue;

	pcValue = (CUnknown*)mcMap.Get(pcKey);
	return pcValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMNode* CMapUnknownUnknown::GetNode(CUnknown* pcKey)
{
	return mcMap.GetNode(&pcKey, sizeof(CUnknown*));
}


//////////////////////////////////////////////////////////////////////////
//
// The key the map has that sorts with pcKey: pcKey if it is in the map, or
// one its order can't tell from pcKey (keys ordered by object index: a
// hollow and the object loaded for it), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CUnknown* CMapUnknownUnknown::GetKey(CUnknown* pcKey)
{
	SMNode*		psNode;

	psNode = GetNode(pcKey);
	if (psNode == NULL)
	{
		return NULL;
	}
	return *((CUnknown**)mcMap.GetKey(psNode));
}


//////////////////////////////////////////////////////////////////////////
//
// True for a key whose value is NULL too.
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Contains(CUnknown* pcKey)
{
	return GetNode(pcKey) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapUnknownUnknown::NumElements(void)
{
	return mcMap.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapUnknownUnknown::GetSortedSize(void) const
{
	return mcMap.GetSortedSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapUnknownUnknown::GetHoldingSize(void)
{
	return mcMap.GetHoldingSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapUnknownUnknown::NonNullElements(void)
{
	SMapIterator	sIter;
	CUnknown*		pcKey;
	CUnknown*		pcValue;
	size			uiCount;
	bool			bExists;

	uiCount = 0;
	bExists = StartIteration(&sIter, &pcKey, &pcValue);
	while (bExists)
	{
		if (pcValue)
		{
			uiCount++;
		}
		bExists = Iterate(&sIter, &pcKey, &pcValue);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Remove(CUnknown* pcKey)
{
	return mcMap.Remove(pcKey);
}


//////////////////////////////////////////////////////////////////////////
//
// The key an iteration is at becomes pcNewKey.  The map is then out of
// key order: the caller sorts it (Sort) before it is searched again.  The
// key replaced is killed if the map kills its elements, unless it is
// still in the map (the new key, or the value).
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::SetKey(SMapIterator* psIter, CUnknown* pcNewKey)
{
	SetNodeKey(mcMap.GetNode(psIter), pcNewKey);
}


//////////////////////////////////////////////////////////////////////////
//
// pcKey's entry is put under pcNewKey where it is, for a key that sorts
// as pcKey does (a hollow's loaded object, keys ordered by object index).
// False if pcKey itself isn't a key.
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::ReplaceKey(CUnknown* pcKey, CUnknown* pcNewKey)
{
	if (GetKey(pcKey) != pcKey)
	{
		return false;
	}
	SetNodeKey(GetNode(pcKey), pcNewKey);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Written whole: a load may be rewriting a key that another thread reads.
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::SetNodeKey(SMNode* psNode, CUnknown* pcNewKey)
{
	void*		pvValue;
	void*		pvKey;
	CUnknown*	pcOldKey;

	mcMap.RemapKeyAndData(psNode, &pvKey, &pvValue);
	pcOldKey = *(CUnknown**)pvKey;
	AtomicStorePointer((void**)pvKey, pcNewKey);
	if (IsKillElements() && pcOldKey && (pcOldKey != pcNewKey) && (pcOldKey != *(CUnknown**)pvValue))
	{
		pcOldKey->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::SetValue(SMapIterator* psIter, CUnknown* pcNewValue)
{
	SMNode*		psNode;
	void*		pvValue;
	void*		pvKey;

	psNode = mcMap.GetNode(psIter);
	mcMap.RemapKeyAndData(psNode, &pvKey, &pvValue);
	ReplaceValue((CUnknown**)pvValue, *(CUnknown**)pvKey, pcNewValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The value *ppcValue (under pcKey) becomes pcValue.  The one replaced is
// killed if the map kills its elements, unless it is still in the map
// (the new value, or the key itself).
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::ReplaceValue(CUnknown** ppcValue, CUnknown* pcKey, CUnknown* pcValue)
{
	CUnknown*	pcOldValue;

	pcOldValue = *ppcValue;
	AtomicStorePointer((void**)ppcValue, pcValue);
	if (IsKillElements() && pcOldValue && (pcOldValue != pcValue) && (pcOldValue != pcKey))
	{
		pcOldValue->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::StartIteration(SMapIterator* psIterator, CUnknown** ppcKey, CUnknown** ppcValue)
{
	return mcMap.StartIteration(psIterator, (void**)ppcKey, (void**)ppcValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::Iterate(SMapIterator* psIterator, CUnknown** ppcKey, CUnknown** ppcValue)
{
	return mcMap.Iterate(psIterator, (void**)ppcKey, (void**)ppcValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::FreeData(void* pvData)
{
	CUnknown*	pcKey;
	CUnknown*	pcValue;
	SMNode*		psNode;

	psNode = (SMNode*)pvData;
	if (muiFlags & MAP_COMMON_KILL_ELEMENT)
	{
		pcKey = *((CUnknown**)mcMap.GetKey(psNode));
		pcValue = *((CUnknown**)mcMap.GetValue(psNode));
		if (pcValue)
		{
			pcValue->Kill();
		}
		pcKey->Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::WriteData(CFileWriter* pcFile, void* pvData)
{
	CUnknown*	pcUnknownKey;
	void*		pvValue;
	void*		pvKey;
	SMNode*		psNode;

	psNode = (SMNode*)pvData;
	mcMap.RemapKeyAndData(psNode, &pvKey, &pvValue);

	//A key is never NULL so it has no NULL flag.
	pcUnknownKey = *((CUnknown**)pvKey);
	ReturnOnFalse(pcUnknownKey->SaveHeader(pcFile));
	ReturnOnFalse(pcUnknownKey->Save(pcFile));
	return gcUnknowns.SaveUnknown(pcFile, *((CUnknown**)pvValue));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::ReadData(CFileReader* pcFile, void* pvData)
{
	CUnknown*	pcUnknownKey;
	void*		pvValue;
	void*		pvKey;
	SMNode*		psNode;

	psNode = (SMNode*)pvData;
	mcMap.RemapKeyAndData(psNode, &pvKey, &pvValue);

	pcUnknownKey = gcUnknowns.AddFromHeader(pcFile);
	if (!pcUnknownKey)
	{
		return false;
	}
	if (!pcUnknownKey->Load(pcFile) || !gcUnknowns.LoadUnknown(pcFile, (CUnknown**)pvValue))
	{
		//The map never holds it: a node that can't be read is freed without being looked at.
		pcUnknownKey->Kill();
		return false;
	}
	*((CUnknown**)pvKey) = pcUnknownKey;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Pack(void)
{
	mcMap.Pack();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMapUnknownUnknown::Sort(void)
{
	return mcMap.Sort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMapUnknownUnknown::IsSorted(void)
{
	return mcMap.IsSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMapPtrPtr* CMapUnknownUnknown::GetPointerMap(void)
{
	return &mcMap;
}


//////////////////////////////////////////////////////////////////////////
//
// A key or a value as Print shows it: its class and what it prints, or
// NULL (a map may hold NULL values).
//
//////////////////////////////////////////////////////////////////////////
static void PrintUnknown(CChars* psz, CUnknown* pcUnknown)
{
	if (pcUnknown == NULL)
	{
		psz->Append("NULL");
		return;
	}

	psz->Append(pcUnknown->ClassName());
	psz->Append(":[");
	pcUnknown->Print(psz);
	psz->Append("]");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Print(CChars* psz)
{
	SMapIterator	sIter;
	CUnknown*		pcKey;
	CUnknown*		pcValue;
	bool			bResult;
	size			ui;
	CChars			szNumber;

	ui = 0;
	bResult = StartIteration(&sIter, &pcKey, &pcValue);
	while (bResult)
	{
		szNumber.Init();
		szNumber.Append(ui);
		szNumber.RightAlign(' ', 5);
		psz->Append(szNumber);
		szNumber.Kill();
		psz->Append(" ");
		PrintUnknown(psz, pcKey);
		psz->Append(" -> ");
		PrintUnknown(psz, pcValue);
		psz->AppendNewLine();
		bResult = Iterate(&sIter, &pcKey, &pcValue);
		ui++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapUnknownUnknown::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}


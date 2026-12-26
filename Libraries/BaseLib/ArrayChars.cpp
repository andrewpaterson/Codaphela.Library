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
#include "SystemAllocator.h"
#include "ArrayChars.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::_Init(void)
{
	mcArray._Init();
	mbFaked = false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Init(void)
{
	mcArray.Init();
	mbFaked = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The array and the strings added to it are allocated by pcMalloc (an arena
// or a grow only mallocator, for an array of short lived strings).
//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Init(CMallocator* pcMalloc)
{
	if ((pcMalloc == NULL) || (pcMalloc == &gcSystemAllocator))
	{
		//The system allocator's strings are made as Init(void)'s are.
		Init();
		return;
	}
	mcArray.Init(pcMalloc);
	mbFaked = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The mallocator the strings are allocated by when it isn't the system
// allocator (Init(CMallocator*)), else NULL: each string allocates as
// Init(void)'s do.
//
//////////////////////////////////////////////////////////////////////////
CMallocator* CArrayChars::StringMallocator(void)
{
	if (mbFaked || mcArray.IsMalloc(&gcSystemAllocator))
	{
		return NULL;
	}
	return mcArray.GetMallocator();
}


//////////////////////////////////////////////////////////////////////////
//
// pszChars made a copy of szText's first uiLength characters, allocated by
// the array's mallocator.
//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::InitChars(CChars* pszChars, const char* szText, size uiLength)
{
	pszChars->Init(mcArray.GetMallocator());
	if (uiLength != 0)
	{
		pszChars->AppendSubString(szText, uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Init(const char* szFirst, ...)
{
	va_list		vaMarker;

	Init();

	va_start(vaMarker, szFirst);
	AddArguments(szFirst, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Init(CArrayChars* pasz)
{
	size		i;
	CChars*		psz;
	size		uiChars;

	Init();

	uiChars = pasz->NumElements();
	for (i = 0; i < uiChars; i++)
	{
		psz = pasz->Get(i);
		Add(psz);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Fake(void)
{
	mcArray.Init();
	mbFaked = true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Kill(void)
{
	size		i;
	CChars*		pcChars;
	size		uiElements;

	if (!mbFaked)
	{
		uiElements = mcArray.NumElements();
		for (i = 0; i < uiElements; i++)
		{
			pcChars = mcArray.Get(i);
			pcChars->Kill();
		}
	}
	mcArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::ReInit(void)
{
	CMallocator*	pcMalloc;

	pcMalloc = StringMallocator();
	Kill();
	if (pcMalloc)
	{
		Init(pcMalloc);
	}
	else
	{
		Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Add(CChars cChars)
{
	CChars*		pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		InitChars(pcChars2, cChars.Text(), cChars.Length());
	}
	else if (!mbFaked)
	{
		pcChars2->Init(cChars);
	}
	else
	{
		pcChars2->Fake(cChars.Text());
	}
	return KeepAdded(pcChars2, cChars.Empty());
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Add(CChars* pcChars)
{
	CChars* pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		InitChars(pcChars2, pcChars->Text(), pcChars->Length());
	}
	else if (!mbFaked)
	{
		pcChars2->Init(pcChars);
	}
	else
	{
		pcChars2->Fake(pcChars->Text());
	}
	return KeepAdded(pcChars2, pcChars->Empty());
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Add(const char* szString)
{
	CChars* pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		InitChars(pcChars2, szString, szString ? (size)strlen(szString) : 0);
	}
	else if (!mbFaked)
	{
		pcChars2->Init(szString);
	}
	else
	{
		pcChars2->Fake(szString);
	}
	return KeepAdded(pcChars2, StrEmpty(szString));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::AddLength(size uiLength)
{
	CChars* pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		pcChars2->InitLength(StringMallocator(), uiLength);
	}
	else if (!mbFaked)
	{
		pcChars2->InitLength(uiLength);
	}
	else
	{
		pcChars2->Fake(NULL);
	}
	return KeepAdded(pcChars2, (uiLength == 0) || mbFaked);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Add(const char* szString, size iStartInclusive, size iEndExclusive)
{
	CChars*		pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		InitChars(pcChars2, &szString[iStartInclusive], (iEndExclusive > iStartInclusive) ? iEndExclusive - iStartInclusive : 0);
	}
	else if (!mbFaked)
	{
		pcChars2->Init(szString, iStartInclusive, iEndExclusive);
	}
	else
	{
		pcChars2->Fake(szString, iStartInclusive, iEndExclusive);
	}
	return KeepAdded(pcChars2, iEndExclusive <= iStartInclusive);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Add(const char* szText, char* szLastCharInclusive)
{
	CChars*		pcChars2;

	pcChars2 = mcArray.Add();
	if (pcChars2 == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		InitChars(pcChars2, szText, (size)(szLastCharInclusive - szText)+1);
	}
	else if (!mbFaked)
	{
		pcChars2->Init(szText, 0, (size)(szLastCharInclusive - szText)+1);
	}
	else
	{
		pcChars2->Fake(szText, 0, (size)(szLastCharInclusive - szText)+1);
	}
	return KeepAdded(pcChars2, szLastCharInclusive < szText);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::AddList(const char* sz, ...)
{
	va_list		vaMarker;

	va_start(vaMarker, sz);
	AddArguments(sz, vaMarker);
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::AddArguments(const char* sz, va_list vaMarker)
{
	while (sz != NULL)
	{
		Add(sz);
		sz = va_arg(vaMarker, char*);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::AddIfUnique(const char* szString)
{
	size	uiIndex;

	if (mbFaked)
	{
		return NULL;
	}

	uiIndex = GetIndex(szString);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		return mcArray.Get(uiIndex);
	}
	return Add(szString);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::AddIfUnique(CChars cChars)
{
	size	uiIndex;

	if (mbFaked)
	{
		return NULL;
	}

	uiIndex = GetIndex(&cChars);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		return mcArray.Get(uiIndex);
	}
	return Add(&cChars);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::InsertIntoSorted(char* szText, char* szLastCharInclusive)
{
	CChars*		pcChars2;
	CChars		szTemp;
	char		c;
	bool		bResult;
	lsize		iIndex;

	if (mbFaked)
	{
		return NULL;
	}

	c = szLastCharInclusive[1];
	szLastCharInclusive[1] = 0;
	szTemp.Fake(szText);

	bResult = mcArray.FindInSorted(&szTemp, CompareChars, &iIndex);
	if (bResult)
	{
		szLastCharInclusive[1] = c;
		return mcArray.Get(iIndex);
	}
	else
	{
		szLastCharInclusive[1] = c;
		pcChars2 = mcArray.InsertAt(iIndex);
		if (pcChars2 == NULL)
		{
			return NULL;
		}
		if (StringMallocator())
		{
			InitChars(pcChars2, szText, (size)(szLastCharInclusive - szText)+1);
		}
		else
		{
			pcChars2->Init(szText, 0, (size)(szLastCharInclusive - szText)+1);
		}
		return KeepInserted(iIndex, (size)(szLastCharInclusive - szText)+1);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::InsertIntoSorted(CChars* psz)
{
	CChars*		pcChars2;
	bool		bResult;
	lsize		iIndex;

	if (mbFaked)
	{
		return NULL;
	}

	bResult = mcArray.FindInSorted(psz, CompareChars, &iIndex);
	if (bResult)
	{
		return mcArray.Get(iIndex);
	}
	else
	{
		pcChars2 = mcArray.InsertAt(iIndex);
		if (pcChars2 == NULL)
		{
			return NULL;
		}
		if (StringMallocator())
		{
			InitChars(pcChars2, psz->Text(), psz->Length());
		}
		else
		{
			pcChars2->Init(psz);
		}
		return KeepInserted(iIndex, psz->Length());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The string Add has just put at the end.  One that is empty and shouldn't be, as
// there was no memory for its text, is taken out again.
//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::KeepAdded(CChars* pcChars, bool bEmpty)
{
	if (pcChars->Empty() && !bEmpty)
	{
		RemoveTail();
		return NULL;
	}
	return pcChars;
}


//////////////////////////////////////////////////////////////////////////
//
// The string inserted at iIndex, taken out again if there was no memory for
// its uiLength characters: an empty one there would be out of order.
//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::KeepInserted(lsize iIndex, size uiLength)
{
	CChars*	pcChars;

	pcChars = mcArray.Get(iIndex);
	if (pcChars->Length() != uiLength)
	{
		pcChars->Kill();
		mcArray.RemoveAt(iIndex);
		return NULL;
	}
	return pcChars;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars*	CArrayChars::Add(void)
{
	CChars*		pcChars;

	pcChars = mcArray.Add();
	if (pcChars == NULL)
	{
		return NULL;
	}
	if (StringMallocator())
	{
		pcChars->Init(StringMallocator());
	}
	else if (!mbFaked)
	{
		pcChars->Init();
	}
	else
	{
		pcChars->Fake(NULL);
	}
	return pcChars;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Remove(CChars* pcChars)
{
	Remove(pcChars->Text());
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Remove(const char* szString)
{
	size		i;
	CChars*		pcChars2;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		pcChars2 = mcArray.Get(i);
		if (pcChars2->Equals(szString))
		{
			Remove(i);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Remove(size iIndex)
{
	CChars*		pcChars;

	pcChars = mcArray.SafeGet(iIndex);
	if (pcChars)
	{
		pcChars->Kill();
		mcArray.RemoveAt(iIndex, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Get(size iIndex)
{
	return mcArray.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CChars* CArrayChars::Tail(void)
{
	if (NumElements() != 0)
	{
		return Get(NumElements() - 1);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CArrayChars::GetText(size iIndex)
{
	CChars*		pcChars;

	pcChars = mcArray.SafeGet(iIndex);
	if (pcChars)
	{
		return pcChars->Text();
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::NumElements(void) const
{
	return mcArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetIndex(const char* szStart)
{
	size		i;
	CChars*		psz;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		psz = mcArray.Get(i);
		if (psz->Equals(szStart))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
// The first text from uiStart that is szText, whatever its case (a		//
// file's name on Windows); ARRAY_ELEMENT_NOT_FOUND if none is.			//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetIndexIgnoreCase(const char* szText, size uiStart)
{
	size	i;
	size	uiElements;

	uiElements = mcArray.NumElements();
	for (i = uiStart; i < uiElements; i++)
	{
		if (mcArray.Get(i)->EqualsIgnoreCase(szText))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetIndex(CChars* psz)
{
	size		i;
	CChars*		pszOther;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		pszOther = mcArray.Get(i);
		if (pszOther->Equals(psz))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetSubStringIndex(const char* szStart)
{
	size		i;
	CChars*		psz;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		psz = mcArray.Get(i);
		if (psz->Contains(szStart))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetIndex(const char* szStart, size iLen)
{
	size		i;
	CChars*		psz;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		psz = mcArray.Get(i);
		if (psz->Equals(szStart, iLen))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::FindInSorted(const char* szString, bool bCaseSensitive)
{
	CChars	szFake;

	szFake.Fake(szString);
	return FindInSorted(&szFake, bCaseSensitive);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::FindInSorted(CChars* pszString, bool bCaseSensitive)
{
	DataCompare		fCompare;
	lsize			iIndex;
	bool			bResult;

	if (bCaseSensitive)
	{
		fCompare = CompareChars;
	}
	else
	{
		fCompare = CompareCharsIgnoreCase;
	}
	bResult = mcArray.FindInSorted(pszString, fCompare, &iIndex);
	if (!bResult)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	else
	{
		return (size)iIndex;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Copy(CArrayChars* pcSource)
{
	size		i;
	CChars*		psz;
	size		uiSourceElements;

	uiSourceElements = pcSource->NumElements();
	for (i = 0; i < uiSourceElements; i++)
	{
		psz = pcSource->Get(i);
		Add(*psz);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::Equals(CArrayChars* pcOther)
{
	size		i;
	CChars*		pszThis;
	CChars*		pszOther;
	size		uiElements;

	if (mcArray.NumElements() != pcOther->mcArray.NumElements())
	{
		return false;
	}

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		pszThis = Get(i);
		pszOther = pcOther->Get(i);
		if (!pszThis->Equals(*pszOther))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::Contains(const char* szText)
{
	return GetIndex(szText) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::Contains(CChars* psz)
{
	return GetIndex(psz) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::ContainsIgnoreCase(const char* szText)
{
	return GetIndexIgnoreCase(szText) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::ContainsSubString(const char* szText)
{
	size	iIndex;

	iIndex = GetSubStringIndex(szText);
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::QuickSort(bool bCaseSensitive)
{
	if (bCaseSensitive)
	{
		mcArray.QuickSort(&CompareChars);
	}
	else
	{
		mcArray.QuickSort(&CompareCharsIgnoreCase);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::BubbleSort(bool bCaseSensitive)
{
	if (bCaseSensitive)
	{
		mcArray.BubbleSort(&CompareChars);
	}
	else
	{
		mcArray.BubbleSort(&CompareCharsIgnoreCase);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Shuffle(CRandom* pcRandom)
{
	mcArray.Shuffle(pcRandom);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Finalise(void)
{
	mcArray.Finalise();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Print(CChars* pszDest)
{
	size		i;
	CChars*		psz;
	size		uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		psz = mcArray.Get(i);
		pszDest->Append(psz);
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The texts appended to pszDest with szSeparator between them, and
// szLastSeparator, if it is given, before the last instead: Join(&sz,
// ", ", " and ") is "a, b and c" (GetListSeparator, item by item).
//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Join(CChars* pszDest, const char* szSeparator, const char* szLastSeparator)
{
	size	i;
	size	uiElements;

	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		if (i > 0)
		{
			pszDest->Append(((i + 1 == uiElements) && (szLastSeparator != NULL)) ? szLastSeparator : szSeparator);
		}
		pszDest->Append(mcArray.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayChars::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::Split(const char* szString, char cSplitter)
{
	CChars	szTemp;

	if (StrEmpty(szString))
	{
		return false;
	}

	//A faked list's strings point into szString itself, so nothing is copied.
	szTemp.Fake(szString);
	szTemp.Split(this, cSplitter);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CArrayChars::GetLongestChars(void)
{
	size		i;
	CChars*		psz;
	size		uiElements;
	size		uiLength;
	size		uiLongest;

	uiLongest = 0;
	uiElements = mcArray.NumElements();
	for (i = 0; i < uiElements; i++)
	{
		psz = mcArray.Get(i);
		uiLength = psz->Length();
		if (uiLongest < uiLength)
		{
			uiLongest = uiLength;
		}
	}

	return uiLongest;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char CArrayChars::GetCharAt(size x, size y)
{
	CChars*	psz;
	char	c;

	psz = mcArray.SafeGet(y);
	if (psz)
	{
		c = psz->GetChar(x);
		return c;
	}
	return '\0';
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::RemoveTail(void)
{
	if (NumElements() != 0)
	{
		Remove(NumElements() - 1);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
// Writes how many strings it holds, then each by CChars::WriteString.	//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: an array's loop of WriteSize and each element's write, as WriteRecords's is; a CChars is written by WriteString, not Write.
bool CArrayChars::Write(CFileWriter* pcFile)
{
	size	i;
	size	uiNumElements;

	uiNumElements = NumElements();
	ReturnOnFalse(pcFile->WriteSize(uiNumElements));
	for (i = 0; i < uiNumElements; i++)
	{
		ReturnOnFalse(Get(i)->WriteString(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
// Adds the strings Write wrote to an initialised array; false if one	//
// doesn't read, the strings read before it kept.						//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayChars::Read(CFileReader* pcFile)
{
	size					uiNumElements;
	size					i;
	CChars					szString;
	CLifeInit<CMallocator>	cMalloc;

	ReturnOnFalse(pcFile->ReadSize(&uiNumElements));
	for (i = 0; i < uiNumElements; i++)
	{
		if (!szString.ReadString(pcFile, &cMalloc))
		{
			return false;
		}
		//The string added is a copy in the array's mallocator, so the one read ends here with its own.
		Add(&szString);
		szString.Kill();
		cMalloc.Kill();
	}
	return true;
}


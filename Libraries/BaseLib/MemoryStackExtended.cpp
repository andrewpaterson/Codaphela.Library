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
#include <string.h>
#include "MemoryStackExtended.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Init(lsize iChunkSize)
{
	mcStacks.Init();
	mcSpares.Init();
	muiElements = 0;
	muiChunkSize = iChunkSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Clear(void)
{
	size			i;
	CMemoryStack*	pcStack;
	CMemoryStack	cStack;
	size			uiNumElements;

	uiNumElements = mcStacks.NumElements();
	if (uiNumElements != 0)
	{
		for (i = 1; i < uiNumElements; i++)
		{
			pcStack = mcStacks.Get(i);
			pcStack->Kill();
		}

		pcStack = mcStacks.Get(0);
		memcpy(&cStack, pcStack, sizeof(CMemoryStack));
		mcStacks.Kill();
		mcStacks.Init();
		cStack.Clear();
		mcStacks.Add(&cStack);
	}
	muiElements = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Kill(void)
{
	size			i;
	CMemoryStack*	pcStack;
	size			uiNumElements;

	uiNumElements = mcStacks.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcStacks.Get(i);
		pcStack->Kill();
	}
	mcStacks.Kill();

	uiNumElements = mcSpares.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcSpares.Get(i);
		pcStack->Kill();
	}
	mcSpares.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everything added is given back, as Clear, but up to uiMaxKept bytes of
// the chunks are kept (as spares) for the Adds after, not freed.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Recycle(lsize uiMaxKept)
{
	size			i;
	CMemoryStack*	pcStack;
	size			uiNumElements;
	lsize			uiKept;

	uiKept = 0;
	uiNumElements = mcSpares.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		uiKept += mcSpares.Get(i)->GetTotalMemory();
	}

	uiNumElements = mcStacks.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcStacks.Get(i);
		if ((pcStack->GetData() != NULL) && (pcStack->GetTotalMemory() == muiChunkSize) && (uiKept + muiChunkSize <= uiMaxKept) && (mcSpares.Add(pcStack) != NULL))
		{
			mcSpares.Tail()->Clear();
			uiKept += muiChunkSize;
		}
		else
		{
			pcStack->Kill();
		}
	}
	mcStacks.ReInit();
	muiElements = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A new chunk of muiChunkSize: a spare if there is one.
//
//////////////////////////////////////////////////////////////////////////
CMemoryStack* CMemoryStackExtended::AddChunk(void)
{
	CMemoryStack*	pcStack;

	pcStack = mcStacks.Add();
	if (pcStack == NULL)
	{
		return NULL;
	}
	if (mcSpares.NumElements() > 0)
	{
		mcSpares.Pop(pcStack);
	}
	else
	{
		pcStack->Init(muiChunkSize);
	}
	return pcStack;
}


//////////////////////////////////////////////////////////////////////////
//
// The chunks kept by Recycle.
//
//////////////////////////////////////////////////////////////////////////
size CMemoryStackExtended::NumSpares(void) const
{
	return mcSpares.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryStackExtended::Add(lsize uiSize)
{
	size			i;
	CMemoryStack*	pcStack;
	lsize			uiRemaining;

	if (uiSize > muiChunkSize)
	{
		pcStack = mcStacks.Add();
		if (pcStack == NULL)
		{
			return NULL;
		}
		pcStack->Init(uiSize);
		return AddToNew(pcStack, uiSize);
	}

	i = mcStacks.NumElements();
	if (i != 0)
	{
		do
		{
			i--;
			pcStack = mcStacks.Get(i);
			uiRemaining = pcStack->GetRemainingMemory();
			if (uiSize <= uiRemaining)
			{
				muiElements++;
				return pcStack->Add(uiSize);
			}
		}
		while (i != 0);
	}

	return AddToNew(AddChunk(), uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The first uiSize bytes of pcStack, the last stack, which has just been
// added.  It is where the stack's memory is asked for: with none it is
// taken away again, and NULL returned.
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryStackExtended::AddToNew(CMemoryStack* pcStack, lsize uiSize)
{
	void*	pv;

	if (pcStack == NULL)
	{
		return NULL;
	}
	pv = pcStack->Add(uiSize);
	if (pv == NULL)
	{
		pcStack->Kill();
		mcStacks.RemoveTail();
		return NULL;
	}
	muiElements++;
	return pv;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of szText's uiLength characters, with a zero after them.
//
//////////////////////////////////////////////////////////////////////////
char* CMemoryStackExtended::AddString(const char* szText, size uiLength)
{
	char*	sz;

	sz = (char*)Add((lsize)uiLength + 1);
	if (sz == NULL)
	{
		return NULL;
	}
	memcpy(sz, szText, uiLength);
	sz[uiLength] = '\0';
	return sz;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Remove(void)
{
	Remove(1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Remove(size uiNumToRemove)
{
	if (uiNumToRemove > muiElements)
	{
		uiNumToRemove = muiElements;
	}

	muiElements -= uiNumToRemove;
	if (muiElements == 0)
	{
		Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Mark(CStackMarkExtended* psMark)
{
	size			i;
	CMemoryStack*	pcStack;
	SStackMark		sMark;
	size			uiNumElements;

	uiNumElements = mcStacks.NumElements();
	psMark->Init(muiElements);

	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcStacks.Get(i);
		sMark = pcStack->Mark();

		psMark->Add(sMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryStackExtended::Rollback(CStackMarkExtended* pcMark)
{
	size			i;
	CMemoryStack*	pcStack;
	SStackMark*		psMark;
	size			uiNumElements;
	size			uiNumMarks;

	if (pcMark->muiElements == 0)
	{
		Clear();
	}
	else
	{
		uiNumMarks = pcMark->mcMarks.NumElements();
		for (i = 0; i < uiNumMarks; i++)
		{
			psMark = pcMark->mcMarks.Get(i);

			pcStack = mcStacks.Get(i);
			pcStack->Rollback(psMark);
		}

		uiNumElements = mcStacks.NumElements();
		for (; i < uiNumElements; i++)
		{
			pcStack = mcStacks.Get(i);
			pcStack->Clear();
		}

		muiElements = pcMark->muiElements;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryStackExtended::GetTotalMemory(void)
{
	size			i;
	CMemoryStack*	pcStack;
	lsize			uiSize;
	size			uiNumElements;

	uiNumElements = mcStacks.NumElements();
	uiSize = 0;
	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcStacks.Get(i);
		uiSize += pcStack->GetTotalMemory();
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryStackExtended::GetUsedMemory(void)
{
	size			i;
	CMemoryStack*	pcStack;
	lsize			uiSize;
	size			uiNumElements;

	uiNumElements = mcStacks.NumElements();
	uiSize = 0;
	for (i = 0; i < uiNumElements; i++)
	{
		pcStack = mcStacks.Get(i);
		uiSize += pcStack->GetUsedMemory();
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMemoryStack* CMemoryStackExtended::GetStack(size iIndex)
{
	return  mcStacks.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMemoryStackExtended::NumStacks(void) const
{
	return mcStacks.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMemoryStackExtended::NumElements(void) const
{
	return muiElements;
}


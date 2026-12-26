#include <stdio.h>
#include "ArrayVoidPtr.h"
#include "Numbers.h"
#include "DebugOutput.h"
#include "Mallocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMallocator::Malloc(lsize uiSize, char(** pacDebugName)[4])
{
	if (pacDebugName)
	{
		*pacDebugName = NULL;
	}
	return Malloc(uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMallocator::FreeMultiple(CArrayVoidPtr* pav)
{
	size	uiNumElements;
	size	uiFreed;
	size	i;

	uiNumElements = pav->NumElements();
	uiFreed = 0;
	for (i = 0; i < uiNumElements; i++)
	{
		if (Free(pav->GetPtr(i)))
		{
			uiFreed++;
		}
	}
	return uiFreed;
}


//////////////////////////////////////////////////////////////////////////
//
// For a Read that may fail, or need no mallocator, before it reads one: its
// caller's life is set all the same.  pcMallocLife may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void MallocLifeNull(CLifeInit<CMallocator>* pcMallocLife)
{
	if (pcMallocLife)
	{
		pcMallocLife->Null();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For a Read that fails after its mallocator was read: ends the life, so that
// its caller has nothing to end.  pcMallocLife may be NULL.  Returns false,
// for the Read to return.
//
//////////////////////////////////////////////////////////////////////////
bool MallocLifeFailed(CLifeInit<CMallocator>* pcMallocLife)
{
	if (pcMallocLife)
	{
		pcMallocLife->Kill();
	}
	return false;
}


lsize guiMaxDebugAllocatorSize = MAX_LSIZE;


//////////////////////////////////////////////////////////////////////////
//
// Writes what is needed to make the mallocator again, after its name (see
// CMallocators::Write).  A shared one is found by its name and writes
// nothing.  A local one that doesn't write its own settings can't be read
// back: false.
//
//////////////////////////////////////////////////////////////////////////
bool CMallocator::Write(CFileWriter*)
{
	return !IsLocal();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitAllocatorDebug(lsize uiMaxDebugAllocatorSize)
{
	guiMaxDebugAllocatorSize = uiMaxDebugAllocatorSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillAllocatorDebug(void)
{
	guiMaxDebugAllocatorSize = MAX_LSIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes, before an allocator breaks on it, that an allocation of uiSize
// bytes is over the limit InitAllocatorDebug set, through EngineError so
// a run the break ends still shows it.  It allocates nothing, as an
// allocator calls it.
//
//////////////////////////////////////////////////////////////////////////
void DebugAllocatorTooLarge(lsize uiSize)
{
#ifndef __LIBC65__
	char	sz[160];

	snprintf(sz, sizeof(sz), "Allocation of [%llu] bytes is over the debug allocator's limit of [%llu] bytes (InitAllocatorDebug).\n", (unsigned long long)uiSize, (unsigned long long)guiMaxDebugAllocatorSize);
	EngineError(sz);
#else
	(void)uiSize;
#endif // !__LIBC65__
}



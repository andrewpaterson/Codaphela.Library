#include "DataMacro.h"
#include "CountingAllocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCountingAllocator::Init(CMallocator* pcAlloc)
{
	mpcAlloc = pcAlloc;
	muiUserSize = 0;
	muiSystemSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCountingAllocator::Kill(void)
{
	muiUserSize = 0;
	muiSystemSize = 0;
	mpcAlloc = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCountingAllocator::AllocatedUserSize(void)
{
	return muiUserSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCountingAllocator::AllocatedSystemSize(void)
{
	return muiSystemSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCountingAllocator::GetSizes(lsize uiSize, lsize* puiAllocSize, lsize* puiSystemSize)
{
	lsize	uiOffset;

	uiOffset = mpcAlloc->SizeOffset();
	if (uiOffset == 0)
	{
		*puiAllocSize = uiSize + sizeof(SCountingMemoryAllocation);
		*puiSystemSize = *puiAllocSize;
	}
	else
	{
		*puiAllocSize = uiSize;
		*puiSystemSize = uiSize + uiOffset;
	}
	return uiOffset;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCountingAllocator::Malloc(lsize uiSize)
{
	SCountingMemoryAllocation*	ps;
	void*						pv;
	lsize						tOffset;
	lsize						tAllocSize;
	lsize						tSystemSize;

	tOffset = GetSizes(uiSize, &tAllocSize, &tSystemSize);

	pv = mpcAlloc->Malloc(tAllocSize);
	if (pv)
	{
		muiUserSize += uiSize;
		muiSystemSize += tSystemSize;

		if (tOffset == 0)
		{
			ps = (SCountingMemoryAllocation*)pv;
			ps->uiSize = uiSize;
			return HeaderGetData<SCountingMemoryAllocation, void>(ps);
		}
	}

	return pv;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCountingAllocator::Realloc(void* pv, lsize uiSize)
{
	SCountingMemoryAllocation*	ps;
	lsize						tOffset;
	lsize						tAllocSize;
	lsize						tSystemSize;
	lsize						uiOldSize;
	lsize						uiOldSystemSize;

	tOffset = GetSizes(uiSize, &tAllocSize, &tSystemSize);

	//The old size is read now, as the header may have gone after, and comes off the totals only if pv is reallocated.
	uiOldSize = 0;
	uiOldSystemSize = 0;
	if (pv)
	{
		if (tOffset == 0)
		{
			ps = DataGetHeader<SCountingMemoryAllocation, void>(pv);
			uiOldSystemSize = ps->uiSize + sizeof(SCountingMemoryAllocation);
		}
		else
		{
			ps = (SCountingMemoryAllocation*)RemapSinglePointer(pv, -(ptrdiff_t)tOffset);
			uiOldSystemSize = ps->uiSize + tOffset;
		}
		uiOldSize = ps->uiSize;
	}

	if (tOffset == 0)
	{
		ps = (SCountingMemoryAllocation*)mpcAlloc->Realloc(DataGetHeader<SCountingMemoryAllocation, void>(pv), tAllocSize);
		if (ps)
		{
			muiUserSize += uiSize - uiOldSize;
			muiSystemSize += tSystemSize - uiOldSystemSize;

			ps->uiSize = uiSize;
			return HeaderGetData<SCountingMemoryAllocation, void>(ps);
		}
		return ps;
	}
	else
	{
		pv = mpcAlloc->Realloc(pv, tAllocSize);
		if (pv)
		{
			muiUserSize += uiSize - uiOldSize;
			muiSystemSize += tSystemSize - uiOldSystemSize;
		}
		return pv;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCountingAllocator::Free(void* pv)
{
	SCountingMemoryAllocation*	ps;
	lsize						tOffset;

	tOffset = mpcAlloc->SizeOffset();
	if (pv)
	{
		if (tOffset == 0)
		{
			ps = DataGetHeader<SCountingMemoryAllocation, void>(pv);
			muiUserSize -= ps->uiSize;
			muiSystemSize -= (ps->uiSize + sizeof(SCountingMemoryAllocation));
			return mpcAlloc->Free(ps);
		}
		else
		{
			ps = (SCountingMemoryAllocation*)RemapSinglePointer(pv, -(ptrdiff_t)tOffset);
			muiUserSize -= ps->uiSize;
			muiSystemSize -= (ps->uiSize + tOffset);
			return mpcAlloc->Free(pv);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCountingAllocator::ClassName(void)
{
	return mpcAlloc->ClassName();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCountingAllocator::ClassSize(void)
{
	return mpcAlloc->ClassSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCountingAllocator::IsLocal(void) const
{
	return mpcAlloc->IsLocal();
}


//////////////////////////////////////////////////////////////////////////
//
// Written as the allocator it is over, whose name it has: that one is read
// back, without this one round it.
//
//////////////////////////////////////////////////////////////////////////
bool CCountingAllocator::Write(CFileWriter* pcFileWriter)
{
	return mpcAlloc->Write(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCountingAllocator::SizeOffset(void)
{
	size	tOffset;

	tOffset = mpcAlloc->SizeOffset();
	if (tOffset == 0)
	{
		return sizeof(SCountingMemoryAllocation);
	}
	else
	{
		return tOffset;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCountingAllocator::ShortName(void)
{
	return mpcAlloc->ShortName();
}


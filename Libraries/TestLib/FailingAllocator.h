#ifndef __FAILING_ALLOCATOR_H__
#define __FAILING_ALLOCATOR_H__
#include "BaseLib/SystemAllocator.h"


//An allocator that gives memory from the system's until told to fail: then every Malloc and Realloc gives NULL (a
//failed Realloc leaves its memory allocated, as realloc does).  FailAfter lets some through first.  It counts what is
//allocated, so a test can see that nothing leaked.
class CTestFailingAllocator : public CMallocator
{
public:
	bool	mbFail;
	int32	miAllocations;
	int32	miFailures;
	int32	miAllowed;

	void Init(void)
	{
		mbFail = false;
		miAllowed = -1;
		miAllocations = 0;
		miFailures = 0;
	}

	void Kill(void) override
	{
	}

	//The next iAllowed Mallocs and Reallocs give memory, those after them none.
	void FailAfter(int32 iAllowed)
	{
		miAllowed = iAllowed;
	}

	void FailNever(void)
	{
		mbFail = false;
		miAllowed = -1;
	}

	bool Fails(void)
	{
		if (miAllowed > 0)
		{
			miAllowed--;
		}
		else if (miAllowed == 0)
		{
			mbFail = true;
		}
		if (mbFail)
		{
			miFailures++;
		}
		return mbFail;
	}

	void* Malloc(lsize uiSize) override
	{
		void*	pv;

		if (Fails())
		{
			return NULL;
		}
		pv = gcSystemAllocator.Malloc(uiSize);
		if (pv)
		{
			miAllocations++;
		}
		return pv;
	}

	void* Realloc(void* pv, lsize uiSize) override
	{
		if (pv == NULL)
		{
			return Malloc(uiSize);
		}
		if (Fails())
		{
			return NULL;
		}
		return gcSystemAllocator.Realloc(pv, uiSize);
	}

	bool Free(void* pv) override
	{
		if (pv)
		{
			miAllocations--;
		}
		return gcSystemAllocator.Free(pv);
	}

	const char*	ClassName(void) override { return "CTestFailingAllocator"; }
	size		ClassSize(void) override { return sizeof(CTestFailingAllocator); }
	bool		IsLocal(void) const override { return false; }
	size		SizeOffset(void) override { return gcSystemAllocator.SizeOffset(); }
	const char*	ShortName(void) override { return "Failing"; }
};


#endif // __FAILING_ALLOCATOR_H__


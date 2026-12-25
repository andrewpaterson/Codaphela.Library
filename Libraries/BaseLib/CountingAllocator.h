#ifndef __COUNTING_ALLOCATOR_H__
#define __COUNTING_ALLOCATOR_H__
#include "Mallocator.h"
#include "PrimitiveTypes.h"


//The header a counting allocator puts before an allocation: its size.
struct SCountingMemoryAllocation
{
	lsize			uiSize;
};


//A mallocator that counts the bytes allocated through another mallocator.
class CCountingAllocator : public CMallocator
{
protected:
	CMallocator*	mpcAlloc;
	lsize			muiUserSize;
	lsize			muiSystemSize;

public:
	void			Init(CMallocator* pcAlloc);
	void			Kill(void) override;

	lsize			AllocatedUserSize(void);
	lsize			AllocatedSystemSize(void);

	void*			Malloc(lsize uiSize) override;
	void*			Realloc(void* pv, lsize uiSize) override;
	bool			Free(void* pv) override;

	//This looks so very wrong.  CONSTRUCTABLE(CCountingAllocator) should be used!
	const char*		ClassName(void) override;
	size			ClassSize(void) override;

	bool			IsLocal(void) const override;
	bool			Write(CFileWriter* pcFileWriter) override;
	size			SizeOffset(void) override;

	//This looks so very wrong.  CONSTRUCTABLE(CCountingAllocator) should be used!
	const char*		ShortName(void) override;

protected:
	lsize			GetSizes(lsize uiSize, lsize* puiAllocSize, lsize* puiSystemSize);
};


#endif // __COUNTING_ALLOCATOR_H__


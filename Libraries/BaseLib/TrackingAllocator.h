#ifndef __TRACKING_ALLOCATOR_H__
#define __TRACKING_ALLOCATOR_H__
#include "Mallocator.h"
#include "ArrayBlockSorted.h"


//A mallocator that wraps another and lists the pointers not yet freed.
class CTrackingAllocator : public CMallocator
{
protected:
	CMallocator*		mpcAlloc;
	CArrayBlockSorted	mapv;

public:
	void			Init(CMallocator* pcAlloc);
	void			Kill(void) override;

	int				AllocatedCount(void);

	void*			Malloc(lsize uiSize) override;
	void*			Realloc(void* pv, lsize uiSize) override;
	bool			Free(void* pv) override;

	//The wrapped mallocator's, not CONSTRUCTABLE's: a file names that one.
	const char*		ClassName(void) override;
	size			ClassSize(void) override;

	bool			IsLocal(void) const override;
	bool			Write(CFileWriter* pcFileWriter) override;
	size			SizeOffset(void) override;

	const char*		ShortName(void) override;
};


#endif // __TRACKING_ALLOCATOR_H__


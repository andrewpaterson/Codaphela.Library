#ifndef __INDEX_PTR_H__
#define __INDEX_PTR_H__
#include "IndexTemplate.h"


//CIndexBlock with keys of bytes and pointers as values.
class CIndexPtr : public CIndexTemplate<void*>
{
public:
	void*	GetPtr(uint8* puiKey, size iKeySize);

	void**	Put(uint8* puiKey, size iKeySize);
	bool	Put(uint8* puiKey, size iKeySize, void* pvData);

	bool	StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, void* pvDestKey, size* puiKeySize, size uiMaxKeySize, void** ppvData);
	bool	Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, void* pvDestKey, size* puiKeySize, size uiMaxKeySize, void** ppvData);
	bool	StartIteration(SIndexTreeMemoryIterator* psIterator, void* pvDestKey, size* puiKeySize, size uiMaxKeySize, void** ppvData);
	bool	Iterate(SIndexTreeMemoryIterator* psIterator, void* pvDestKey, size* puiKeySize, size uiMaxKeySize, void** ppvData);
};


#endif // __INDEX_PTR_H__



#ifndef __INDEX_TREE_ITERATOR_H__
#define __INDEX_TREE_ITERATOR_H__
#include "ArrayTemplateEmbedded.h"
#include "IndexTree.h"


//An iterator over an index tree's keys and their data, for CIndexAccess.
class CIndexTreeIterator
{
protected:
	CArrayTemplateEmbedded<uint8, INDEX_TREE_ITERATOR_KEY_SIZE>	macKey;
	char			macData[MAX_DATA_SIZE];
	uint32			muiType;
	bool			mbStarted;
	size			miKeySize;
	size			miDataSize;

public:
			void	Init(uint32 uiType);
	virtual void	Kill(void);

			size	GetDataSize(void) const;
			void*	GetData(void);
			size	GetKeySize(void) const;
			uint8*	GetKey(void);

	virtual bool	Iterate(void) =0;

protected:
			void	Clear(void);
			void	SetKey(uint8* puiKey, size uiKeySize);
};


#endif // __INDEX_TREE_ITERATOR_H__


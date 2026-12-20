#ifndef __INDEX_TREE_FILE_ITERATOR_H__
#define __INDEX_TREE_FILE_ITERATOR_H__
#include "IndexTreeIterator.h"
#include "IndexTreeFile.h"


#define INDEX_TREE_FILE_ITERATOR_TYPE 0x63847892


//An iterator over a CIndexTreeFile's keys and their data, for CIndexAccess.
class CIndexTreeFileIterator : public CIndexTreeIterator
{
protected:
	SIndexTreeFileIterator	sIter;
	CIndexTreeFile*			mpcTree;

public:
	void	Init(CIndexTreeFile* pcIndexTree);
	void	Kill(void) override;

	bool	Iterate(void) override;
};


#endif // __INDEX_TREE_FILE_ITERATOR_H__



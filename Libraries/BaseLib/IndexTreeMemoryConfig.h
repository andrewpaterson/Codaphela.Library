#ifndef __INDEX_TREE_MEMORY_CONFIG_H__
#define __INDEX_TREE_MEMORY_CONFIG_H__
#include "IndexTreeConfig.h"


//The settings of a CIndexTreeMemory, as its file starts with them.
class CIndexTreeMemoryConfig : public CIndexTreeConfig
{
public:
	void	Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, int iMaxDataSize, int iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	bool	Init(CFileReader* pcFileReader);
	void	Kill(void) override;

	bool	Write(CFileWriter* pcFileWriter) override;
	bool	Read(CFileReader* pcFileReader) override;
};


#endif // __INDEX_TREE_MEMORY_CONFIG_H__


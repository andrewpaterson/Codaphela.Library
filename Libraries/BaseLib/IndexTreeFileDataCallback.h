#ifndef __INDEX_TREE_FILE_CALLBACK_H__
#define __INDEX_TREE_FILE_CALLBACK_H__
#include "PrimitiveTypes.h"


//Converts a node's data between its form in memory and its form in the file.
class CIndexTreeFileDataCallback
{
public:
	virtual size		IndexTreeDataSize(size uiSourceSize) =0;
	virtual bool		IndexTreeWriteData(void* pvDataBuffer, void* pvSource, size iFileSize, size uiSourceSize) =0;
	virtual bool		IndexTreeReadData(void* pvDest, void* pvDataBuffer, size uiDestSize, size iFileSize) =0;

	//The size in memory as the node's record keeps it: the same, unless it differs from build to build.
	virtual size		IndexTreeSourceSizeToFile(size uiSourceSize);
	virtual size		IndexTreeSourceSizeFromFile(size uiWrittenSize);
};


#endif // __INDEX_TREE_FILE_CALLBACK_H__



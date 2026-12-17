#ifndef __MAP_NODE_H__
#define __MAP_NODE_H__
#include "PrimitiveTypes.h"
#include "DataCompare.h"


class CMapBlock;
struct SMNode
{
	size			iKeySize;
	size			iValueSize;
	DataCompare		fKeyCompare;

	int	KeyCompare(const void* pv1, const void* pv2);
};


int CompareMNode(const void* pv1, const void* pv2);
int CompareMNodeKey(const void* pv1, const void* pv2);


#endif // __MAP_NODE_H__


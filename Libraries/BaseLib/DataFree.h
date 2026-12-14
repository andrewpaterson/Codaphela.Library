#ifndef __DATA_FREE_H__
#define __DATA_FREE_H__


//What a container calls on an element's data as the element is freed: for values that own memory of their own.
class CDataFree
{
public:
	virtual void FreeData(void* pvData) =0;
};


#endif // __DATA_FREE_H__


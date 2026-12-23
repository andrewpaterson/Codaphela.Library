#ifndef __DATA_FREE_H__
#define __DATA_FREE_H__


//What a collection calls on an element's data as the element is freed.
class CDataFree
{
public:
	virtual void FreeData(void* pvData) =0;
};


#endif // __DATA_FREE_H__


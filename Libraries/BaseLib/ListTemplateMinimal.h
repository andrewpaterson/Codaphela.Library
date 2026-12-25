#include "PointerRemapper.h"
#include "Define.h"


//A fixed number of elements of any size packed into one block, read by index.
//Design page: Docs/libraries/baselib/collections.md
template <class M>
class CListTemplateMinimal
{
protected:
	size		miNumElements;
	size		miRowLength;  //The number of characters in the string including all terminating zeros.
	size		miTotalSize;

	size	miUsedElements;
	size	miUsedLength;

	int		maiFieldOffsets[1];	//This is just the first fields positions, the size of the struct will be increased to contain iNumFields char*'s.
							//...
							//The size of the struct will also include all the zero terminated strings lengths.
public:
	static size	TotalSize(size iNumElements, size iRowLength);

	void	Init(size iNumFields, size iRowLength);
	void	Kill(void);

	M*		Get(size iIndex);
	M*		Get(size iIndex, size* piSize);
	M*		Add(const M* pv, size iSize);
	M*		Add(size iSize);
	size	NumElements(void) const;
	size	AllocatedElements(void) const;
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CListTemplateMinimal<M>::TotalSize(size iNumElements, size iRowLength)
{
	return sizeof(CListTemplateMinimal<M>) + iNumElements * sizeof(M*) + iRowLength;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListTemplateMinimal<M>::Init(size iNumElements, size iRowLength)
{
	miNumElements = iNumElements;
	miRowLength = iRowLength;

	miUsedElements = 0;
	miUsedLength = 0;

	miTotalSize = TotalSize(iNumElements, iRowLength);
	maiFieldOffsets[0] = (int)(sizeof(CListTemplateMinimal<M>) + miNumElements * sizeof(M*));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListTemplateMinimal<M>::Kill(void)
{
	miUsedElements = 0;
	miUsedLength = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CListTemplateMinimal<M>::Get(size iIndex)
{
	if (iIndex >= miUsedElements)
	{
		return NULL;
	}
	return (M*)RemapSinglePointer(this, maiFieldOffsets[iIndex]);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CListTemplateMinimal<M>::Get(size iIndex, size* piSize)
{
	size	uiEnd;

	if (iIndex >= miUsedElements)
	{
		*piSize = 0;
		return NULL;
	}

	//An element ends where the next one starts, the last where the bytes added end.
	if (iIndex + 1 < miUsedElements)
	{
		uiEnd = maiFieldOffsets[iIndex + 1];
	}
	else
	{
		uiEnd = maiFieldOffsets[0] + miUsedLength;
	}
	*piSize = uiEnd - maiFieldOffsets[iIndex];
	return (M*)RemapSinglePointer(this, maiFieldOffsets[iIndex]);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CListTemplateMinimal<M>::Add(const M* pv, size iSize)
{
	M*		pvDest;

	pvDest = Add(iSize);
	if (pvDest)
	{
		memcpy(pvDest, pv, iSize);
	}
	return pvDest;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CListTemplateMinimal<M>::Add(size iSize)
{
	size	iStringStart;
	M*		pvDest;

	//Init sized the list for miNumElements elements and miRowLength bytes: nothing more is added.
	if ((miUsedElements >= miNumElements) || (iSize > miRowLength - miUsedLength))
	{
		return NULL;
	}

	iStringStart = (int)maiFieldOffsets[0];

	pvDest = (M*)RemapSinglePointer(this, iStringStart + miUsedLength);
	maiFieldOffsets[miUsedElements] = (int)(iStringStart + miUsedLength);
	miUsedLength += iSize;
	miUsedElements++;

	return pvDest;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CListTemplateMinimal<M>::NumElements(void) const
{
	return miUsedElements;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CListTemplateMinimal<M>::AllocatedElements(void) const
{
	return miNumElements;
}


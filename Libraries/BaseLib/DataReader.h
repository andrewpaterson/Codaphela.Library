#ifndef __DATA_READER_H__
#define __DATA_READER_H__
#include "Chars.h"
#include "IndexTreeFile.h"
#include "IndexedGeneral.h"


//Reads records by index or name, from one store or a stack of layers.
class CDataReader
{
public:
	virtual size			NumLayers(void) const;
	virtual CDataReader*	GetLayer(size uiLayer);
	virtual size			LayerOf(OIndex oi);

	virtual void	Kill(void) =0;

	virtual bool	Get(OIndex oi, void* pvData) =0;
	virtual bool	Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) =0;
	virtual bool	Get(const char* szName, void* pvData) =0;
	virtual bool	Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) =0;
	virtual bool	Get(CChars* pszName, void* pvData) =0;
	virtual bool	Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) =0;

	virtual bool	GetName(OIndex oi, CChars* pszName) =0;
	virtual bool	GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength) =0;
	virtual OIndex	GetIndex(const char* szName) =0;
	virtual OIndex	GetIndex(CChars* pszName) =0;

	virtual bool	Contains(OIndex oi) =0;
	virtual bool	Contains(const char* szName) =0;
	virtual bool	Contains(CChars* pszName) =0;
	virtual bool	HasRecord(OIndex oi);

	virtual OIndex	StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) =0;
	virtual OIndex	IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) =0;
	virtual bool	HasIterationFailed(void);
	virtual OIndex	NextStoredIndex(SIndexTreeFileIterator* psIterator);
	virtual bool	StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) =0;
	virtual bool	NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) =0;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline size CDataReader::NumLayers(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The reader of layer uiLayer, the top being 0; NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
inline CDataReader* CDataReader::GetLayer(size uiLayer)
{
	return (uiLayer == 0) ? this : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The layer whose record of oi is the one read, the top being 0;
// ARRAY_ELEMENT_NOT_FOUND if none holds it.
//
//////////////////////////////////////////////////////////////////////////
inline size CDataReader::LayerOf(OIndex oi)
{
	return Contains(oi) ? 0 : ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has record oi just now.  Contains' answer, without the lock a
// transaction takes to keep it true.
//
//////////////////////////////////////////////////////////////////////////
inline bool CDataReader::HasRecord(OIndex oi)
{
	return Contains(oi);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the index iteration ended at a record it couldn't lock or read,
// and not after the last.
//
//////////////////////////////////////////////////////////////////////////
inline bool CDataReader::HasIterationFailed(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The next index of the committed store, for a program that alone uses it
// and has to look at them all: nothing is locked, listed or read.  The
// iterator is only initialised before the first.  At the end, its
// bPassedOver says whether some couldn't be read.  This reader can't.
//
//////////////////////////////////////////////////////////////////////////
inline OIndex CDataReader::NextStoredIndex(SIndexTreeFileIterator* psIterator)
{
	psIterator->bPassedOver = true;
	return INVALID_O_INDEX;
}


#endif // __DATA_READER_H__


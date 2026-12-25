#ifndef __WRITE_SET_H__
#define __WRITE_SET_H__
#include "MapBlock.h"
#include "MapStringTemplate.h"
#include "MapLongTemplate.h"
#include "ArrayChars.h"
#include "LockManager.h"


//The change a write transaction makes to one record, its name after it.
class CWriteRecord
{
public:
	bool	bRemoved;			//The object is removed when the transaction commits.
	bool	bReplacesStored;	//The stored object was removed and this one added in its place.
	int32	iNameLength;
	lsize	uiDataSize;
	void*	mpvData;			//NULL when uiDataSize is 0.

	char*	GetName(void) const;
	void*	GetData(void) const;
	lsize	NumBytes(void) const;
	void	FreeData(void);
};


//A write transaction's changes for one commit, with their locks and names.
//Design page: Docs/libraries/baselib/codabase.md
class CWriteSet
{
protected:
	CMapBlock					mcRecords;		//OIndex to CWriteRecord.
	CMapStringTemplate<OIndex>	mcNames;		//Names added or removed.  INVALID_O_INDEX means removed.
	CArrayChars					maszReserved;	//The names reserved, sorted.
	CMapLongTemplate<ELockMode>	mcLocked;		//The objects locked, and how strongly.
	lsize						muiRecordBytes;	//Of the changes in mcRecords (CWriteRecord::NumBytes).

public:
	void			Init(void);
	void			Kill(void);
	void			ClearRecords(void);

	CWriteRecord*	GetRecord(OIndex oi);
	bool			PutRecord(OIndex oi, bool bRemoved, bool bReplacesStored, const char* szName, void* pvData, lsize uiDataSize);
	bool			RemoveRecord(OIndex oi);
	bool			RemovesStored(OIndex oi);
	CMapBlock*		GetRecords(void);
	size			NumRecords(void);
	lsize			NumBytes(void) const;

	OIndex*			GetName(const char* szName);
	bool			PutName(const char* szName, OIndex oi);
	void			RestoreName(const char* szName, bool bChanged, OIndex oi);
	CMapStringTemplate<OIndex>*	GetNames(void);
	void			GetChangedIndices(CArrayOIndex* paoi);
	void			GetChangedNames(CArrayChars* paszNames);

	ELockMode		GetLocked(OIndex oi);
	bool			PutLocked(OIndex oi, ELockMode eMode);
	bool			HasReserved(const char* szName);
	bool			AddReserved(const char* szName);
	CArrayChars*	GetReserved(void);
	bool			StartLocked(SMapIterator* psIterator, OIndex* poi);
	bool			IterateLocked(SMapIterator* psIterator, OIndex* poi);
	void			ClearResources(void);

protected:
	void			FreeRecords(void);
};


#endif // __WRITE_SET_H__


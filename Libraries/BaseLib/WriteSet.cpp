#include "PointerFunctions.h"
#include "PointerRemapper.h"
#include "Logger.h"
#include "WriteSet.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CWriteRecord::GetName(void) const
{
	return (char*)RemapSinglePointer(this, sizeof(CWriteRecord));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CWriteRecord::GetData(void) const
{
	return mpvData;
}


//////////////////////////////////////////////////////////////////////////
//
// What the change says: its index, its name and its data.  A removal has the
// index only, so no change is 0 bytes.
//
//////////////////////////////////////////////////////////////////////////
lsize CWriteRecord::NumBytes(void) const
{
	return (lsize)sizeof(OIndex) + iNameLength + uiDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteRecord::FreeData(void)
{
	SafeFree(mpvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::Init(void)
{
	mcRecords.Init(true);
	mcNames.Init(true, true);
	maszReserved.Init();
	mcLocked.Init(true);
	muiRecordBytes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::Kill(void)
{
	mcLocked.Kill();
	maszReserved.Kill();
	mcNames.Kill();
	FreeRecords();
	mcRecords.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No change kept: its records and the names it changed taken out.
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::ClearRecords(void)
{
	FreeRecords();
	mcRecords.Kill();
	mcRecords.Init(true);
	muiRecordBytes = 0;
	mcNames.Kill();
	mcNames.Init(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWriteRecord* CWriteSet::GetRecord(OIndex oi)
{
	return (CWriteRecord*)mcRecords.Get(&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteSet::PutRecord(OIndex oi, bool bRemoved, bool bReplacesStored, const char* szName, void* pvData, lsize uiDataSize)
{
	CWriteRecord*	pcRecord;
	int32			iNameLength;
	void*			pvCopy;

	//szName and pvData may point into the record being replaced, so the data is copied before it is removed.
	pvCopy = NULL;
	if (uiDataSize > 0)
	{
		pvCopy = malloc(uiDataSize);
		if (pvCopy == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Could not allocate the change to Index [", IndexToString(oi), "].", NULL);
		}
		memcpy(pvCopy, pvData, uiDataSize);
	}

	iNameLength = szName ? (int32)strlen(szName) : 0;
	RemoveRecord(oi);
	pcRecord = (CWriteRecord*)mcRecords.Put(&oi, sizeof(OIndex), (size)(sizeof(CWriteRecord) + iNameLength + 1));
	if (pcRecord == NULL)
	{
		SafeFree(pvCopy);
		return gcLogger.Error2(__METHOD__, " Could not store the change to Index [", IndexToString(oi), "].", NULL);
	}

	pcRecord->bRemoved = bRemoved;
	pcRecord->bReplacesStored = bReplacesStored;
	pcRecord->iNameLength = iNameLength;
	pcRecord->uiDataSize = uiDataSize;
	pcRecord->mpvData = pvCopy;
	memcpy(pcRecord->GetName(), szName ? szName : "", iNameLength + 1);
	muiRecordBytes += pcRecord->NumBytes();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Removes oi's record and frees its data.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteSet::RemoveRecord(OIndex oi)
{
	CWriteRecord*	pcRecord;

	pcRecord = GetRecord(oi);
	if (pcRecord)
	{
		muiRecordBytes -= pcRecord->NumBytes();
		pcRecord->FreeData();
	}
	return mcRecords.Remove(&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// Frees every record's data (before the records are killed).
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::FreeRecords(void)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;

	bExists = mcRecords.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		((CWriteRecord*)pvData)->FreeData();
		bExists = mcRecords.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the set takes away the record there was at oi, with its name.
//
//////////////////////////////////////////////////////////////////////////
bool CWriteSet::RemovesStored(OIndex oi)
{
	CWriteRecord*	pcRecord;

	pcRecord = GetRecord(oi);
	return (pcRecord != NULL) && (pcRecord->bRemoved || pcRecord->bReplacesStored);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMapBlock* CWriteSet::GetRecords(void)
{
	return &mcRecords;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CWriteSet::NumRecords(void)
{
	return mcRecords.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CWriteSet::NumBytes(void) const
{
	return muiRecordBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// The index a name was given, or INVALID_O_INDEX if it was removed.  NULL if
// the set doesn't change the name.
//
//////////////////////////////////////////////////////////////////////////
OIndex* CWriteSet::GetName(const char* szName)
{
	return mcNames.Get(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::PutName(const char* szName, OIndex oi)
{
	mcNames.Put(szName, &oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::GetChangedIndices(CArrayOIndex* paoi)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvRecord;
	size			iKeySize;
	size			iRecordSize;
	bool			bExists;

	bExists = mcRecords.StartIteration(&sIter, &pvKey, &iKeySize, &pvRecord, &iRecordSize);
	while (bExists)
	{
		paoi->Add(*((OIndex*)pvKey));
		bExists = mcRecords.Iterate(&sIter, &pvKey, &iKeySize, &pvRecord, &iRecordSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::GetChangedNames(CArrayChars* paszNames)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvIndex;
	size			iKeySize;
	size			iIndexSize;
	bool			bExists;

	//String map keys keep their terminating zero.
	bExists = mcNames.StartIteration(&sIter, &pvKey, &iKeySize, &pvIndex, &iIndexSize);
	while (bExists)
	{
		paszNames->Add((char*)pvKey);
		bExists = mcNames.Iterate(&sIter, &pvKey, &iKeySize, &pvIndex, &iIndexSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMapStringTemplate<OIndex>* CWriteSet::GetNames(void)
{
	return &mcNames;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ELockMode CWriteSet::GetLocked(OIndex oi)
{
	ELockMode*	peHeld;

	peHeld = mcLocked.Get(oi);
	return (peHeld != NULL) ? *peHeld : LM_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::PutLocked(OIndex oi, ELockMode eMode)
{
	ELockMode*	peHeld;

	peHeld = mcLocked.Get(oi);
	if (peHeld != NULL)
	{
		*peHeld = eMode;
	}
	else
	{
		mcLocked.Put(oi, &eMode);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWriteSet::HasReserved(const char* szName)
{
	return maszReserved.FindInSorted(szName) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::AddReserved(const char* szName)
{
	CChars	szReserved;

	if (!HasReserved(szName))
	{
		szReserved.Init(szName);
		maszReserved.InsertIntoSorted(&szReserved);
		szReserved.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lists the objects locked and the names reserved for the set, leaving out
// those pcKept has too, if it is given.
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::GetResources(CWriteSet* pcKept, CArrayOIndex* paoiLocked, CArrayChars* paszReserved)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	OIndex			oi;
	size			i;
	size			uiNumElements;
	char*			szName;

	bExists = mcLocked.StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		oi = *((OIndex*)pvKey);
		if ((pcKept == NULL) || (pcKept->GetLocked(oi) == LM_None))
		{
			paoiLocked->Add(oi);
		}
		bExists = mcLocked.Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}

	uiNumElements = maszReserved.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		szName = maszReserved.GetText(i);
		if ((pcKept == NULL) || !pcKept->HasReserved(szName))
		{
			paszReserved->Add(szName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWriteSet::ClearResources(void)
{
	mcLocked.ReInit();
	maszReserved.ReInit();
}


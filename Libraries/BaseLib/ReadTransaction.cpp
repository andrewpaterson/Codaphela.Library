#include "StringHelper.h"
#include "PointerFunctions.h"
#include "Logger.h"
#include "Codabase.h"
#include "ReadTransaction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CReadTransaction::Init(CCodabase* pcCodabase, int64 iSnapshot)
{
	mpcCodabase = pcCodabase;
	miSnapshot = iSnapshot;
	mbActive = true;
	mcIteration.Init();
	mbIndicesFailed = false;
	mbNamesFailed = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CReadTransaction::Kill(void)
{
	if (mbActive)
	{
		//The versions this transaction needed can be thrown away.
		mpcCodabase->EndRead(this);
		mbActive = false;
	}
	mcIteration.Kill();
	mpcCodabase = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the transaction as its Codabase is being killed.  Its owner still kills
// it.
//
//////////////////////////////////////////////////////////////////////////
void CReadTransaction::Detach(void)
{
	mbActive = false;
	mpcCodabase = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::CheckActive(void)
{
	if (mbActive)
	{
		return true;
	}
	return gcLogger.Error2(__METHOD__, " The read transaction has ended.  Its Codabase was killed.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CReadTransaction::GetSnapshot(void) const
{
	return miSnapshot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(OIndex oi, void* pvData)
{
	return CheckActive() && mpcCodabase->SnapshotGet(miSnapshot, oi, NULL, pvData, 0, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return CheckActive() && mpcCodabase->SnapshotGet(miSnapshot, oi, puiDataSize, pvData, uiMaxDataSize, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(const char* szName, void* pvData)
{
	OIndex	oi;

	oi = GetIndex(szName);
	return (oi != INVALID_O_INDEX) && Get(oi, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	OIndex	oi;

	oi = GetIndex(szName);
	return (oi != INVALID_O_INDEX) && Get(oi, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(CChars* pszName, void* pvData)
{
	return Get(pszName ? pszName->Text() : NULL, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return Get(pszName ? pszName->Text() : NULL, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::GetName(OIndex oi, CChars* pszName)
{
	return CheckActive() && mpcCodabase->SnapshotGetName(miSnapshot, oi, pszName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	CChars	sz;
	bool	bResult;

	sz.Init();
	bResult = CopyTransactionName(&sz, GetName(oi, &sz), szName, puiNameLength, uiMaxNameLength);
	sz.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CReadTransaction::GetIndex(const char* szName)
{
	return CheckActive() ? mpcCodabase->SnapshotGetIndex(miSnapshot, szName) : INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CReadTransaction::GetIndex(CChars* pszName)
{
	return GetIndex(pszName ? pszName->Text() : NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Contains(OIndex oi)
{
	return CheckActive() && mpcCodabase->SnapshotContains(miSnapshot, oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Contains(const char* szName)
{
	return GetIndex(szName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::Contains(CChars* pszName)
{
	return GetIndex(pszName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CReadTransaction::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	//The transaction iterates its own snapshot; the iterator is only made safe to Kill.
	psIterator->Init();
	mbIndicesFailed = !CheckActive();
	if (mbIndicesFailed)
	{
		return INVALID_O_INDEX;
	}
	mbIndicesFailed = !mpcCodabase->SnapshotIndices(miSnapshot, mcIteration.StartIndices());
	mcIteration.SortIndices();
	return IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CReadTransaction::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oi;
	lsize	uiDataSize;

	//No room for the bytes copies none, where a Get's maximum of 0 is no maximum.
	if (iMaxDataSize == 0)
	{
		pvData = NULL;
	}
	while (mcIteration.NextIndex(&oi))
	{
		if (Get(oi, &uiDataSize, pvData, iMaxDataSize))
		{
			SafeAssign(piDataSize, uiDataSize);
			return oi;
		}
		//Every index in the list had a record at the snapshot.
		mbIndicesFailed = true;
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	//The transaction iterates its own snapshot; the iterator is only made safe to Kill.
	psIterator->Init();
	mbNamesFailed = !CheckActive();
	if (mbNamesFailed)
	{
		SafeAssign(poi, INVALID_O_INDEX);
		return false;
	}
	mbNamesFailed = !mpcCodabase->SnapshotNames(miSnapshot, mcIteration.StartNames());
	mcIteration.SortNames();
	return NameIterate(psIterator, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	char*	szName;
	OIndex	oi;

	for (;;)
	{
		szName = mcIteration.NextName();
		if (szName == NULL)
		{
			break;
		}

		oi = GetIndex(szName);
		if (oi != INVALID_O_INDEX)
		{
			if (szKey)
			{
				StrCpySafe(szKey, szName, MAX_KEY_SIZE + 1);
			}
			SafeAssign(poi, oi);
			return true;
		}
		//Every name in the list named a record at the snapshot.
		mbNamesFailed = true;
	}

	//As the store does: the index is set to INVALID_O_INDEX at the end, and some callers only test that.
	SafeAssign(poi, INVALID_O_INDEX);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CReadTransaction::HasIterationFailed(void)
{
	return mbIndicesFailed || mbNamesFailed;
}


#include "Logger.h"
#include "PointerFunctions.h"
#include "LayeredConnection.h"


//////////////////////////////////////////////////////////////////////////
//
// pcWritable is the top layer, which must be open: it is asked whether it
// has tombstones.  pcSequence hands out the OIndexes of objects added
// through this connection.
//
//////////////////////////////////////////////////////////////////////////
void CLayeredConnection::Init(CDataConnection* pcWritable, CSequence* pcSequence)
{
	mapcLayers.Init();
	mabTombstones.Init();
	AddLayer(pcWritable);
	mpcWritable = pcWritable;
	mpcSequence = pcSequence;
	miIndexLayer = 0;
	miNameLayer = 0;
	mszIterateName[0] = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a read-only layer below the layers already added.  The writable
// sequence is moved above the layer's own sequence, so no object added
// through this connection takes an OIndex the layer already uses.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::AddReadOnly(CDataReader* pcLayer, CSequenceConnection* pcLayerSequence)
{
	if ((pcLayer == NULL) || (pcLayerSequence == NULL))
	{
		return gcLogger.Error2(__METHOD__, " A read-only layer needs a Codabase and its sequence.", NULL);
	}

	AddLayer(pcLayer);
	return mpcSequence->AdvanceTo(pcLayerSequence->PeekNext());
}


//////////////////////////////////////////////////////////////////////////
//
// The layers and the sequence belong to the caller.
//
//////////////////////////////////////////////////////////////////////////
void CLayeredConnection::Kill(void)
{
	mapcLayers.Kill();
	mabTombstones.Kill();
	mpcWritable = NULL;
	mpcSequence = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSequence* CLayeredConnection::GetSequence(void) const
{
	return mpcSequence;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLayeredConnection::NumLayers(void) const
{
	return mapcLayers.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The reader of layer uiLayer, the writable one being 0; NULL past the
// last.
//
//////////////////////////////////////////////////////////////////////////
CDataReader* CLayeredConnection::GetLayer(size uiLayer)
{
	if (uiLayer >= mapcLayers.NumElements())
	{
		return NULL;
	}
	return mapcLayers.GetPtr(uiLayer);
}


//////////////////////////////////////////////////////////////////////////
//
// The layer an object of index oi is read from (FindLayer).
//
//////////////////////////////////////////////////////////////////////////
size CLayeredConnection::LayerOf(OIndex oi)
{
	return FindLayer(oi);
}


//////////////////////////////////////////////////////////////////////////
//
// The highest layer holding oi, or ARRAY_ELEMENT_NOT_FOUND if none does
// or it was removed.
//
//////////////////////////////////////////////////////////////////////////
size CLayeredConnection::FindLayer(OIndex oi)
{
	return FindLayerFrom(oi, 0, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The highest layer from uiFirst down that holds oi.  A layer that holds
// its tombstone ends the search: what is below was removed.  An index
// below 0 is a tombstone's own, which no layer holds as a record.
//
//////////////////////////////////////////////////////////////////////////
size CLayeredConnection::FindLayerFrom(OIndex oi, size uiFirst, bool bLock)
{
	size			i;
	size			uiLayers;
	CDataReader*	pcLayer;

	if (oi < 0)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	uiLayers = mapcLayers.NumElements();
	for (i = uiFirst; i < uiLayers; i++)
	{
		pcLayer = mapcLayers.GetPtr(i);
		if (bLock ? pcLayer->Contains(oi) : pcLayer->HasRecord(oi))
		{
			return i;
		}
		if (HasTombstone(i, oi, bLock))
		{
			return ARRAY_ELEMENT_NOT_FOUND;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The marker is asked for once, here: a read-only layer never gets one
// later, and PutTombstone sets the writable layer's.
//
//////////////////////////////////////////////////////////////////////////
void CLayeredConnection::AddLayer(CDataReader* pcLayer)
{
	mapcLayers.Add(pcLayer);
	mabTombstones.Add(pcLayer->Contains(TOMBSTONES_MARKER_O_INDEX));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::HasTombstone(size uiLayer, OIndex oi, bool bLock)
{
	CDataReader*	pcLayer;

	if (!mabTombstones.GetValue(uiLayer))
	{
		return false;
	}
	pcLayer = mapcLayers.GetPtr(uiLayer);
	return bLock ? pcLayer->Contains(TOMBSTONE_O_INDEX(oi)) : pcLayer->HasRecord(TOMBSTONE_O_INDEX(oi));
}


//////////////////////////////////////////////////////////////////////////
//
// Records in the writable layer that oi was removed.  The marker is looked
// for each time rather than trusted to mabTombstones: a session that was
// dropped took a marker it had written with it.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::PutTombstone(OIndex oi)
{
	uint8	uiRemoved;

	uiRemoved = 1;
	if (!mpcWritable->Contains(TOMBSTONES_MARKER_O_INDEX))
	{
		if (!mpcWritable->Put(TOMBSTONES_MARKER_O_INDEX, &uiRemoved, sizeof(uint8)))
		{
			return false;
		}
	}
	mabTombstones.SetValue(0, true);
	return mpcWritable->Put(TOMBSTONE_O_INDEX(oi), &uiRemoved, sizeof(uint8));
}


//////////////////////////////////////////////////////////////////////////
//
// An object written to the writable layer is no longer removed.  Called
// once it is written: a write that failed leaves it removed.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::ClearTombstone(OIndex oi)
{
	if (HasTombstone(0, oi, true))
	{
		return mpcWritable->Remove(TOMBSTONE_O_INDEX(oi));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether oi can be a record's.  Below 0 it would be a tombstone's.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::CheckIndex(OIndex oi)
{
	if (oi < 0)
	{
		return gcLogger.Error2(__METHOD__, " Index [", IndexToString(oi), "] is below 0, which a record's can't be.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes oi to the writable layer.  An object only a lower layer holds is
// copied up with its name.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::PutCopyingUp(OIndex oi, void* pvData, lsize uiDataSize)
{
	size	uiLayer;
	CChars	szName;
	bool	bResult;

	if (!CheckIndex(oi))
	{
		return false;
	}

	uiLayer = FindLayer(oi);
	if ((uiLayer == 0) || (uiLayer == ARRAY_ELEMENT_NOT_FOUND))
	{
		return mpcWritable->Put(oi, pvData, uiDataSize) && ClearTombstone(oi);
	}

	//The writable layer hasn't the record, so can't keep its length.
	if ((uiDataSize == 0) && !mapcLayers.GetPtr(uiLayer)->Get(oi, &uiDataSize, NULL, 0))
	{
		return false;
	}

	szName.Init();
	if (mapcLayers.GetPtr(uiLayer)->GetName(oi, &szName) && !szName.Empty())
	{
		bResult = mpcWritable->Put(oi, szName.Text(), pvData, uiDataSize);
	}
	else
	{
		bResult = mpcWritable->Put(oi, pvData, uiDataSize);
	}
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Add(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (!CheckIndex(oi))
	{
		return false;
	}
	if (Contains(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot add Index [", IndexToString(oi), "], a layer already holds it.", NULL);
	}
	return mpcWritable->Add(oi, pvData, uiDataSize) && ClearTombstone(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	if (StrEmpty(szName))
	{
		return Add(oi, pvData, uiDataSize);
	}
	if (!CheckIndex(oi))
	{
		return false;
	}
	if (Contains(oi))
	{
		return gcLogger.Error2(__METHOD__, " Cannot add Index [", IndexToString(oi), "], a layer already holds it.", NULL);
	}
	if (Contains(szName))
	{
		return gcLogger.Error2(__METHOD__, " Cannot add Name [", szName, "], a layer already holds it.", NULL);
	}
	return mpcWritable->Add(oi, szName, pvData, uiDataSize) && ClearTombstone(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Add(oi, pszName->Text(), pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Changes an object without changing its size.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(OIndex oi, void* pvData)
{
	size	uiLayer;

	uiLayer = FindLayer(oi);
	if (uiLayer == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	if (uiLayer == 0)
	{
		return mpcWritable->Set(oi, pvData);
	}
	return PutCopyingUp(oi, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (!Contains(oi))
	{
		return false;
	}
	return PutCopyingUp(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(const char* szName, void* pvData)
{
	OIndex	oi;

	oi = GetIndex(szName);
	if (oi == INVALID_O_INDEX)
	{
		return false;
	}
	return Set(oi, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(const char* szName, void* pvData, lsize uiDataSize)
{
	OIndex	oi;

	oi = GetIndex(szName);
	if (oi == INVALID_O_INDEX)
	{
		return false;
	}
	return Set(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(CChars* pszName, void* pvData)
{
	return Set(pszName->Text(), pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Set(CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Set(pszName->Text(), pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// A lower-layer object keeps its name when it is copied up.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	return PutCopyingUp(oi, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	OIndex	oiExisting;
	bool	bExists;

	if (StrEmpty(szName))
	{
		return Put(oi, pvData, uiDataSize);
	}
	if (!CheckIndex(oi))
	{
		return false;
	}

	//CNamedIndexedData::Put's rules over all the layers, but for an empty name (above), which it refuses for an object
	//that exists: an object keeps the name it has.
	oiExisting = GetIndex(szName);
	bExists = Contains(oi);
	if (bExists && (oiExisting == oi))
	{
		return PutCopyingUp(oi, pvData, uiDataSize);
	}
	else if (!bExists && (oiExisting == INVALID_O_INDEX))
	{
		return mpcWritable->Put(oi, szName, pvData, uiDataSize) && ClearTombstone(oi);
	}
	else if (oiExisting != INVALID_O_INDEX)
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put Index [", IndexToString(oi), "], Name [", szName, "] is Index [", IndexToString(oiExisting), "].", NULL);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put existing Index [", IndexToString(oi), "] with a different name [", szName, "].", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	return Put(oi, pszName->Text(), pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(OIndex oi, void* pvData)
{
	size	uiLayer;

	uiLayer = FindLayer(oi);
	if (uiLayer == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	return mapcLayers.GetPtr(uiLayer)->Get(oi, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	size	uiLayer;

	uiLayer = FindLayer(oi);
	if (uiLayer == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	return mapcLayers.GetPtr(uiLayer)->Get(oi, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(const char* szName, void* pvData)
{
	OIndex	oi;

	oi = GetIndex(szName);
	if (oi == INVALID_O_INDEX)
	{
		return false;
	}
	return Get(oi, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	OIndex	oi;

	oi = GetIndex(szName);
	if (oi == INVALID_O_INDEX)
	{
		return false;
	}
	return Get(oi, puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(CChars* pszName, void* pvData)
{
	return Get(pszName->Text(), pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	return Get(pszName->Text(), puiDataSize, pvData, uiMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::GetName(OIndex oi, CChars* pszName)
{
	size	uiLayer;

	uiLayer = FindLayer(oi);
	if (uiLayer == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	return mapcLayers.GetPtr(uiLayer)->GetName(oi, pszName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	size	uiLayer;

	uiLayer = FindLayer(oi);
	if (uiLayer == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	return mapcLayers.GetPtr(uiLayer)->GetName(oi, szName, puiNameLength, uiMaxNameLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Names resolve top down.  A name a layer holds only counts if that layer
// is the highest holding its OIndex: a copied-up record carries the
// object's current name (or none).
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::GetIndex(const char* szName)
{
	size	i;
	size	uiLayers;
	OIndex	oi;

	if (StrEmpty(szName))
	{
		return INVALID_O_INDEX;
	}

	uiLayers = mapcLayers.NumElements();
	for (i = 0; i < uiLayers; i++)
	{
		oi = mapcLayers.GetPtr(i)->GetIndex(szName);
		if ((oi != INVALID_O_INDEX) && (FindLayer(oi) == i))
		{
			return oi;
		}
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::GetIndex(CChars* pszName)
{
	return GetIndex(pszName->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Contains(OIndex oi)
{
	return FindLayer(oi) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::HasRecord(OIndex oi)
{
	return FindLayerFrom(oi, 0, false) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Contains(const char* szName)
{
	return GetIndex(szName) != INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Contains(CChars* pszName)
{
	return Contains(pszName->Text());
}


//////////////////////////////////////////////////////////////////////////
//
// Removes oi from the writable layer, and puts a tombstone there if it
// would otherwise be read from a layer below.  The tombstone goes first: a
// record of the writable layer is read whether or not it has one.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Remove(OIndex oi)
{
	if (!Contains(oi))
	{
		return false;
	}

	if ((FindLayerFrom(oi, 1, true) != ARRAY_ELEMENT_NOT_FOUND) && !PutTombstone(oi))
	{
		return false;
	}
	return !mpcWritable->Contains(oi) || mpcWritable->Remove(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Remove(const char* szName)
{
	OIndex	oi;

	oi = GetIndex(szName);
	if (oi == INVALID_O_INDEX)
	{
		return false;
	}
	return Remove(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Remove(CChars* pszName)
{
	return Remove(pszName->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Flush(void)
{
	return mpcWritable->Flush();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::Flush(bool bClearCache)
{
	return mpcWritable->Flush(bClearCache);
}


//////////////////////////////////////////////////////////////////////////
//
// The writable layer's commit.  The tombstones are its records, so the
// writes and the removals are on the disk together or not at all.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::CommitSoFar(void)
{
	return mpcWritable->CommitSoFar();
}


//////////////////////////////////////////////////////////////////////////
//
// As CommitSoFar.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::StartCommit(void)
{
	return mpcWritable->StartCommit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ECommitProgress CLayeredConnection::CommitProgress(void)
{
	return mpcWritable->CommitProgress();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CLayeredConnection::UncommittedBytes(void)
{
	return mpcWritable->UncommittedBytes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLayeredConnection::SetWorldState(EWorldState eWorldState)
{
	mpcWritable->SetWorldState(eWorldState);
}


//////////////////////////////////////////////////////////////////////////
//
// Every OIndex the connection holds, once: each layer's in turn, skipping
// those a higher layer holds or that were removed, and the tombstones.
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oi;

	miIndexLayer = 0;
	oi = mapcLayers.GetPtr(0)->StartIndexIteration(psIterator, pvData, piDataSize, iMaxDataSize);
	return NextIndex(psIterator, oi, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	OIndex	oi;

	if (miIndexLayer >= mapcLayers.NumElements())
	{
		return INVALID_O_INDEX;
	}
	oi = mapcLayers.GetPtr(miIndexLayer)->IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
	return NextIndex(psIterator, oi, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
// oi is the current layer's iteration result.  Moves on to the next layer
// at the end of each, until an OIndex this layer is the highest to hold.
// A layer whose iteration failed ends it there (HasIterationFailed).
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::NextIndex(SIndexTreeFileIterator* psIterator, OIndex oi, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CDataReader*	pcLayer;

	for (;;)
	{
		pcLayer = mapcLayers.GetPtr(miIndexLayer);
		while (oi != INVALID_O_INDEX)
		{
			if (FindLayer(oi) == miIndexLayer)
			{
				return oi;
			}
			oi = pcLayer->IndexIterate(psIterator, pvData, piDataSize, iMaxDataSize);
		}
		if (pcLayer->HasIterationFailed())
		{
			return INVALID_O_INDEX;
		}

		miIndexLayer++;
		if (miIndexLayer >= mapcLayers.NumElements())
		{
			return INVALID_O_INDEX;
		}
		oi = mapcLayers.GetPtr(miIndexLayer)->StartIndexIteration(psIterator, pvData, piDataSize, iMaxDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::HasIterationFailed(void)
{
	return (miIndexLayer < mapcLayers.NumElements()) && mapcLayers.GetPtr(miIndexLayer)->HasIterationFailed();
}


//////////////////////////////////////////////////////////////////////////
//
// The only layer's.  Several don't give theirs: an index can be in more
// than one, or removed by a layer above.
//
//////////////////////////////////////////////////////////////////////////
OIndex CLayeredConnection::NextStoredIndex(SIndexTreeFileIterator* psIterator)
{
	if (NumLayers() != 1)
	{
		return CDataConnection::NextStoredIndex(psIterator);
	}
	return mpcWritable->NextStoredIndex(psIterator);
}


//////////////////////////////////////////////////////////////////////////
//
// Every name the connection resolves, once, with the OIndex it resolves
// to.  szKey (at least MAX_KEY_SIZE + 1 chars) and poi may be NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	bool	bExists;
	OIndex	oi;

	miNameLayer = 0;
	bExists = mapcLayers.GetPtr(0)->StartNameIteration(psIterator, mszIterateName, &oi);
	return NextName(psIterator, bExists, oi, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	bool	bExists;
	OIndex	oi;

	if (miNameLayer >= mapcLayers.NumElements())
	{
		return NextName(psIterator, false, INVALID_O_INDEX, szKey, poi);
	}
	bExists = mapcLayers.GetPtr(miNameLayer)->NameIterate(psIterator, mszIterateName, &oi);
	return NextName(psIterator, bExists, oi, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
// bExists and oi are the current layer's iteration result.  A name counts
// in the highest layer holding its OIndex, if the whole connection
// resolves it to that OIndex.
//
//////////////////////////////////////////////////////////////////////////
bool CLayeredConnection::NextName(SIndexTreeFileIterator* psIterator, bool bExists, OIndex oi, char* szKey, OIndex* poi)
{
	CDataReader*	pcLayer;

	while (miNameLayer < mapcLayers.NumElements())
	{
		pcLayer = mapcLayers.GetPtr(miNameLayer);
		while (bExists)
		{
			if ((FindLayer(oi) == miNameLayer) && (GetIndex(mszIterateName) == oi))
			{
				if (szKey)
				{
					StrCpySafe(szKey, mszIterateName, MAX_KEY_SIZE + 1);
				}
				SafeAssign(poi, oi);
				return true;
			}
			bExists = pcLayer->NameIterate(psIterator, mszIterateName, &oi);
		}

		miNameLayer++;
		if (miNameLayer < mapcLayers.NumElements())
		{
			bExists = mapcLayers.GetPtr(miNameLayer)->StartNameIteration(psIterator, mszIterateName, &oi);
		}
	}

	SafeAssign(poi, INVALID_O_INDEX);
	if (szKey)
	{
		szKey[0] = '\0';
	}
	return false;
}


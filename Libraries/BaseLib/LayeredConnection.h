#ifndef __LAYERED_CONNECTION_H__
#define __LAYERED_CONNECTION_H__
#include "ArrayTemplatePtr.h"
#include "ArrayTemplatePrimitive.h"
#include "MapHelper.h"
#include "DataConnection.h"
#include "Sequence.h"


//A stack of Codabases seen as one connection, the top one writable.
class CLayeredConnection : public CDataConnection
{
protected:
	CArrayTemplatePtr<CDataReader>	mapcLayers;		//Top first.  Layer 0 is mpcWritable.
	CArrayTemplatePrimitive<bool>	mabTombstones;	//Whether each layer has tombstones.  One without isn't searched for them.
	CDataConnection*				mpcWritable;
	CSequence*						mpcSequence;
	size							miIndexLayer;	//The layer the index iteration is in.
	size							miNameLayer;	//The layer the name iteration is in.
	char							mszIterateName[MAX_KEY_SIZE + 1];

public:
	void			Init(CDataConnection* pcWritable, CSequence* pcSequence);
	bool			AddReadOnly(CDataReader* pcLayer, CSequenceConnection* pcLayerSequence);
	void			Kill(void) override;

	CSequence*		GetSequence(void) const;
	size			NumLayers(void) const override;
	CDataReader*	GetLayer(size uiLayer) override;
	size			LayerOf(OIndex oi) override;

	bool	Add(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Set(OIndex oi, void* pvData) override;
	bool	Set(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Set(const char* szName, void* pvData) override;
	bool	Set(const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Set(CChars* pszName, void* pvData) override;
	bool	Set(CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Put(OIndex oi, void* pvData, lsize uiDataSize) override;
	bool	Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize) override;
	bool	Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize) override;

	bool	Get(OIndex oi, void* pvData) override;
	bool	Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool	Get(const char* szName, void* pvData) override;
	bool	Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;
	bool	Get(CChars* pszName, void* pvData) override;
	bool	Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize) override;

	bool	GetName(OIndex oi, CChars* pszName) override;
	bool	GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength) override;
	OIndex	GetIndex(const char* szName) override;
	OIndex	GetIndex(CChars* pszName) override;

	bool	Contains(OIndex oi) override;
	bool	HasRecord(OIndex oi) override;
	bool	Contains(const char* szName) override;
	bool	Contains(CChars* pszName) override;

	bool	Remove(OIndex oi) override;
	bool	Remove(const char* szName) override;
	bool	Remove(CChars* pszName) override;

	bool	Flush(void) override;
	bool	Flush(bool bClearCache) override;
	bool	CommitSoFar(void) override;
	bool	StartCommit(void) override;
	ECommitProgress	CommitProgress(void) override;
	lsize	UncommittedBytes(void) override;
	void	SetWorldState(EWorldState eWorldState) override;

	OIndex	StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	OIndex	IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize) override;
	bool	HasIterationFailed(void) override;
	OIndex	NextStoredIndex(SIndexTreeFileIterator* psIterator) override;
	bool	StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;
	bool	NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi) override;

protected:
	size	FindLayer(OIndex oi);
	size	FindLayerFrom(OIndex oi, size uiFirst, bool bLock);
	void	AddLayer(CDataReader* pcLayer);
	bool	HasTombstone(size uiLayer, OIndex oi, bool bLock);
	bool	PutTombstone(OIndex oi);
	bool	ClearTombstone(OIndex oi);
	bool	CheckIndex(OIndex oi);
	bool	PutCopyingUp(OIndex oi, void* pvData, lsize uiDataSize);
	OIndex	NextIndex(SIndexTreeFileIterator* psIterator, OIndex oi, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	bool	NextName(SIndexTreeFileIterator* psIterator, bool bExists, OIndex oi, char* szKey, OIndex* poi);
};


#endif // __LAYERED_CONNECTION_H__


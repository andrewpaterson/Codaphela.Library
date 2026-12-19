#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/String.h"
#include "StandardLib/Root.h"
#include "StandardLib/Array.h"
#include "StandardLib/MapObject.h"
#include "StandardLib/ClassDefines.h"
#include "TestLib/Assert.h"
#include "TestObjectFreeOrdering.h"


#define TRANSIENT_OBJECTS_DIRECTORY	"Output" _FS_ "TransientObjects"


//////////////////////////////////////////////////////////////////////////
//
// Made while the program runs and never saved, as a cache is: it points
// at a saved object, and is pointed to from one.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientCache : public CObject
{
CONSTRUCTABLE(CTestTransientCache)
DESTRUCTABLE(CTestTransientCache)
public:
	Ptr<CString>	mpTarget;
	Int32			miUses;

	void	Init(void);
	void	Init(Ptr<CString> pTarget);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientCache::Init(void)
{
	Init(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientCache::Init(Ptr<CString> pTarget)
{
	PreInit();
	mpTarget = pTarget;
	miUses = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientCache::Class(void)
{
	Transient();
	M_Pointer(mpTarget);
	M_Int32(miUses);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientCache::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Never called: a transient object isn't saved or loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientCache::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientCache::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A saved object holding transient ones through a field, an array and a
// map, beside a saved one.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientHolder : public CObject
{
CONSTRUCTABLE(CTestTransientHolder)
DESTRUCTABLE(CTestTransientHolder)
public:
	Ptr<CTestTransientCache>	mpCache;
	Ptr<CString>				mpName;
	CArray<CTestTransientCache>	maCaches;
	CMapObject					mcCaches;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientHolder::Init(void)
{
	PreInit();
	mpCache = NULL;
	mpName = NULL;
	maCaches.Init();
	mcCaches.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientHolder::Class(void)
{
	M_Pointer(mpCache);
	M_Pointer(mpName);
	M_Embedded(maCaches);
	M_Embedded(mcCaches);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientHolder::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A saved class embedding a transient one: its Class() is refused.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientEmbedder : public CObject
{
CONSTRUCTABLE(CTestTransientEmbedder)
DESTRUCTABLE(CTestTransientEmbedder)
public:
	CTestTransientCache		mcCache;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientEmbedder::Init(void)
{
	PreInit();
	mcCache.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientEmbedder::Class(void)
{
	M_Embedded(mcCache);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientEmbedder::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
struct STestTransientObjects
{
	CCodabase*	pcDatabase;
	CSequence*	pcSequence;

	void Init(void)
	{
		pcSequence = CSequenceFactory::Create(TRANSIENT_OBJECTS_DIRECTORY, DS_No);
		pcDatabase = CCodabaseFactory::Create(TRANSIENT_OBJECTS_DIRECTORY, IWT_No, DS_No);
		AssertTrue(pcDatabase->Open());
		ObjectsInit(pcDatabase, pcSequence);
		gcObjects.AddConstructor<CTestTransientHolder>();
		gcObjects.AddConstructor<CTestTransientCache>();
	}

	void Kill(void)
	{
		ObjectsKill(false);
		AssertTrue(pcDatabase->Close());
		SafeKill(pcDatabase);
		SafeKill(pcSequence);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A saved holder's transient objects are written as NULL wherever it
// points to them, and aren't written themselves.  The saved object a
// transient one points at is saved without it as a holder.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsSaveAndLoad(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CTestTransientCache>		pListed;
	Ptr<CTestTransientCache>		pMapped;
	Ptr<CString>					pTarget;
	Ptr<CString>					pKey;
	OIndex							oiCache;
	OIndex							oiListed;
	OIndex							oiMapped;
	OIndex							oiHolder;
	CArrayOIndex					aoiHolders;

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pTarget = ONMalloc<CString>("Target", "target");
	pKey = ONMalloc<CString>("Key", "key");
	pHolder = ONMalloc<CTestTransientHolder>("Holder");
	pCache = OMalloc<CTestTransientCache>(pTarget);
	pListed = OMalloc<CTestTransientCache>(pTarget);
	pMapped = OMalloc<CTestTransientCache>(pTarget);
	AssertTrue(pCache->IsTransient());
	AssertFalse(pHolder->IsTransient());
	AssertTrue(pListed->mpTarget.IsNotNull());
	pHolder->mpCache = pCache;
	pHolder->mpName = pTarget;
	pHolder->maCaches.Add(pListed);
	pHolder->mcCaches.Put(pKey, pMapped);
	pRoot->Add(pHolder);
	oiCache = pCache->GetIndex();
	oiListed = pListed->GetIndex();
	oiMapped = pMapped->GetIndex();
	oiHolder = pHolder->GetIndex();

	//The transient objects are reachable from the root and dirty, but aren't saved, and the flush succeeds.
	AssertTrue(pCache->IsDirty());
	AssertFalse(pCache->NeedsSaving());
	AssertTrue(ObjectsFlush());
	AssertFalse(pHolder->IsDirty());
	AssertTrue(sStore.pcDatabase->Contains("Holder"));
	AssertTrue(sStore.pcDatabase->Contains("Target"));
	AssertFalse(sStore.pcDatabase->Contains(oiCache));
	AssertFalse(sStore.pcDatabase->Contains(oiListed));
	AssertFalse(sStore.pcDatabase->Contains(oiMapped));

	//Target's record has the holder as its only holder: the transient objects pointing at it were written as NULL.
	aoiHolders.Init();
	AssertTrue(gcObjects.GetStoredHeapFroms((CBaseObject*)pTarget.Object(), &aoiHolders));
	AssertSize(1, aoiHolders.NumElements());
	AssertLong(oiHolder, aoiHolders.GetValue(0));
	aoiHolders.Kill();

	pCache = NULL;
	pListed = NULL;
	pMapped = NULL;
	pHolder = NULL;
	pTarget = NULL;
	pKey = NULL;
	pRoot = NULL;
	sStore.Kill();

	//Loaded again, the holder's transient objects are NULL; the saved ones are as they were.
	sStore.Init();
	pHolder = gcObjects.Get<CTestTransientHolder>("Holder");
	AssertTrue(pHolder.IsNotNull());
	AssertTrue(pHolder->mpCache.IsNull());
	AssertString("target", pHolder->mpName->Text());
	AssertSize(1, pHolder->maCaches.NumElements());
	AssertTrue(pHolder->maCaches.Get(0).IsNull());
	pKey = gcObjects.Get<CString>("Key");
	AssertTrue(pHolder->mcCaches.Get(pKey).IsNull());
	pTarget = gcObjects.Get<CString>("Target");
	AssertSize(1, pTarget->NumHeapFroms());
	AssertFalse(pHolder->IsDirty());
	pTarget = NULL;
	pKey = NULL;
	pHolder = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A transient object isn't in the holders lists of the objects it points
// at, so pointing it at a clean stored object, or away from one, leaves
// that object clean.  A saved holder marks it dirty.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsLeaveTargetsClean(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CString>					pTarget;

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pTarget = ONMalloc<CString>("Target", "target");
	pRoot->Add(pTarget);
	pCache = OMalloc<CTestTransientCache>();
	AssertTrue(ObjectsFlush());
	AssertFalse(pTarget->IsDirty());

	pCache->mpTarget = pTarget;
	AssertFalse(pTarget->IsDirty());
	AssertSize(2, pTarget->NumHeapFroms());
	pCache->mpTarget = NULL;
	AssertFalse(pTarget->IsDirty());
	AssertSize(1, pTarget->NumHeapFroms());

	pHolder = OMalloc<CTestTransientHolder>();
	pHolder->mpName = pTarget;
	AssertTrue(pTarget->IsDirty());

	pHolder = NULL;
	pCache = NULL;
	pTarget = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Flush is quiet about a transient object, as there is nothing of it to
// save; saving one directly is an error.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsSaveDirectly(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientCache>		pCache;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pCache = ONMalloc<CTestTransientCache>("Cache");
	pRoot->Add(pCache);
	pCache->miUses = 3;
	AssertTrue(pCache->IsDirty());
	AssertTrue(pCache->Flush());
	AssertTrue(ObjectsFlush());
	AssertFalse(sStore.pcDatabase->Contains("Cache"));

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(gcObjects.ForceSave(pCache.BaseObject()));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "]: it is transient.") != NULL);
	AssertFalse(sStore.pcDatabase->Contains("Cache"));

	pCache = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An embedded object is saved with its container, so a saved class
// can't embed a transient one.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsEmbedded(void)
{
	Ptr<CTestTransientEmbedder>		pEmbedder;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	ObjectsInit();

	StartCapturingLog(&cLog, &sLogConfig);
	pEmbedder = OMalloc<CTestTransientEmbedder>();
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Class [CTestTransientEmbedder] embeds field [mcCache] of transient class [CTestTransientCache]") != NULL);

	pEmbedder = NULL;
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjects(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestTransientObjectsSaveAndLoad();
	TestTransientObjectsLeaveTargetsClean();
	TestTransientObjectsSaveDirectly();
	TestTransientObjectsEmbedded();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

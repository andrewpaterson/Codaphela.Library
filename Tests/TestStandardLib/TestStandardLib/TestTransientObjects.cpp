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
// A transient class embedding a saved one: the embedded object, and the
// collections embedded in it, are transient with their container.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientContainer : public CObject
{
CONSTRUCTABLE(CTestTransientContainer)
DESTRUCTABLE(CTestTransientContainer)
public:
	CTestTransientHolder	mcHolder;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientContainer::Init(void)
{
	PreInit();
	mcHolder.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientContainer::Class(void)
{
	Transient();
	M_Embedded(mcHolder);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientContainer::Free(void)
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

	void Init(EIndexWriteThrough eWriteThrough = IWT_No)
	{
		pcSequence = CSequenceFactory::Create(TRANSIENT_OBJECTS_DIRECTORY, DS_No);
		pcDatabase = CCodabaseFactory::Create(TRANSIENT_OBJECTS_DIRECTORY, eWriteThrough, DS_No);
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
// Flushing or saving a transient object directly is an error; the
// object system's own flush passes it by.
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
	AssertTrue(ObjectsFlush());
	AssertFalse(sStore.pcDatabase->Contains("Cache"));

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(pCache->Flush());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Cannot flush object {") != NULL);
	AssertTrue(strstr(szLog, "}: it is transient.") != NULL);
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
// A write-through database saves each object as a change to it is done
// (CObjects::LogicalDirty), but passes transient objects by: making them,
// pointing at them and changing them logs nothing and saves nothing of
// them, while the saved objects around them are written at once.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsWriteThrough(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CTestTransientCache>		pListed;
	Ptr<CString>					pTarget;
	OIndex							oiCache;
	OIndex							oiListed;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init(IWT_Yes);
	AssertTrue(gcObjects.IsWriteThrough());

	StartCapturingLog(&cLog, &sLogConfig);
	pRoot = ORoot();
	pTarget = ONMalloc<CString>("Target", "target");
	pHolder = ONMalloc<CTestTransientHolder>("Holder");
	pRoot->Add(pHolder);
	pCache = OMalloc<CTestTransientCache>(pTarget);
	pListed = OMalloc<CTestTransientCache>(pTarget);
	pHolder->mpName = pTarget;
	pHolder->mpCache = pCache;
	pHolder->maCaches.Add(pListed);
	pCache->miUses = 2;
	pCache->mpTarget = NULL;
	oiCache = pCache->GetIndex();
	oiListed = pListed->GetIndex();
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertString("", szLog);

	//Written through: the saved objects are in the database, the transient ones aren't.
	AssertTrue(sStore.pcDatabase->Contains("Holder"));
	AssertTrue(sStore.pcDatabase->Contains("Target"));
	AssertFalse(sStore.pcDatabase->Contains(oiCache));
	AssertFalse(sStore.pcDatabase->Contains(oiListed));

	pListed = NULL;
	pCache = NULL;
	pHolder = NULL;
	pTarget = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//Loaded again, the holder's transient objects are NULL.
	sStore.Init(IWT_Yes);
	pHolder = gcObjects.Get<CTestTransientHolder>("Holder");
	AssertTrue(pHolder.IsNotNull());
	AssertTrue(pHolder->mpCache.IsNull());
	AssertSize(1, pHolder->maCaches.NumElements());
	AssertTrue(pHolder->maCaches.Get(0).IsNull());
	AssertString("target", pHolder->mpName->Text());
	pHolder = NULL;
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
// Every object of a transient class has the transient flag, made by an
// allocator or on the stack, and an object embedded in one reads its
// container's.  An object of a saved class hasn't.  Lifetime() says what
// the flag does.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsFlag(void)
{
	Ptr<CTestTransientCache>		pCache;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CTestTransientContainer>	pContainer;
	CChars							szFlags;

	ObjectsInit();

	pCache = OMalloc<CTestTransientCache>();
	AssertTrue(FixBool(pCache->GetFlags() & OBJECT_FLAGS_TRANSIENT));
	AssertTrue(pCache->IsTransient());
	AssertInt(LT_Transient, pCache->Lifetime());
	szFlags.Init();
	pCache->PrintFlags(&szFlags);
	AssertTrue(szFlags.Contains("TRANSIENT"));
	szFlags.Kill();

	pHolder = OMalloc<CTestTransientHolder>();
	AssertFalse(FixBool(pHolder->GetFlags() & OBJECT_FLAGS_TRANSIENT));
	AssertFalse(pHolder->IsTransient());
	AssertInt(LT_Persistent, pHolder->Lifetime());
	AssertFalse(pHolder->maCaches.IsTransient());

	pContainer = OMalloc<CTestTransientContainer>();
	AssertTrue(pContainer->IsTransient());
	AssertTrue(pContainer->mcHolder.IsTransient());
	AssertTrue(pContainer->mcHolder.maCaches.IsTransient());
	AssertTrue(pContainer->mcHolder.mcCaches.IsTransient());
	AssertInt(LT_Transient, pContainer->mcHolder.Lifetime());

	{
		CTestTransientCache		cCache;

		cCache.Init();
		AssertTrue(cCache.IsTransient());
		AssertInt(LT_Transient, cCache.Lifetime());
	}

	pContainer = NULL;
	pHolder = NULL;
	pCache = NULL;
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

	TestTransientObjectsFlag();
	TestTransientObjectsSaveAndLoad();
	TestTransientObjectsLeaveTargetsClean();
	TestTransientObjectsSaveDirectly();
	TestTransientObjectsWriteThrough();
	TestTransientObjectsEmbedded();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

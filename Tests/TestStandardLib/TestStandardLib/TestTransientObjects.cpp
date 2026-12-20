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
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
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
// A saved object holding transient ones through a field, an array and a
// map, each declared so, beside a saved one.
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
	M_TransientPointer(mpCache);  //Made again by the test.
	M_Pointer(mpName);
	M_TransientEmbedded(maCaches);  //Likewise.
	M_TransientEmbedded(mcCaches);  //Likewise.
}


//////////////////////////////////////////////////////////////////////////
//
// The same fields, not declared transient: a transient object held in
// any of them fails the save.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientUndeclared : public CObject
{
CONSTRUCTABLE(CTestTransientUndeclared)
DESTRUCTABLE(CTestTransientUndeclared)
public:
	Ptr<CTestTransientCache>	mpCache;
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
void CTestTransientUndeclared::Init(void)
{
	PreInit();
	mpCache = NULL;
	maCaches.Init();
	mcCaches.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientUndeclared::Class(void)
{
	M_Pointer(mpCache);
	M_Embedded(maCaches);
	M_Embedded(mcCaches);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientUndeclared::Free(void)
{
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
//////////////////////////////////////////////////////////////////////////
//
// A saved class with its own Save and Load, counting each call.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientSaver : public CObject
{
CONSTRUCTABLE(CTestTransientSaver)
DESTRUCTABLE(CTestTransientSaver)
public:
	int32			miValue;
	static int32	siSaves;
	static int32	siLoads;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


int32 CTestTransientSaver::siSaves = 0;
int32 CTestTransientSaver::siLoads = 0;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestTransientSaver::Init(void)
{
	PreInit();
	miValue = 7;
	PostInit();
}


void CTestTransientSaver::Class(void) {}
void CTestTransientSaver::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientSaver::Save(CObjectWriter* pcFile)
{
	siSaves++;
	return pcFile->WriteInt32(miValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientSaver::Load(CObjectReader* pcFile)
{
	siLoads++;
	return pcFile->ReadInt32(&miValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Calls CBaseObject's protected SaveManaged and LoadManaged, as an object
// writer and reader do.  Never made.
//
//////////////////////////////////////////////////////////////////////////
class CTestTransientManaged : public CObject
{
public:
	static bool	CallSave(CBaseObject* pcObject, CObjectWriter* pcWriter);
	static bool	CallLoad(CBaseObject* pcObject, CObjectReader* pcReader);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientManaged::CallSave(CBaseObject* pcObject, CObjectWriter* pcWriter)
{
	bool (CBaseObject::*fSave)(CObjectWriter*) = &CTestTransientManaged::SaveManaged;

	return (pcObject->*fSave)(pcWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestTransientManaged::CallLoad(CBaseObject* pcObject, CObjectReader* pcReader)
{
	bool (CBaseObject::*fLoad)(CObjectReader*) = &CTestTransientManaged::LoadManaged;

	return (pcObject->*fLoad)(pcReader);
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
		gcObjects.AddConstructor<CTestTransientUndeclared>();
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
// Each OT allocator flags its object, each OL one as it is told, and the
// objects embedded in a flagged one are transient with it.  A persistent
// allocation of a transient class is the logged error, and its object
// transient all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsAllocators(void)
{
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CString>					pString;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	ObjectsInit();
	pRoot = ORoot();

	StartCapturingLog(&cLog, &sLogConfig);
	pHolder = OTMalloc<CTestTransientHolder>();
	AssertTrue(pHolder->IsTransient());
	AssertTrue(pHolder->maCaches.IsTransient());
	AssertTrue(pHolder->mcCaches.IsTransient());
	AssertInt(LT_Transient, pHolder->maCaches.Lifetime());

	pString = OTNMalloc<CString>("Named", "named");
	AssertTrue(pString->IsTransient());
	AssertPointer(pString.Object(), gcObjects.Get<CString>("Named").Object());
	pString = OTMallocHeld<CString>(pHolder->mpName, "held");
	AssertTrue(pString->IsTransient());
	AssertPointer(pString.Object(), pHolder->mpName.Object());
	pCache = OTMallocHeldIn<CTestTransientCache>(&pHolder->maCaches);
	AssertTrue(pCache->IsTransient());
	AssertSize(1, pHolder->maCaches.NumElements());
	pString = OTMallocHeldByRoot<CString>("rooted");
	AssertTrue(pString->IsTransient());
	AssertTrue(pString->GetDistToRoot() != UNATTACHED_DIST_TO_ROOT);
	pString = OTMallocNoI<CString>();
	AssertTrue(pString->IsTransient());
	pString->Init("not initialised");
	pString = OTNMallocNoI<CString>("NamedNoI");
	AssertTrue(pString->IsTransient());
	pString->Init("named not initialised");

	AssertTrue(OLMalloc<CString>(LT_Transient, "l")->IsTransient());
	AssertFalse(OLMalloc<CString>(LT_Persistent, "l")->IsTransient());
	AssertTrue(OLNMalloc<CString>(LT_Transient, "LTransient", "l")->IsTransient());
	AssertFalse(OLNMalloc<CString>(LT_Persistent, "LPersistent", "l")->IsTransient());

	AssertFalse(OPMalloc<CString>("p")->IsTransient());
	AssertFalse(OPNMalloc<CString>("PNamed", "p")->IsTransient());
	AssertFalse(OPMallocHeldByRoot<CString>("p")->IsTransient());
	AssertFalse(OPMalloc<CTestTransientHolder>()->maCaches.IsTransient());
	AssertTrue(OTMalloc<CTestTransientCache>()->IsTransient());
	AssertTrue(OLMalloc<CTestTransientCache>(LT_Transient)->IsTransient());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertString("", szLog);

	StartCapturingLog(&cLog, &sLogConfig);
	pCache = OPMalloc<CTestTransientCache>();
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Object of transient class [CTestTransientCache] allocated as persistent.") != NULL);
	AssertTrue(pCache->IsTransient());

	StartCapturingLog(&cLog, &sLogConfig);
	pCache = OLMalloc<CTestTransientCache>(LT_Persistent);
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Object of transient class [CTestTransientCache] allocated as persistent.") != NULL);
	AssertTrue(pCache->IsTransient());

	pCache = NULL;
	pString = NULL;
	pHolder = NULL;
	pRoot = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The old names state no lifetime: an object of a transient class made
// with one is transient with no error, one of a saved class persistent.
// Deleted with them.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsUnstated(void)
{
	Ptr<CTestTransientCache>		pCache;
	Ptr<CString>					pString;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	ObjectsInit();

	StartCapturingLog(&cLog, &sLogConfig);
	pCache = OMalloc<CTestTransientCache>();
	AssertTrue(pCache->IsTransient());
	pCache = ONMalloc<CTestTransientCache>("Cache");
	AssertTrue(pCache->IsTransient());
	pCache = OMallocNoI<CTestTransientCache>();
	AssertTrue(pCache->IsTransient());
	pCache->Init();
	pString = OMalloc<CString>("s");
	AssertFalse(pString->IsTransient());
	pString = OString("s");
	AssertFalse(pString->IsTransient());
	pString = OTString("s");
	AssertTrue(pString->IsTransient());
	pString = OPString("s");
	AssertFalse(pString->IsTransient());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertString("", szLog);

	pString = NULL;
	pCache = NULL;
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object of a saveable class made transient isn't written at its Init
// written through, nor by a flush; UnloadAll frees it and writes nothing;
// flushing it directly is the logged error.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsSaveableClass(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	OIndex							oiHolder;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init(IWT_Yes);
	pRoot = ORoot();
	pHolder = OTMallocHeldByRoot<CTestTransientHolder>();
	oiHolder = pHolder->GetIndex();
	AssertTrue(pHolder->IsTransient());
	AssertFalse(sStore.pcDatabase->Contains(oiHolder));
	pHolder->mpName = OPMallocHeldByRoot<CString>("name");
	AssertTrue(ObjectsFlush());
	AssertFalse(sStore.pcDatabase->Contains(oiHolder));

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(pHolder->Flush());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "}: it is transient.") != NULL);

	pHolder = NULL;
	pRoot = NULL;
	AssertTrue(gcObjects.UnloadAll());
	AssertFalse(sStore.pcDatabase->Contains(oiHolder));
	AssertTrue(gcObjects.Get(oiHolder).IsNull());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A stored object held only by a transient object, killed (so replaced by
// a hollow), loads again when used: the transient holder points at it and
// it is still reachable.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsHoldStored(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pHolder;
	Ptr<CString>					pTarget;

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pTarget = ONMalloc<CString>("Target", "target");
	pRoot->Add(pTarget);
	AssertTrue(ObjectsFlush());
	AssertTrue(sStore.pcDatabase->Contains("Target"));

	pHolder = OTMallocHeldByRoot<CTestTransientHolder>();
	pHolder->mpName = pTarget;
	pRoot->Remove(pTarget);
	AssertTrue(ObjectsFlush());
	AssertSize(1, pTarget->NumHeapFroms());

	pTarget->Kill();
	pTarget = NULL;
	AssertTrue(pHolder->mpName.IsHollow());
	AssertString("target", pHolder->mpName->Text());
	AssertFalse(pHolder->mpName.IsHollow());
	AssertTrue(pHolder->mpName->GetDistToRoot() != UNATTACHED_DIST_TO_ROOT);

	pHolder = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A transient named object is found by name and isn't in the database's
// names.  One named as a stored object is the logged error and NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsNamed(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CString>					pString;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pString = OPNMalloc<CString>("Stored", "stored");
	pRoot->Add(pString);
	pString = OTNMalloc<CString>("Label", "label");
	pRoot->Add(pString);
	AssertTrue(ObjectsFlush());
	AssertTrue(sStore.pcDatabase->Contains("Stored"));
	AssertFalse(sStore.pcDatabase->Contains("Label"));
	AssertPointer(pString.Object(), gcObjects.Get<CString>("Label").Object());

	pString = NULL;
	pRoot = NULL;
	AssertTrue(gcObjects.UnloadAll());

	StartCapturingLog(&cLog, &sLogConfig);
	pString = OTNMalloc<CString>("Stored", "hides it");
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(pString.IsNull());
	AssertTrue(strstr(szLog, "Cannot allocate transient object [Stored]: the database holds an object of that name.") != NULL);
	AssertString("stored", gcObjects.Get<CString>("Stored")->Text());

	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// The first-write check: a new object held by transient objects alone
// (one made with an OP allocator in a transient app) is the logged error
// at the flush and isn't written.  Held by a saved object too, or by the
// root, it is written.  An object with no holder isn't held only by
// transient ones.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsFirstWrite(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientHolder>		pApp;
	Ptr<CString>					pData;
	Ptr<CString>					pLoose;
	OIndex							oiData;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	pApp = OTMallocHeldByRoot<CTestTransientHolder>();
	pData = OPMallocHeld<CString>(pApp->mpName, "data");
	oiData = pData->GetIndex();
	AssertTrue(pData->IsHeldOnlyByTransient());

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(ObjectsFlush());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "] for the first time: every object holding it is transient.") != NULL);
	AssertTrue(strstr(szLog, "of class [CString]") != NULL);
	AssertFalse(sStore.pcDatabase->Contains(oiData));

	pRoot->Add(pData);
	AssertFalse(pData->IsHeldOnlyByTransient());
	AssertTrue(ObjectsFlush());
	AssertTrue(sStore.pcDatabase->Contains(oiData));

	//Stored now: held by the app alone again, it is written as any stored object is.
	pRoot->Remove(pData);
	pData->Append(" changed");
	AssertTrue(pData->IsHeldOnlyByTransient());
	AssertTrue(ObjectsFlush());

	pLoose = OPMalloc<CString>("loose");
	AssertFalse(pLoose->IsHeldOnlyByTransient());

	pLoose = NULL;
	pData = NULL;
	pApp = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	//Written through, an object held by the root before its Init is written at once.
	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
	sStore.Init(IWT_Yes);
	pRoot = ORoot();
	pData = OPMallocHeldByRoot<CString>("through");
	AssertTrue(sStore.pcDatabase->Contains(pData->GetIndex()));
	pData = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// pUndeclared, holding a transient object in one undeclared place, fails
// to save, with the error szError, through the Codabase and a named
// object file.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsAssertUndeclaredFails(STestTransientObjects* psStore, Ptr<CTestTransientUndeclared> pUndeclared, const char* szError)
{
	SLogConfig		sLogConfig;
	CMemoryFile		cLog;
	char			szLog[1024];

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(ObjectsFlush());
	AssertFalse(WriteNamedObjectFile(pUndeclared.BaseObject(), TRANSIENT_OBJECTS_DIRECTORY _FS_ "Undeclared"));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, szError) != NULL);
	AssertFalse(psStore->pcDatabase->Contains("Undeclared"));
}


//////////////////////////////////////////////////////////////////////////
//
// A transient object held through an undeclared field, an undeclared
// collection's member, and a map's key and value each fail the save with
// the error.  The holders lists stay quiet: a stored object a transient
// one points at saves.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsUndeclared(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CTestTransientUndeclared>	pUndeclared;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CString>					pKey;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];
	const char*						szCollectionError;

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
	cFileUtil.TouchDir(TRANSIENT_OBJECTS_DIRECTORY);
	szCollectionError = "only a field declared M_TransientPointer, or a collection declared M_TransientEmbedded, may hold one.";

	sStore.Init();
	pRoot = ORoot();
	pUndeclared = ONMalloc<CTestTransientUndeclared>("Undeclared");
	pRoot->Add(pUndeclared);
	pKey = ONMalloc<CString>("Key", "key");
	pRoot->Add(pKey);
	pCache = OTMalloc<CTestTransientCache>(pKey);

	pUndeclared->mpCache = pCache;
	TestTransientObjectsAssertUndeclaredFails(&sStore, pUndeclared, "its field [mpCache] points at transient object {");
	pUndeclared->mpCache = NULL;

	pUndeclared->maCaches.Add(pCache);
	TestTransientObjectsAssertUndeclaredFails(&sStore, pUndeclared, szCollectionError);
	pUndeclared->maCaches.RemoveAll();

	pUndeclared->mcCaches.Put(pKey, pCache);
	TestTransientObjectsAssertUndeclaredFails(&sStore, pUndeclared, szCollectionError);
	pUndeclared->mcCaches.Remove(pKey);

	pUndeclared->mcCaches.Put(pCache, pKey);
	TestTransientObjectsAssertUndeclaredFails(&sStore, pUndeclared, szCollectionError);
	pUndeclared->mcCaches.Remove(pCache);

	//Emptied, it saves; the key, held by the transient cache too, saves without it.
	StartCapturingLog(&cLog, &sLogConfig);
	AssertTrue(ObjectsFlush());
	AssertTrue(WriteNamedObjectFile(pUndeclared.BaseObject(), TRANSIENT_OBJECTS_DIRECTORY _FS_ "Undeclared"));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertString("", szLog);
	AssertTrue(sStore.pcDatabase->Contains("Undeclared"));
	AssertTrue(sStore.pcDatabase->Contains("Key"));

	pCache = NULL;
	pKey = NULL;
	pUndeclared = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A class's own Save writes a pointer that may be transient with
// WriteTransientPointer: NULL for a transient object.  WritePointer to
// one is the error.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsWriteTransientPointer(void)
{
	Ptr<CTestTransientCache>	pCache;
	Ptr<CString>				pString;
	CObjectWriter				cWriter;
	CMemoryFile					cMemory;
	SLogConfig					sLogConfig;
	CMemoryFile					cLog;
	char						szLog[1024];

	ObjectsInit();
	pCache = OTMalloc<CTestTransientCache>();
	pString = OPMalloc<CString>("s");

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	AssertTrue(cWriter.WriteTransientPointer(pCache));
	AssertTrue(cWriter.WriteTransientPointer(pString));
	AssertTrue(cWriter.WritePointer(pString));

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(cWriter.WritePointer(pCache));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Cannot write a pointer to transient object {") != NULL);

	cMemory.Close();
	cWriter.Kill();
	cMemory.Kill();

	pString = NULL;
	pCache = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The root keeps a transient object it is given in a set of its own,
// never saved: the saved set has only the persistent one, both are found
// and counted, and after UnloadAll the root loads with the persistent one
// and no transient set.  Removing each takes it from its own set, and
// RemoveAll lets the transient set go.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsRoot(void)
{
	CFileUtil						cFileUtil;
	STestTransientObjects			sStore;
	Ptr<CRoot>						pRoot;
	Ptr<CString>					pSaved;
	Ptr<CString>					pTransient;
	Ptr<CString>					pGot;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);

	sStore.Init();
	pRoot = ORoot();
	AssertTrue(pRoot->GetAllTransient().IsNull());
	pSaved = OPNMalloc<CString>("Saved", "saved");
	pTransient = OTNMalloc<CString>("Transient", "transient");
	pRoot->Add(pSaved);
	pRoot->Add(pTransient);

	AssertSize(2, pRoot->NumObjects());
	AssertSize(1, pRoot->GetAll()->NumElements());
	AssertTrue(pRoot->GetAll()->Contains(pSaved));
	AssertFalse(pRoot->GetAll()->Contains(pTransient));
	AssertTrue(pRoot->GetAllTransient().IsNotNull());
	AssertTrue(pRoot->GetAllTransient()->IsTransient());
	AssertTrue(pRoot->GetAllTransient()->Contains(pTransient));
	AssertPointer(pSaved.Object(), pRoot->Get("Saved").Object());
	AssertPointer(pTransient.Object(), pRoot->Get("Transient").Object());
	AssertPointer(pSaved.Object(), pRoot->UnsafeGet(0).Object());
	AssertPointer(pTransient.Object(), pRoot->UnsafeGet(1).Object());
	AssertTrue(pTransient->GetDistToRoot() == pSaved->GetDistToRoot());

	StartCapturingLog(&cLog, &sLogConfig);
	AssertTrue(ObjectsFlush());
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertString("", szLog);
	AssertTrue(sStore.pcDatabase->Contains("Saved"));
	AssertFalse(sStore.pcDatabase->Contains("Transient"));

	pGot = NULL;
	pTransient = NULL;
	pSaved = NULL;
	pRoot = NULL;
	AssertTrue(gcObjects.UnloadAll());

	pRoot = ORoot();
	AssertSize(1, pRoot->NumObjects());
	AssertTrue(pRoot->GetAllTransient().IsNull());
	pGot = pRoot->Get("Saved");
	AssertString("saved", pGot->Text());
	AssertTrue(pRoot->Get("Transient").IsNull());

	//Removing each takes it from its own set.
	pTransient = OTNMalloc<CString>("Transient", "again");
	pRoot->Add(pTransient);
	AssertSize(2, pRoot->NumObjects());
	AssertTrue(pRoot->Remove(pTransient));
	AssertSize(1, pRoot->NumObjects());
	AssertSize(0, pRoot->GetAllTransient()->NumElements());
	AssertFalse(pRoot->Remove(pTransient));
	AssertTrue(pRoot->Remove(pGot));
	AssertSize(0, pRoot->NumObjects());

	//RemoveAll lets the transient set go too, leaving the root and its saved set; the set is made again.
	pRoot->Add(pTransient);
	AssertTrue(pRoot->RemoveAll());
	pTransient = NULL;
	pGot = NULL;
	AssertTrue(pRoot->GetAllTransient().IsNull());
	AssertSize(2, gcObjects.NumMemoryIndexes());
	pRoot->Add(OTMalloc<CString>("more"));
	AssertSize(1, pRoot->GetAllTransient()->NumElements());
	AssertTrue(pRoot->RemoveAll());

	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	sStore.Kill();

	cFileUtil.RemoveDir(TRANSIENT_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// SaveManaged and LoadManaged refuse a transient object, with a logged
// error and its own Save or Load not called: one of a transient class,
// which needs no Save of its own (CTestTransientCache has none), one
// OTMalloc'd of a class with its own, and one embedded in a transient
// object.  Nothing is written.  CPointer::Load refuses one too.  The same
// class made persistent saves and loads.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientObjectsSaveManaged(void)
{
	Ptr<CTestTransientSaver>		pTransient;
	Ptr<CTestTransientSaver>		pPersistent;
	Ptr<CTestTransientCache>		pCache;
	Ptr<CTestTransientContainer>	pContainer;
	CObjectWriter					cWriter;
	CObjectReader					cReader;
	CMemoryFile						cMemory;
	SLogConfig						sLogConfig;
	CMemoryFile						cLog;
	char							szLog[1024];

	ObjectsInit();
	pTransient = OTMalloc<CTestTransientSaver>();
	pPersistent = OPMalloc<CTestTransientSaver>();
	pCache = OTMalloc<CTestTransientCache>();
	pContainer = OTMalloc<CTestTransientContainer>();
	CTestTransientSaver::siSaves = 0;
	CTestTransientSaver::siLoads = 0;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(CTestTransientManaged::CallSave(&pTransient, &cWriter));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Cannot save object {") != NULL);
	AssertTrue(strstr(szLog, "} of class [CTestTransientSaver]: it is transient.") != NULL);
	AssertInt(0, CTestTransientSaver::siSaves);
	AssertLong(0, cMemory.Size());

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(CTestTransientManaged::CallSave(&pCache, &cWriter));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "} of class [CTestTransientCache]: it is transient.") != NULL);

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(CTestTransientManaged::CallSave(&pContainer->mcHolder, &cWriter));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "} of class [CTestTransientHolder]: it is transient.") != NULL);
	AssertLong(0, cMemory.Size());

	AssertTrue(CTestTransientManaged::CallSave(&pPersistent, &cWriter));
	AssertInt(1, CTestTransientSaver::siSaves);
	AssertTrue(cMemory.Size() > 0);
	cWriter.Kill();

	cMemory.Seek(0, EFSO_SET);
	cReader.Init(&cMemory, NULL);
	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(CTestTransientManaged::CallLoad(&pTransient, &cReader));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "Cannot load object {") != NULL);
	AssertTrue(strstr(szLog, "} of class [CTestTransientSaver]: it is transient.") != NULL);
	AssertInt(0, CTestTransientSaver::siLoads);

	StartCapturingLog(&cLog, &sLogConfig);
	AssertFalse(CTestTransientManaged::CallLoad(&pCache, &cReader));
	AssertFalse(pTransient.Load(&cReader));
	StopCapturingLog(&cLog, &sLogConfig, szLog, 1024);
	AssertTrue(strstr(szLog, "} of class [CTestTransientCache]: it is transient.") != NULL);
	AssertTrue(strstr(szLog, "CPointer::Load") != NULL);
	AssertInt(0, CTestTransientSaver::siLoads);

	pPersistent->miValue = 0;
	AssertTrue(CTestTransientManaged::CallLoad(&pPersistent, &cReader));
	AssertInt(1, CTestTransientSaver::siLoads);
	AssertInt(7, pPersistent->miValue);
	cReader.Kill();

	cMemory.Close();
	cMemory.Kill();

	pContainer = NULL;
	pCache = NULL;
	pPersistent = NULL;
	pTransient = NULL;
	ObjectsFlush();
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
	TestTransientObjectsAllocators();
	TestTransientObjectsUnstated();
	TestTransientObjectsSaveableClass();
	TestTransientObjectsHoldStored();
	TestTransientObjectsNamed();
	TestTransientObjectsFirstWrite();
	TestTransientObjectsUndeclared();
	TestTransientObjectsWriteTransientPointer();
	TestTransientObjectsRoot();
	TestTransientObjectsSaveAndLoad();
	TestTransientObjectsLeaveTargetsClean();
	TestTransientObjectsSaveDirectly();
	TestTransientObjectsSaveManaged();
	TestTransientObjectsWriteThrough();
	TestTransientObjectsEmbedded();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

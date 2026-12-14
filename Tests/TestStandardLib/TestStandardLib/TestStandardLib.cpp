#include "BaseLib/LeakDetector.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestStackPointers(void);
void TestPointerLocations(void);
void TestArrayType(void);
void TestArrayUnknown(void);
void TestUnknowns(void);
void TestMapStringUnknown(void);
void TestMapUnknownUnknown(void);
void TestIndexUnknown(void);
void TestSetType(void);
void TestSetUnknown(void);
void TestChannelsAccessor(void);
void TestExternalChannelPadder(void);
void TestChannels(void);
void TestExternalChannels(void);
void TestSingleChannelAccessor(void);
void TestCompressionZLib(void);
void TestActionEvent(void);
void TestMemberCalls(void);
void TestObjectGraphSerialiser(void);
void TestPointer(void);
void TestObjectConverter(void);
void TestObject(void);
void TestObjectStack(void);
void TestObjectStackPointers(void);
void TestReplaceAndRemap(void);
void TestHollowObject(void);
void TestNamedObject(void);
void TestObjectsSimple(void);
void TestLayeredObjects(void);
void TestStoredObjects(void);
void TestRoot(void);
void TestDistToRoot(void);
void TestDistToRootUpdate(void);
void TestDistToStack(void);
void TestObjectGraphWriting(void);
void TestArrayCommonObject(void);
void TestIndexObject(void);
void TestMapObject(void);
void TestParameters(void);
void TestObjectDirty(void);
void TestObjectAllocator(void);
void TestString(void);
void TestStringOverride(void);
void TestClass(void);
void TestChunkFileObjectWriter(void);
void TestObjectReaderChunked(void);
void TestObjectGraphDeserialiser(void);
void TestExternalObjectDeserialiser(void);
void TestObjectReadFailure(void);
void TestCollectionDirty(void);
void TestObjectReaderSimple(void);
void TestObjects(void);
void TestObjectsSpeed(void);
void TestObjectsThreads(void);
void TestObjectsEvictVsKill(void);
void TestDehollowfication(void);
void TestKill(void);
void TestWeakPointer(void);
void TestUsage(void);
void TestArrayObject(void);
void TestSetObject(void);
void TestEmbedded(void);
void TestEmbeddedObjectRemapTos(void);
void TestEmbeddedStackPointers(void);
void TestFreeEmbedded(void);
void TestIndexTreeMemory(void);
void TestIndexedObjects(void);
void TestStackEmbeddedReInit(void);
void TestObjectFree(void);
void TestObjectFreeOrdering(void);
void TestFreeObjects(void);
void TestOrderer(void);
void TestTextDiff(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();
	InitAllocatorDebug(2 MB);
	
	NumberInit();

	TestIndexTreeMemory();
	TestIndexedObjects();
	TestUnknowns();
	TestArrayUnknown();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816 (3.4G on the 65C64).
	TestSetUnknown();
#endif
	TestArrayType();
	TestSetType();
	TestMapStringUnknown();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816; passes given longer.
	TestMapUnknownUnknown();
#endif
	TestIndexUnknown();
	TestMemberCalls();
	TestActionEvent();
	TestParameters();
	TestClass();
	TestDistToRoot();
	TestPointerLocations();
	TestDistToRootUpdate();
	TestDistToStack();
	TestObjectsSimple();
	TestLayeredObjects();
	TestStoredObjects();
	TestRoot();
	TestObjectGraphWriting();
	TestObject();
	TestObjectStack();
	TestPointer();
	TestFreeEmbedded();
	TestStringOverride();
	TestReplaceAndRemap();
	TestHollowObject();
	TestNamedObject();
	TestObjectDirty();
	TestObjectAllocator();
	TestChunkFileObjectWriter();
	TestObjectGraphSerialiser();
	TestObjectReaderSimple();
	TestObjectReaderChunked();
	TestObjectStackPointers();
	TestObjectGraphDeserialiser();
	TestExternalObjectDeserialiser();
	TestObjectReadFailure();
	TestCollectionDirty();
	TestObjectConverter();
	TestObjects();
	TestStackPointers();
	TestDehollowfication();
	TestString();
	TestObjectsEvictVsKill();
	TestUsage();
	TestArrayCommonObject();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 20.0G and 12.7G on the 65C64; they pass given longer.
	TestArrayObject();
	TestSetObject();
#endif
	TestIndexObject();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 9.7G on the 65C64; passes given longer.
	TestMapObject();
#endif
	TestKill();
	TestWeakPointer();
	TestEmbedded();
	TestEmbeddedObjectRemapTos();
	TestEmbeddedStackPointers();
	TestStackEmbeddedReInit();
	TestObjectFree();
	TestObjectFreeOrdering();
	TestFreeObjects();
#ifndef NO_65X	//Times the host's object system (how long from the environment).
	TestObjectsSpeed();
#endif
#ifndef NO_65_THREADS	//Starts threads: on the 65s only on the HCP65's kernal (HCP65's TestStandardLibHCP65).
	TestObjectsThreads();
#endif
	TestOrderer();
	TestTextDiff();
	TestExternalChannels();
	TestExternalChannelPadder();
	TestChannels();
	TestChannelsAccessor();
	TestSingleChannelAccessor();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 5.1G on the 65C64; passes given longer.
	TestCompressionZLib();
#endif

	NumberKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}


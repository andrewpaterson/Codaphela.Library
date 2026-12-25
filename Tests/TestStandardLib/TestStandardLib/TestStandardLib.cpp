#include "BaseLib/LeakDetector.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"
#include "TestLib/TestFiles.h"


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
void TestDescribedObject(void);
void TestObjectSchema(void);
void TestPortableStore(void);
void TestEvolver(void);
void TestGarbageMarks(void);
void TestGarbageCollector(void);
void TestObjectsSimple(void);
void TestLayeredObjects(void);
void TestStoredObjects(void);
void TestCheckpoint(void);
void TestTransientObjects(void);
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
void TestTextMerge(void);


//////////////////////////////////////////////////////////////////////////
//
// The tests, each a call a part can run (TestFiles.h): the HCP65 runs
// them in four parts (HCP65's TestHCP65Lib, StandardLib0 to 3).
//
//////////////////////////////////////////////////////////////////////////
void TestStandardLibCalls(void)
{
	TEST_PART_BEGIN("TestStandardLib");
	TEST_PART(TestIndexTreeMemory());
	TEST_PART(TestIndexedObjects());
	TEST_PART(TestUnknowns());
	TEST_PART(TestArrayUnknown());
	TEST_PART(TestSetUnknown());
	TEST_PART(TestArrayType());
	TEST_PART(TestSetType());
	TEST_PART(TestMapStringUnknown());
	TEST_PART(TestMapUnknownUnknown());
	TEST_PART(TestIndexUnknown());
	TEST_PART(TestMemberCalls());
	TEST_PART(TestActionEvent());
	TEST_PART(TestParameters());
	TEST_PART(TestClass());
	TEST_PART(TestDistToRoot());
	TEST_PART(TestPointerLocations());
	TEST_PART(TestDistToRootUpdate());
	TEST_PART(TestDistToStack());
	TEST_PART(TestObjectsSimple());
	TEST_PART(TestLayeredObjects());
	TEST_PART(TestStoredObjects());
	TEST_PART(TestCheckpoint());
	TEST_PART(TestTransientObjects());
	TEST_PART(TestRoot());
	TEST_PART(TestObjectGraphWriting());
	TEST_PART(TestObject());
	TEST_PART(TestObjectStack());
	TEST_PART(TestPointer());
	TEST_PART(TestFreeEmbedded());
	TEST_PART(TestStringOverride());
	TEST_PART(TestReplaceAndRemap());
	TEST_PART(TestHollowObject());
	TEST_PART(TestNamedObject());
	TEST_PART(TestObjectDirty());
	TEST_PART(TestObjectAllocator());
	TEST_PART(TestChunkFileObjectWriter());
	TEST_PART(TestDescribedObject());
	TEST_PART(TestObjectSchema());
	TEST_PART(TestPortableStore());
	TEST_PART(TestEvolver());
	TEST_PART(TestGarbageMarks());
	TEST_PART(TestGarbageCollector());
	TEST_PART(TestObjectGraphSerialiser());
	TEST_PART(TestObjectReaderSimple());
	TEST_PART(TestObjectReaderChunked());
	TEST_PART(TestObjectStackPointers());
	TEST_PART(TestObjectGraphDeserialiser());
	TEST_PART(TestExternalObjectDeserialiser());
	TEST_PART(TestObjectReadFailure());
	TEST_PART(TestCollectionDirty());
	TEST_PART(TestObjectConverter());
	TEST_PART(TestObjects());
	TEST_PART(TestStackPointers());
	TEST_PART(TestDehollowfication());
	TEST_PART(TestString());
	TEST_PART(TestObjectsEvictVsKill());
	TEST_PART(TestUsage());
	TEST_PART(TestArrayCommonObject());
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 20.0G and 12.7G on the 65C64; they pass given longer.
	TEST_PART(TestArrayObject());
	TEST_PART(TestSetObject());
#endif
	TEST_PART(TestIndexObject());
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it: 9.7G on the 65C64; passes given longer.
	TEST_PART(TestMapObject());
#endif
	TEST_PART(TestKill());
	TEST_PART(TestWeakPointer());
	TEST_PART(TestEmbedded());
	TEST_PART(TestEmbeddedObjectRemapTos());
	TEST_PART(TestEmbeddedStackPointers());
	TEST_PART(TestStackEmbeddedReInit());
	TEST_PART(TestObjectFree());
	TEST_PART(TestObjectFreeOrdering());
	TEST_PART(TestFreeObjects());
#ifndef NO_65X	//Times the host's object system (how long from the environment).
	TEST_PART(TestObjectsSpeed());
#endif
#ifndef NO_65_THREADS	//Starts threads: on the 65s only on the HCP65's kernal (HCP65's TestStandardLibHCP65).
	TEST_PART(TestObjectsThreads());
#endif
	TEST_PART(TestOrderer());
	TEST_PART(TestTextDiff());
	TEST_PART(TestTextMerge());
	TEST_PART(TestExternalChannels());
	TEST_PART(TestExternalChannelPadder());
	TEST_PART(TestChannels());
	TEST_PART(TestChannelsAccessor());
	TEST_PART(TestSingleChannelAccessor());
#ifndef NO_816	//Over the 6G instructions a 65 suite gives it on the W65C816 (2026-12-22); 5.1G on the 65C64.
	TEST_PART(TestCompressionZLib());
#endif
}


static const STestFile gasTestFiles[] =
{
	{ TestStandardLibCalls, "TestStandardLib", true },
};
#define NUM_TEST_FILES	(sizeof(gasTestFiles) / sizeof(gasTestFiles[0]))


//////////////////////////////////////////////////////////////////////////
//
// -part p/n runs every n-th call from the p-th (TestFiles.h).
//
//////////////////////////////////////////////////////////////////////////
static int TestStandardLibMain(int argc, char** argv)
{
	int iResult;

	iResult = TestFilesArguments(argc, argv, "TestStandardLib", gasTestFiles, NUM_TEST_FILES);
	if (iResult >= 0)
	{
		return iResult;
	}

	BreakOnAllocation(0);
	InitTotalStatistics();
	InitAllocatorDebug(2 MB);
	
	NumberInit();
	TestFilesRun(gasTestFiles, NUM_TEST_FILES);
	NumberKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A 65 suite's start calls main with no arguments (TestStandardLib65):
// every call runs.  A program on the HCP65's kernal has them.
//
//////////////////////////////////////////////////////////////////////////
#if defined(__LIBC65__) && !defined(__HCP65_THREADS__)
int __cdecl main(void)
{
	return TestStandardLibMain(0, NULL);
}
#else
int __cdecl main(int argc, char** argv)
{
	return TestStandardLibMain(argc, argv);
}
#endif // __LIBC65__ && !__HCP65_THREADS__

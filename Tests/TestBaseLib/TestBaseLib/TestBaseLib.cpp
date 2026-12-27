#include "BaseLib/LeakDetector.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"
#include "TestLib/TestFiles.h"


void TestPrimitiveTypes(void);
void TestFloatHelper(void);
void TestTypeConverter(void);
void TestAssert(void);
void TestArrayBlock(void);
void TestSafeArrayBlock(void);
void TestArraySizer(void);
void TestArrayTemplatePrimitive(void);
void TestArrayInt(void);
void TestArrayLong(void);
void TestArrayTemplate(void);
void TestArrayTemplatePtr(void);
void TestArrayVoidPtr(void);
void TestLogToString(void);
void TestLogger(void);
void TestMapBlock(void);
void TestMapInt(void);
void TestMapLong(void);
void TestMapPtrPtr(void);
void TestMapString(void);
void TestMapStringIntAndPointer(void);
void TestMap(void);
void TestSetBlock(void);
void TestSet(void);
void TestHashMap(void);
void TestQueue(void);
void TestUnionFind(void);
void TestWorkProgress(void);
void TestBinaryHeap(void);
void TestArrayGrowFails(void);
void TestIndexBlock(void);
void TestIndexAccess(void);
void TestIndexPtr(void);
void TestMapAccess(void);
void TestListBlock(void);
void TestListTemplate(void);
void TestListCharsMinimal(void);
void TestConstructors(void);
void TestConstructorCall(void);
void TestDate(void);
void TestNumbers(void);
void TestArraySparseTemplate(void);
void TestRedBlackTree(void);
void TestUndoStack(void);
void TestTextUndo(void);
void TestTextDocument(void);
void TestTextEditing(void);
void TestTextNavigation(void);
void TestNameMatcher(void);
void TestRegex(void);
void TestTextSearch(void);
void TestLine(void);
void TestArrayBlockSorted(void);
void TestChars(void);
void TestCharsImmutable(void);
void TestRedirectPrintf(void);
void TestStringHelper(void);
void TestCharsHelper(void);
void TestIntVec2(void);
void TestInt16Vec2(void);
void TestInt32Vec2(void);
void TestInt64Vec2(void);
void TestFloat32Vec2(void);
void TestFloat64Vec2(void);
void TestIntVec3(void);
void TestInt16Vec3(void);
void TestInt32Vec3(void);
void TestInt64Vec3(void);
void TestFloat32Vec3(void);
void TestFloat32Bounds(void);
void TestFloat32Box(void);
void TestFloat32Plane(void);
void TestFloat32Sphere(void);
void TestFloat32Symmetric3x3(void);
void TestFloat64SparseMatrix(void);
void TestNoise(void);
void TestFloat32Triangle(void);
void TestFloat32Ray(void);
void TestFloat64Vec3(void);
void TestIntVec4(void);
void TestVecFunctions(void);
void TestDouble4x4(void);
void TestInt16Vec4(void);
void TestInt32Vec4(void);
void TestInt64Vec4(void);
void TestFloat32Vec4(void);
void TestFloat64Vec4(void);
void TestUTF8(void);
void TestUTF16(void);
void TestUnicode(void);
void TestUnicodeWriter(void);
void TestTextPosition(void);
void TestTextParser(void);
void TestTypeParser(void);
void TestEscapeCodes(void);
void TestFileUtil(void);
void TestDirectoryWatcher(void);
void TestSocket(void);
void TestSystemRandom(void);
void TestTextFile(void);
void TestAllocator(void);
void TestMemoryBlock(void);
void TestFreeList(void);
void TestFreeListAllocator(void);
void TestTrueMallocator(void);
void TestBankMallocator(void);
void TestThreadMallocator(void);
void TestNativeThread(void);
void TestErrorTypes(void);
void TestLifeCycle(void);
void TestThreadMallocatorSpeed(void);
void TestIndexTreeNodeMemory(void);
void TestIndexTreeMemory(void);
void TestIndexTreeMemoryIterator(void);
void TestIndexString(void);
void TestGeneralMemory(void);
void TestDataMemory(void);
void TestLinkedList(void);
void TestLinkedListBlock(void);
void TestSafeLinkedListBlock(void);
void TestMutex(void);
void TestSpinLock(void);
void TestSharedMutex(void);
void TestRecursiveLock(void);
void TestSharedLibrary(void);
void TestLinkedListTemplate(void);
void TestLinkedListBlockAligned(void);
void TestListVariable(void);
void TestArrayInt2D(void);
void TestTreeTemplate(void);
void TestMD5File(void);
void TestSha512(void);
void TestMersenneTwister(void);
void TestIntelHex(void);
void TestDiskFile(void);
void TestBufferedFile(void);
void TestMemoryFile(void);
void TestChunkFile(void);
void TestChunkFileFile(void);
void TestChunkFileFileSystem(void);
void TestPackFile(void);
void TestFileIO(void);
void TestDamagedFiles(void);
void TestFileSystem(void);
void TestSorting(void);
void TestIntegerHelper(void);
void TestFileFinder(void);
void TestArrayTemplateEmbedded(void);
void TestArrayTemplateEmbeddedPtr(void);
void TestArrayBit(void);
void TestCSVFileEditable(void);
void TestMemoryAllocator(void);
void TestTrackingAllocator(void);
void TestReuseAllocator(void);
void TestCountingAllocator(void);
void TestCircularMemoryList(void);
void TestMemoryStack(void);
void TestMemoryCache(void);
void TestMemoryQueue(void);
void TestScratchPad(void);
void TestScratchPadAllocator(void);
void TestTemporaryMemory(void);
void TestStackMemoryCompilation(void);
void TestCSVFileImmutable(void);
void TestIndexTreeDataOrderer(void);
void TestIndexTreeMemoryConfig(void);
void TestDataTypesIO(void);
void TestGlobalDataTypesIO(void);
void TestFloatHelper(void);
void TestIntegerHelper(void);
void TestFixedPoint(void);
void TestPropertiesFile(void);
void TestJSONDocument(void);
void TestJSONWriter(void);
void TestYAMLParser(void);
void TestBaseParser(void);
void TestXMLParser(void);
void TestXMLFile(void);
void TestXMLWriter(void);
void TestRecentFiles(void);
void TestQuaternion(void);
void TestLogFile(void);
void TestDurableFile(void);
void TestDurableSet(void);
void TestDurableFileController(void);
void TestIndexTreeMemory(void);
void TestIndexTreeFile(void);
void TestIndexTreeFileDataOrderer(void);
void TestIndexTreeFileCallback(void);
void TestIndexTreeTemplateFile(void);
void TestIndexTreeWriter(void);
void TestIndexedFile(void);
void TestIndexTreeFileIterator(void);
void TestIndexedFiles(void);
void TestIndexTreeNodeFile(void);
void TestIndexedData(void);
void TestSequence(void);
void TestFunctionCaller(void);
void TestNumber(void);
void TestFloatPrinter(void);
void TestCalculator(void);
void TestFiles(void);
void TestPackFilesPacker(void);
void TestIndexedFilesEvicting(void);
void TestIndexTreeEvicting(void);
void TestIndexTreeAccess(void);
void TestNamedIndexes(void);
void TestNamedIndexedData(void);
void TestIndexTreeFileKeyDiagnosticCallback(void);
void TestCodabase(void);
void TestCodabaseFormat(void);
void TestLayeredConnection(void);
void TestWriteTransaction(void);
void TestReadTransaction(void);
void TestTransactionConcurrency(void);
void TestSealedCommit(void);
void TestMemoryDrive(void);
void TestFatCache(void);
void TestFat32(void);
void TestFat16(void);
void TestFatFormat(void);
void TestFatImageFile(void);
void TestImageFileDrive(void);
void TestFatBench(void);
void TestFatStress(void);
void TestFat32Bugs(void);
void TestFatFaults(void);


//////////////////////////////////////////////////////////////////////////
//
// The tests, each a call a part can run (TestFiles.h): the HCP65 runs
// them in parts (HCP65's TestHCP65Lib, BaseLib0 on).
//
//////////////////////////////////////////////////////////////////////////
void TestBaseLibCalls(void)
{
	TEST_PART_BEGIN("TestBaseLib");
	TEST_PART(TestAssert());
	TEST_PART(TestPrimitiveTypes());
	TEST_PART(TestIntegerHelper());
	TEST_PART(TestFloatHelper());
	TEST_PART(TestFixedPoint());
	TEST_PART(TestStringHelper());
	TEST_PART(TestTypeConverter());
	TEST_PART(TestArrayBlock());
	TEST_PART(TestSafeArrayBlock());
	TEST_PART(TestArrayInt());
	TEST_PART(TestArrayLong());
	TEST_PART(TestArrayInt2D());
	TEST_PART(TestArrayTemplatePtr());
	TEST_PART(TestArrayVoidPtr());
	TEST_PART(TestArrayTemplatePrimitive());
	TEST_PART(TestArrayBlockSorted());
	TEST_PART(TestArraySizer());
	TEST_PART(TestChars());
	TEST_PART(TestCharsImmutable());
	TEST_PART(TestRedirectPrintf());
	TEST_PART(TestLogToString());
	TEST_PART(TestLogger());
	TEST_PART(TestIntegerHelper());
#ifndef NO_65X	//Hundreds of millions of instructions natively, far too many to simulate.
	TEST_PART(TestNumber());
#endif
	TEST_PART(TestFloatHelper());
	TEST_PART(TestIntVec2());
	TEST_PART(TestInt16Vec2());
	TEST_PART(TestInt32Vec2());
	TEST_PART(TestInt64Vec2());
	TEST_PART(TestFloat32Vec2());
	TEST_PART(TestFloat64Vec2());
	TEST_PART(TestIntVec3());
	TEST_PART(TestInt16Vec3());
	TEST_PART(TestInt32Vec3());
	TEST_PART(TestInt64Vec3());
	TEST_PART(TestFloat32Vec3());
	TEST_PART(TestFloat64Vec3());
	TEST_PART(TestFloat32Bounds());
	TEST_PART(TestFloat32Box());
	TEST_PART(TestFloat32Plane());
	TEST_PART(TestFloat32Sphere());
	TEST_PART(TestFloat32Symmetric3x3());
	TEST_PART(TestFloat64SparseMatrix());
	TEST_PART(TestNoise());
	TEST_PART(TestFloat32Triangle());
	TEST_PART(TestFloat32Ray());
	TEST_PART(TestIntVec4());
	TEST_PART(TestVecFunctions());
	TEST_PART(TestDouble4x4());
	TEST_PART(TestInt16Vec4());
	TEST_PART(TestInt32Vec4());
	TEST_PART(TestInt64Vec4());
	TEST_PART(TestFloat32Vec4());
	TEST_PART(TestFloat64Vec4());
	TEST_PART(TestMapBlock());
	TEST_PART(TestMapString());
	TEST_PART(TestMapStringIntAndPointer());
	TEST_PART(TestMapInt());
	TEST_PART(TestMapLong());
	TEST_PART(TestMapPtrPtr());
	TEST_PART(TestMap());
	TEST_PART(TestSetBlock());
	TEST_PART(TestSet());
	TEST_PART(TestHashMap());
	TEST_PART(TestQueue());
	TEST_PART(TestUnionFind());
	TEST_PART(TestWorkProgress());
	TEST_PART(TestBinaryHeap());
	TEST_PART(TestArrayGrowFails());
	TEST_PART(TestMapAccess());
	TEST_PART(TestListBlock());
	TEST_PART(TestListTemplate());
	TEST_PART(TestListCharsMinimal());
#ifndef NO_816	//Allocates more than the W65C816's 16MB (24 bit addresses) holds.
	TEST_PART(TestListVariable());
#endif
	TEST_PART(TestTreeTemplate());
	TEST_PART(TestConstructors());
	TEST_PART(TestConstructorCall());
	TEST_PART(TestAllocator());
	TEST_PART(TestFreeList());
	TEST_PART(TestFreeListAllocator());
	TEST_PART(TestTrueMallocator());
	TEST_PART(TestBankMallocator());
#ifndef NO_65X	//CThreadMallocator isn't built for the 65 (its malloc is a CTrueMallocator alone).
	TEST_PART(TestThreadMallocator());
	TEST_PART(TestThreadMallocatorSpeed());
#endif
	TEST_PART(TestCharsHelper());
	TEST_PART(TestUTF8());
	TEST_PART(TestUTF16());
	TEST_PART(TestUnicode());
	TEST_PART(TestUnicodeWriter());
	TEST_PART(TestEscapeCodes());
	TEST_PART(TestTextPosition());
	TEST_PART(TestTextParser());
	TEST_PART(TestTypeParser());
	TEST_PART(TestDate());
	TEST_PART(TestNumbers());
	TEST_PART(TestArrayTemplate());
	TEST_PART(TestArraySparseTemplate());
	TEST_PART(TestRedBlackTree());
	TEST_PART(TestUndoStack());
	TEST_PART(TestTextUndo());
	TEST_PART(TestTextDocument());
	TEST_PART(TestTextEditing());
	TEST_PART(TestTextNavigation());
	TEST_PART(TestNameMatcher());
	TEST_PART(TestRegex());
	TEST_PART(TestTextSearch());
	TEST_PART(TestLine());
	TEST_PART(TestMemoryFile());
	TEST_PART(TestDiskFile());
	TEST_PART(TestBufferedFile());
	TEST_PART(TestMD5File());
	TEST_PART(TestSha512());
	TEST_PART(TestMersenneTwister());
	TEST_PART(TestIntelHex());
	TEST_PART(TestSorting());
	TEST_PART(TestArrayBit());
	TEST_PART(TestArrayTemplateEmbedded());
	TEST_PART(TestArrayTemplateEmbeddedPtr());
	TEST_PART(TestLinkedList());
	TEST_PART(TestMutex());
	TEST_PART(TestSpinLock());
	TEST_PART(TestSharedMutex());
	TEST_PART(TestRecursiveLock());
	TEST_PART(TestSharedLibrary());
	TEST_PART(TestLinkedListBlock());
	TEST_PART(TestSafeLinkedListBlock());
	TEST_PART(TestLinkedListTemplate());
	TEST_PART(TestLinkedListBlockAligned());
	TEST_PART(TestCSVFileEditable());
	TEST_PART(TestGeneralMemory());
	TEST_PART(TestDataMemory());
	TEST_PART(TestMemoryAllocator());
	TEST_PART(TestCountingAllocator());
	TEST_PART(TestTrackingAllocator());
	TEST_PART(TestReuseAllocator());
	TEST_PART(TestScratchPad());
	TEST_PART(TestScratchPadAllocator());
	TEST_PART(TestCircularMemoryList());
	TEST_PART(TestMemoryStack());
	TEST_PART(TestMemoryCache());
	TEST_PART(TestMemoryQueue());
	TEST_PART(TestMemoryBlock());
#ifndef NO_65X	//Expects a bigger block malloc'ed after free elsewhere; Libc65 joins the freed block to what follows.
	TEST_PART(TestTemporaryMemory());
#endif
	TEST_PART(TestStackMemoryCompilation());
	TEST_PART(TestFileUtil());
#ifndef NO_65X	//The host's notifications of folders changing; the 65s have none.
	TEST_PART(TestDirectoryWatcher());
#endif
#ifndef NO_65X	//Sockets and the system's random source are the host's.
	TEST_PART(TestSocket());
	TEST_PART(TestSystemRandom());
#endif
	TEST_PART(TestTextFile());
	TEST_PART(TestFileFinder());
	TEST_PART(TestChunkFile());
	TEST_PART(TestChunkFileFile());
	TEST_PART(TestPackFile());
	TEST_PART(TestFileIO());
	TEST_PART(TestDamagedFiles());
	TEST_PART(TestFileSystem());
	TEST_PART(TestChunkFileFileSystem());
	TEST_PART(TestCSVFileImmutable());
	TEST_PART(TestDataTypesIO());
	TEST_PART(TestGlobalDataTypesIO());
	TEST_PART(TestIndexAccess());
	TEST_PART(TestIndexTreeNodeMemory());
	TEST_PART(TestIndexTreeMemoryIterator());
	TEST_PART(TestIndexTreeMemory());
	TEST_PART(TestIndexBlock());
	TEST_PART(TestIndexString());
	TEST_PART(TestIndexTreeDataOrderer());
	TEST_PART(TestIndexTreeMemoryConfig());
	TEST_PART(TestIndexPtr());
	TEST_PART(TestCalculator());

	NumberInit();	//In every part: the calls from here on use the numbers.

	TEST_PART(TestPropertiesFile());
	TEST_PART(TestBaseParser());
	TEST_PART(TestJSONDocument());
	TEST_PART(TestJSONWriter());
	TEST_PART(TestYAMLParser());
	TEST_PART(TestXMLParser());
	TEST_PART(TestXMLFile());
	TEST_PART(TestXMLWriter());
	TEST_PART(TestRecentFiles());
	TEST_PART(TestQuaternion());
#ifndef NO_65X	//Hundreds of millions of instructions natively, far too many to simulate.
	TEST_PART(TestFloatPrinter());
#endif
	TEST_PART(TestFunctionCaller());
	TEST_PART(TestLogFile());
	TEST_PART(TestDurableSet());
	TEST_PART(TestDurableFile());
	TEST_PART(TestDurableFileController());
	TEST_PART(TestFiles());
	TEST_PART(TestPackFilesPacker());
	TEST_PART(TestIndexedFile());
	TEST_PART(TestIndexedFiles());
	TEST_PART(TestIndexTreeMemory());
	TEST_PART(TestIndexTreeNodeFile());
	TEST_PART(TestIndexTreeFile());
	TEST_PART(TestIndexTreeFileDataOrderer());
	TEST_PART(TestIndexTreeFileCallback());
	TEST_PART(TestIndexTreeFileIterator());
	TEST_PART(TestIndexTreeTemplateFile());
	TEST_PART(TestIndexTreeWriter());
	TEST_PART(TestIndexTreeEvicting());
	TEST_PART(TestIndexedFilesEvicting());
	TEST_PART(TestIndexedData());
	TEST_PART(TestSequence());
	TEST_PART(TestNamedIndexes());
#ifndef NO_65X	//Hundreds of millions of instructions natively, far too many to simulate.
	TEST_PART(TestNamedIndexedData());
#endif
	TEST_PART(TestIndexTreeFileKeyDiagnosticCallback());
#ifndef NO_65X	//TestIndexTreeAccess: billions of instructions natively.  TestCodabase: threads.
	TEST_PART(TestIndexTreeAccess());
	TEST_PART(TestCodabase());
#endif
	TEST_PART(TestCodabaseFormat());
	TEST_PART(TestLayeredConnection());
	TEST_PART(TestErrorTypes());
	TEST_PART(TestLifeCycle());
#ifndef NO_65_THREADS	//Threads: only on the HCP65's kernal.
	TEST_PART(TestNativeThread());
	TEST_PART(TestWriteTransaction());
	TEST_PART(TestReadTransaction());
	TEST_PART(TestTransactionConcurrency());
	TEST_PART(TestSealedCommit());
#endif
	TEST_PART(TestMemoryDrive());
	TEST_PART(TestFatCache());
#ifndef NO_65X	//Billions of instructions natively, far too many to simulate.
	TEST_PART(TestFat32());
#endif
	TEST_PART(TestFat16());
	TEST_PART(TestFatFaults());
	TEST_PART(TestFatFormat());
#ifndef NO_65X	//Disk image files (FatImageFile's 8MB); private, run with TEST_PROJECT65_ONLY.
	TEST_PART(TestImageFileDrive());
	TEST_PART(TestFatImageFile());
	TEST_PART(TestFatBench());
#endif
#ifndef NO_65X	//14G cycles on the 65C64, 44G on the W65C816; billions of instructions natively.
	TEST_PART(TestFat32Bugs());
	TEST_PART(TestFatStress());
#endif
}


static const STestFile gasTestFiles[] =
{
	{ TestBaseLibCalls, "TestBaseLib", true },
};
#define NUM_TEST_FILES	(sizeof(gasTestFiles) / sizeof(gasTestFiles[0]))


//////////////////////////////////////////////////////////////////////////
//
// -part p/n runs every n-th call from the p-th (TestFiles.h).
//
//////////////////////////////////////////////////////////////////////////
static int TestBaseLibMain(int argc, char** argv)
{
	int iResult;

	iResult = TestFilesArguments(argc, argv, "TestBaseLib", gasTestFiles, NUM_TEST_FILES);
	if (iResult >= 0)
	{
		return iResult;
	}

	BreakOnAllocation(0);
	InitTotalStatistics();
	InitAllocatorDebug(1 MB);

	TestFilesRun(gasTestFiles, NUM_TEST_FILES);
	NumberKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A 65 suite's start calls main with no arguments (TestBaseLib65): every
// call runs.  A program on the HCP65's kernal has them.
//
//////////////////////////////////////////////////////////////////////////
#if defined(__LIBC65__) && !defined(__HCP65_THREADS__)
int __cdecl main(void)
{
	return TestBaseLibMain(0, NULL);
}
#else
int __cdecl main(int argc, char** argv)
{
	return TestBaseLibMain(argc, argv);
}
#endif // __LIBC65__ && !__HCP65_THREADS__


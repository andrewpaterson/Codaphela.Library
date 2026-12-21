#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "EmbeddedObjectTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeEmbeddedFlags(void)
{
	ObjectsInit();
	gcObjects.AddConstructor<CEmbeddedComplex>();
	gcObjects.AddConstructor<CEmbeddedTest>();
	
	Ptr<CEmbeddedComplex>	pComplex;

	AssertLong(0, gcObjects.NumMemoryIndexes());

	pComplex = OPMalloc<CEmbeddedComplex>();
	AssertLong(1, gcObjects.NumMemoryIndexes());

	pComplex->Add(OPMalloc<CEmbeddedTest>());
	AssertLong(2, gcObjects.NumMemoryIndexes());

	pComplex = NULL;
	AssertLong(0, gcObjects.NumMemoryIndexes());

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeEmbedded(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestFreeEmbeddedFlags();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}


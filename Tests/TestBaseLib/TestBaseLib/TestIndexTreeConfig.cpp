#include "BaseLib/IndexTreeMemory.h"
#include "BaseLib/IndexTreeMemoryAccess.h"
#include "BaseLib/IndexTreeConfig.h"
#include "BaseLib/CreationDataOrderer.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/LocalMallocatorConstructors.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigGlobalMallocatorReading(void)
{
	CIndexTreeMemory					cIndexTree;
	CIndexTreeMemoryAccess				cAccess;
	CLifeInit<CIndexTreeDataOrderer>	cOrderer;
	CFileBasic							cConfigFile;
	bool								bResult;
	CFileUtil							cFileUtil;
	CFileBasic							cTreeFile;
	CIndexTreeMemoryConfig				cTreeConfig;
	CLifeInit<CMallocator>				cMallocator;

	cMallocator.Init(&gcMemoryAllocator, false, false);
	cOrderer = CCreationDataOrderer::Create();

	cIndexTree.Init(cMallocator, IKR_Yes, 512, 8, cOrderer);
	cAccess.Init(&cIndexTree);

	cFileUtil.MakeDir("Output" _FS_ "IndexTreeConfig1");
	cConfigFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig1" _FS_ "Tree.cfg"));
	cConfigFile.Open(EFM_ReadWrite_Create);
	bResult = cIndexTree.WriteConfig(&cConfigFile);
	AssertTrue(bResult);
	cConfigFile.Close();
	cConfigFile.Kill();

	cAccess.PutStringChar("0000", 'a');
	cAccess.PutStringChar("0100", 'b');
	cAccess.PutStringChar("0010", 'c');
	cAccess.PutStringChar("0110", 'd');

	cTreeFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig1" _FS_ "Tree.dat"));
	cTreeFile.Open(EFM_ReadWrite_Create);
	bResult = cIndexTree.Write(&cTreeFile);
	AssertTrue(bResult);
	cTreeFile.Close();
	cTreeFile.Kill();

	cIndexTree.Kill();
	cAccess.Kill();

	cConfigFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig1" _FS_ "Tree.cfg"));
	cConfigFile.Open(EFM_Read);
	bResult = cTreeConfig.Init(&cConfigFile);
	AssertTrue(bResult);
	cConfigFile.Close();
	cConfigFile.Kill();

	cIndexTree.Init(&cTreeConfig, &cIndexTree, &cIndexTree, NULL);
	cIndexTree.Kill();

	cTreeFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig1" _FS_ "Tree.dat"));
	cTreeFile.Open(EFM_Read);
	bResult = cIndexTree.Read(&cTreeFile);
	AssertTrue(bResult);
	cTreeFile.Close();
	cTreeFile.Kill();

	cIndexTree.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "IndexTreeConfig1");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigLocalMallocatorReading(void)
{
	CIndexTreeMemory					cIndexTree;
	CIndexTreeMemoryAccess				cAccess;
	CLifeInit<CIndexTreeDataOrderer>	cOrderer;
	CFileBasic							cConfigFile;
	bool								bResult;
	CFileUtil							cFileUtil;
	CFileBasic							cTreeFile;
	CIndexTreeMemoryConfig				cTreeConfig;
	CLifeInit<CMallocator>				cMallocator;

	cMallocator = CMemoryAllocator::Create();
	cOrderer = CCreationDataOrderer::Create();

	cIndexTree.Init(cMallocator, IKR_Yes, 512, 8, cOrderer);
	cAccess.Init(&cIndexTree);

	cFileUtil.MakeDir("Output" _FS_ "IndexTreeConfig2");
	cConfigFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig2" _FS_ "Tree.cfg"));
	cConfigFile.Open(EFM_ReadWrite_Create);
	bResult = cIndexTree.WriteConfig(&cConfigFile);
	AssertTrue(bResult);
	cConfigFile.Close();
	cConfigFile.Kill();

	cAccess.PutStringChar("0000", 'a');
	cAccess.PutStringChar("0100", 'b');
	cAccess.PutStringChar("0010", 'c');
	cAccess.PutStringChar("0110", 'd');

	cTreeFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig2" _FS_ "Tree.dat"));
	cTreeFile.Open(EFM_ReadWrite_Create);
	//Write writes out the Config into the Tree.dat file.
	bResult = cIndexTree.Write(&cTreeFile);
	AssertTrue(bResult);
	cTreeFile.Close();
	cTreeFile.Kill();

	cIndexTree.Kill();
	cAccess.Kill();

	cConfigFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig2" _FS_ "Tree.cfg"));
	cConfigFile.Open(EFM_Read);
	bResult = cTreeConfig.Init(&cConfigFile);
	AssertTrue(bResult);
	cConfigFile.Close();
	cConfigFile.Kill();

	cIndexTree.Init(&cTreeConfig, &cIndexTree, &cIndexTree, NULL);
	cTreeConfig.Kill();
	cIndexTree.Kill();

	cTreeFile.Init(DiskFile("Output" _FS_ "IndexTreeConfig2" _FS_ "Tree.dat"));
	cTreeFile.Open(EFM_Read);
	//Read reads in the config embedded in the Tree.dat file.
	bResult = cIndexTree.Read(&cTreeFile);
	AssertTrue(bResult);
	cTreeFile.Close();
	cTreeFile.Kill();

	cIndexTree.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "IndexTreeConfig2");
}


//A config that reads only its key order, which Init and Read do on the way to the rest.
class CTestKeyReverseConfig : public CIndexTreeMemoryConfig
{
public:
	EIndexKeyReverse TestReadKeyReverse(CFileReader* pcFileReader) { return ReadKeyReverse(pcFileReader); }
};


//////////////////////////////////////////////////////////////////////////
//
// A name in a damaged file may say it is longer than the file, be empty, or
// have no zero at its end.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigDamagedNames(void)
{
	CTestKeyReverseConfig	cConfig;
	CFileBasic				cFile;
	SLogConfig				sLogConfig;
	size					i;
	char					acNoZero[40];
	lsize					auiLengths[4] = { 0, 7, 40, (lsize)1 << 30 };
	CIndexTreeDataOrderer*	pcDataOrderer;

	memset(acNoZero, 'A', sizeof(acNoZero));
	memcpy(acNoZero, "IKR_Yes", 7);
	sLogConfig = gcLogger.SetSilent();
	for (i = 0; i < 4; i++)
	{
		cFile.Init(MemoryFile());
		AssertTrue(cFile.Open(EFM_ReadWrite_Create));
		AssertTrue(cFile.WriteSize(auiLengths[i]));
		AssertTrue(cFile.WriteData(acNoZero, sizeof(acNoZero)));

		//The seven characters alone are the name, whether or not a zero was written after them.
		AssertTrue(cFile.Seek(0, EFSO_SET));
		AssertInt((i == 1) ? IKR_Yes : IKR_Unknown, cConfig.TestReadKeyReverse(&cFile));
		AssertTrue(cFile.Seek(0, EFSO_SET));
		//No name is no orderer; one that is wrong is an error.
		AssertBool(i == 0, gcDataOrderers.Read(&cFile, &pcDataOrderer));
		AssertNull(pcDataOrderer);
		AssertTrue(cFile.Close());
		cFile.Kill();
	}
	gcLogger.SetConfig(&sLogConfig);
}


//A local mallocator that counts its kills.
class CTestConfigMallocator : public CMemoryAllocator
{
CONSTRUCTABLE(CTestConfigMallocator)
public:
	static int	miKills;

	void	Kill(void) override
	{
		miKills++;
		CMemoryAllocator::Kill();
	}
};


int	CTestConfigMallocator::miKills = 0;


//////////////////////////////////////////////////////////////////////////
//
// The local mallocator read is killed and freed when what follows it can't be read.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigBadKeyReverse(void)
{
	CIndexTreeMemoryConfig	cConfig;
	CTestConfigMallocator	cMallocator;
	CFileBasic				cFile;
	SLogConfig				sLogConfig;

	gcMallocators.Add(gcConstructors.Add<CTestConfigMallocator>());
	cMallocator.CMemoryAllocator::Init();
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(gcMallocators.Write(&cFile, &cMallocator));
	AssertTrue(cFile.WriteString("Neither"));
	AssertTrue(cFile.Seek(0, EFSO_SET));

	CTestConfigMallocator::miKills = 0;
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cConfig.Read(&cFile));
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(1, CTestConfigMallocator::miKills);

	AssertTrue(cFile.Close());
	cFile.Kill();
	cMallocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree whose orderer's name is damaged isn't read as one with no orderer.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigBadOrderer(void)
{
	CIndexTreeMemory	cIndex;
	CFileBasic			cFile;
	CMemoryFile*		pcMemoryFile;
	SLogConfig			sLogConfig;
	char*				szName;
	lsize				i;
	bool				bResult;

	cIndex.Init(IKR_No, LifeAlloc<CAccessDataOrderer, CIndexTreeDataOrderer>());
	AssertNotNull(cIndex.Put((uint8*)"Key", 3, "Data", 5));
	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cIndex.Write(&cFile));
	cIndex.Kill();

	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertTrue(cIndex.Read(&cFile));
	AssertSize(1, cIndex.NumElements());
	AssertNotNull(cIndex.GetDataOrderer());
	cIndex.Kill();

	szName = NULL;
	for (i = 0; i + 18 < pcMemoryFile->GetBufferSize(); i++)
	{
		if (memcmp((char*)pcMemoryFile->GetBufferPointer() + i, "CAccessDataOrderer", 18) == 0)
		{
			szName = (char*)pcMemoryFile->GetBufferPointer() + i;
		}
	}
	AssertNotNull(szName);
	szName[1] = 'a';

	AssertTrue(cFile.Seek(0, EFSO_SET));
	sLogConfig = gcLogger.SetSilent();
	bResult = cIndex.Read(&cFile);
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bResult);
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The orderers may be initialised again without the memory, and aren't valid\nwhile they are killed.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfigOrderersAgain(void)
{
	CFileBasic				cFile;
	SLogConfig				sLogConfig;
	CIndexTreeDataOrderer*	pcDataOrderer;

	DataOrderersKill();
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(DataOrderersValidate());
	gcLogger.SetConfig(&sLogConfig);
	DataOrderersInit(&gcConstructors, &gcDataOrderers);
	AssertTrue(DataOrderersValidate());

	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cFile.WriteString("CCreationDataOrderer"));
	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertTrue(gcDataOrderers.Read(&cFile, &pcDataOrderer));
	AssertNotNull(pcDataOrderer);
	AssertString("CCreationDataOrderer", pcDataOrderer->ClassName());
	free(pcDataOrderer);
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeMemoryConfig(void)
{
	BeginTests();
	MemoryInit();
	LocalMallocatorsInit(&gcConstructors, &gcMallocators);
	DataOrderersInit();

	TestIndexTreeMemoryConfigLocalMallocatorReading();
	TestIndexTreeMemoryConfigGlobalMallocatorReading();
	TestIndexTreeMemoryConfigDamagedNames();
	TestIndexTreeMemoryConfigBadKeyReverse();
	TestIndexTreeMemoryConfigBadOrderer();
	TestIndexTreeMemoryConfigOrderersAgain();

	DataOrderersKill();
	MemoryKill();
	TestStatistics();
}


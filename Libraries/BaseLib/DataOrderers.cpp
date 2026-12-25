#include "GlobalMemory.h"
#include "Logger.h"
#include "LogString.h"
#include "ModificationDataOrderer.h"
#include "AccessDataOrderer.h"
#include "CreationDataOrderer.h"
#include "DataOrderers.h"


CDataOrderers	gcDataOrderers;
bool			gbDataOrderers = false;

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataOrderers::Init(void)
{
	mmszClasses.Init(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDataOrderers::Kill(void)
{
	mmszClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataOrderers::Add(CIndexTreeDataOrderer* pcMalloc)
{
	char* sz;

	sz = (char*)(pcMalloc->ClassName());
	if (mmszClasses.Get(sz))
	{
		return gcLogger.Error2(__METHOD__, " A mallocator named [", sz, "] already exists.", NULL);
	}

	mmszClasses.Put(sz, &pcMalloc);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataOrderers::Read(CFileReader* pcFileReader, CIndexTreeDataOrderer** ppcDataOrderer)
{
	char						szName[1024];
	CIndexTreeDataOrderer**		ppcPrototype;
	const char*					szClassName;

	*ppcDataOrderer = NULL;
	if (!MemoryValidate() || !DataOrderersValidate())
	{
		return false;
	}

	if (!pcFileReader->ReadString(szName, sizeof(szName)))
	{
		return gcLogger.Error2(__METHOD__, " Could not read data orderer name.", NULL);
	}

	if (StrEmpty(szName))
	{
		return true;
	}

	ppcPrototype = mmszClasses.Get(szName);
	if (!ppcPrototype)
	{
		return gcLogger.Error2(__METHOD__, " Could not find data orderer named [", szName, "].", NULL);
	}

	szClassName = (*ppcPrototype)->ClassName();
	*ppcDataOrderer = (CIndexTreeDataOrderer*)gcConstructors.Construct(szClassName);
	if (!*ppcDataOrderer)
	{
		return gcLogger.Error2(__METHOD__, " Could not construct data orderer [", szClassName, "].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDataOrderers::Write(CFileWriter* pcFileWriter, CIndexTreeDataOrderer* pcDataOrderer)
{
	if (!MemoryValidate() || !DataOrderersValidate())
	{
		return false;
	}

	if (pcDataOrderer == NULL)
	{
		if (!pcFileWriter->WriteString(""))
		{
			return gcLogger.Error2(__METHOD__, " Could not write NULL data orderer.", NULL);
		}
	}
	else
	{
		if (!pcFileWriter->WriteString(pcDataOrderer->ClassName()))
		{
			return gcLogger.Error2(__METHOD__, " Could not write data orderer name [", pcDataOrderer->ClassName(), "].", NULL);
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataOrderersInit(void)
{
	DataOrderersInit(&gcConstructors, &gcDataOrderers);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataOrderersInit(CConstructors* pcConstructors, CDataOrderers* pcDataOrderers)
{
	CAccessDataOrderer*			pcAccessDataOrderer;
	CModificationDataOrderer*	pcModificationDataOrderer;
	CCreationDataOrderer*		pcCreationDataOrderer;

	gcDataOrderers.Init();

	pcAccessDataOrderer = pcConstructors->Add<CAccessDataOrderer>();
	pcModificationDataOrderer = pcConstructors->Add<CModificationDataOrderer>();
	pcCreationDataOrderer = pcConstructors->Add<CCreationDataOrderer>();

	pcDataOrderers->Add(pcAccessDataOrderer);
	pcDataOrderers->Add(pcModificationDataOrderer);
	pcDataOrderers->Add(pcCreationDataOrderer);

	gbDataOrderers = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataOrderersKill(void)
{
	gcDataOrderers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DataOrderersValidate(void)
{
	if (!gbDataOrderers)
	{
		gcLogger.Error("Global Data Orderers have not been initialised.  Call DataOrderersInit.");
		return false;
	}
	else
	{
		return true;
	}
}


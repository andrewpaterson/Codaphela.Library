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
//noinspection NearDuplicate: CMallocators holds another class.
bool CDataOrderers::Add(CIndexTreeDataOrderer* pcDataOrderer)
{
	char* sz;

	sz = (char*)(pcDataOrderer->ClassName());
	if (mmszClasses.Get(sz))
	{
		return gcLogger.Error2(__METHOD__, " A data orderer named [", sz, "] already exists.", NULL);
	}

	mmszClasses.Put(sz, &pcDataOrderer);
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
// The constructors may have the class already, from an earlier Init.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void DataOrderersAdd(CConstructors* pcConstructors, CDataOrderers* pcDataOrderers)
{
	M*	pcPrototype;

	pcPrototype = pcConstructors->Get<M>();
	if (!pcPrototype)
	{
		pcPrototype = pcConstructors->Add<M>();
	}
	if (pcPrototype)
	{
		pcDataOrderers->Add(pcPrototype);
	}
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
	pcDataOrderers->Init();

	DataOrderersAdd<CAccessDataOrderer>(pcConstructors, pcDataOrderers);
	DataOrderersAdd<CModificationDataOrderer>(pcConstructors, pcDataOrderers);
	DataOrderersAdd<CCreationDataOrderer>(pcConstructors, pcDataOrderers);

	gbDataOrderers = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DataOrderersKill(void)
{
	gcDataOrderers.Kill();
	gbDataOrderers = false;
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


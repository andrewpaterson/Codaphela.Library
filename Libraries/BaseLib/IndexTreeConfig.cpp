#include "GlobalMemory.h"
#include "Logger.h"
#include "DataOrderers.h"
#include "IndexTreeConfig.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeConfig::Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	mcMalloc = cMalloc;
	meKeyReverse = eKeyReverse;
	miMaxDataSize = iMaxDataSize;
	miMaxKeySize = iMaxKeySize;
	mcDataOrderer = cDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeConfig::Init(CFileReader* pcFileReader)
{

	return Read(pcFileReader);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeConfig::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EIndexKeyReverse CIndexTreeConfig::ReadKeyReverse(CFileReader* pcFileReader)
{
	char				szName[32];
	EIndexKeyReverse	eKeyReverse;

	//A longer name, which only a damaged file has, is cut short and matches neither.
	if (!pcFileReader->ReadString(szName, sizeof(szName)))
	{
		gcLogger.Error2(__METHOD__, " Could not read Key Reverse name.", NULL);
		return IKR_Unknown;
	}

	if (StringCompare("IKR_Yes", szName) == 0)
	{
		eKeyReverse = IKR_Yes;
	}
	else if (StringCompare("IKR_No", szName) == 0)
	{
		eKeyReverse = IKR_No;
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not match Key Reverse name.", NULL);
		eKeyReverse = IKR_Unknown;
	}

	return eKeyReverse;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeConfig::WriteKeyReverse(CFileWriter* pcFileWriter, EIndexKeyReverse	eKeyReverse)
{
	if (eKeyReverse == IKR_Yes)
	{
		return pcFileWriter->WriteString("IKR_Yes");
	}
	else if (eKeyReverse == IKR_No)
	{
		return pcFileWriter->WriteString("IKR_No");
	}
	else
	{
		pcFileWriter->WriteString("IKR_Unknown");
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeDataOrderer* CIndexTreeConfig::ReadDataOrderer(CFileReader* pcFileReader)
{
	CIndexTreeDataOrderer*	pcDataOrderer;

	pcDataOrderer = gcDataOrderers.Read(pcFileReader);
	return pcDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeConfig::WriteDataOrderer(CFileWriter* pcFileWriter, CIndexTreeDataOrderer* pcDataOrderer)
{
	return gcDataOrderers.Write(pcFileWriter, pcDataOrderer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeConfig::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteMallocator(pcFileWriter, mcMalloc.GetLife());
	ReturnOnFalse(bResult);
	bResult = WriteKeyReverse(pcFileWriter, meKeyReverse);
	ReturnOnFalse(bResult);
	bResult = pcFileWriter->WriteSize(miMaxDataSize);
	ReturnOnFalse(bResult);
	bResult = pcFileWriter->WriteSize(miMaxKeySize);
	ReturnOnFalse(bResult);
	bResult = WriteDataOrderer(pcFileWriter, mcDataOrderer.GetLife());
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeConfig::Read(CFileReader* pcFileReader)
{
	//Do not call .Init() before Read().

	CMallocator*						pcMalloc;
	EIndexKeyReverse					eKeyReverse;
	size								iMaxDataSize;
	size								iMaxKeySize;
	CIndexTreeDataOrderer*				pcDataOrderer;
	bool								bResult;
	CLifeInit<CMallocator>				cMalloc;
	CLifeInit<CIndexTreeDataOrderer>	cDataOrderer;

	pcMalloc = ReadMallocator(pcFileReader);
	if (pcMalloc == NULL)
	{
		return false;
	}

	eKeyReverse = ReadKeyReverse(pcFileReader);
	bResult = (eKeyReverse != IKR_Unknown);
	bResult = bResult && pcFileReader->ReadSize(&iMaxDataSize);
	bResult = bResult && pcFileReader->ReadSize(&iMaxKeySize);
	if (!bResult)
	{
		if (pcMalloc->IsLocal())
		{
			pcMalloc->Kill();
			free(pcMalloc);  //As gcConstructors allocated it.
		}
		return false;
	}

	pcDataOrderer = ReadDataOrderer(pcFileReader);

	cMalloc.Init(pcMalloc, pcMalloc->IsLocal(), pcMalloc->IsLocal());
	cDataOrderer.Init(pcDataOrderer, true, true);
	Init(cMalloc, eKeyReverse, iMaxDataSize, iMaxKeySize, cDataOrderer);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CMallocator> CIndexTreeConfig::GetMalloc(void) const { return mcMalloc; }
EIndexKeyReverse CIndexTreeConfig::GetKeyReverse(void) const { return meKeyReverse; }
size CIndexTreeConfig::GetMaxDataSize(void) const { return miMaxDataSize; }
size CIndexTreeConfig::GetMaxKeySize(void) const { return miMaxKeySize; }
CLifeInit<CIndexTreeDataOrderer> CIndexTreeConfig::GetDataOrderer(void) const { return mcDataOrderer; }


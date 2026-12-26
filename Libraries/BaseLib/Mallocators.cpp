#include "SystemAllocator.h"
#include "GlobalMemory.h"
#include "NullAllocator.h"
#include "Logger.h"
#include "LogString.h"
#include "Mallocators.h"
#include "GlobalMemoryAllocator.h"
#include "LocalMallocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMallocators::Init(void)
{
	InitSystem();
	Add(&gcMemoryAllocator);
}


//////////////////////////////////////////////////////////////////////////
//
// The null and system allocators, without the global memory's (so a
// program that only reads files whose maps and arrays use malloc doesn't
// link the global memory).
//
//////////////////////////////////////////////////////////////////////////
void CMallocators::InitSystem(void)
{
	mmszClasses.Init(true, false);
	mmShortNames.Init(true, false);

	Add(&gcNullAllocator);
	Add(&gcSystemAllocator);
	mbInitialised = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMallocators::Kill(void)
{
	mbInitialised = false;
	mmShortNames.Kill();
	mmszClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMallocators::Add(CMallocator* pcMalloc)
{
	char*	sz;

	sz = (char*)(pcMalloc->ClassName());
	if (mmszClasses.Get(sz))
	{
		gcLogger.Error2(__METHOD__, " A mallocator named [", sz, "] already exists.", NULL);
		return false;
	}

	mmszClasses.Put(sz, &pcMalloc);
	mmShortNames.Put((char*)pcMalloc->ShortName(), sz);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CMallocator> CMallocators::Read(CFileReader* pcFileReader)
{
	size					iLength;
	char					szShortName[1024];
	CMallocator**			ppcMallocator;
	CLocalMallocator*		pcLocalMallocator;
	char*					szClassName;
	CLifeInit<CMallocator>	cMalloc;

	if (!IsInitialised())
	{
		return LifeNull<CMallocator>();
	}

	if (!pcFileReader->ReadStringLength(&iLength))
	{
		gcLogger.Error2(__METHOD__, " Could not read mallocator name length.", NULL);
		return LifeNull<CMallocator>();
	}

	if (iLength > sizeof(szShortName))
	{
		gcLogger.Error2(__METHOD__, " Could not read mallocator name, too long [", SizeToString(iLength), "].", NULL);
		return LifeNull<CMallocator>();
	}

	//The length counts the name's ending 0, which is in the file.
	if ((iLength == 0) || !pcFileReader->ReadStringChars(szShortName, iLength) || (szShortName[iLength - 1] != '\0'))
	{
		gcLogger.Error2(__METHOD__, " Could not read mallocator name.", NULL);
		return LifeNull<CMallocator>();
	}

	szClassName =  mmShortNames.Get(szShortName);
	if (!szClassName)
	{
		gcLogger.Error2(__METHOD__, " Could not find mallocator for int16 name [", szShortName, "].", NULL);
		return LifeNull<CMallocator>();
	}

	ppcMallocator = mmszClasses.Get(szClassName);
	if (!ppcMallocator)
	{
		gcLogger.Error2(__METHOD__, " Could not find mallocator named [", szClassName, "].", NULL);
		return LifeNull<CMallocator>();
	}

	if ((*ppcMallocator)->IsLocal())
	{
		pcLocalMallocator = (CLocalMallocator*)(*ppcMallocator);
		pcLocalMallocator = (CLocalMallocator*)gcConstructors.Construct(pcLocalMallocator->ClassName());
		if (!pcLocalMallocator)
		{
			gcLogger.Error2(__METHOD__, " Could not construct local mallocator [", (*ppcMallocator)->ClassName(), "].", NULL);
			return LifeNull<CMallocator>();
		}
		if (!pcLocalMallocator->Read(pcFileReader))
		{
			gcLogger.Error2(__METHOD__, " Could not read local mallocator [", pcLocalMallocator->ClassName(), "].", NULL);
			free(pcLocalMallocator);  //As gcConstructors allocated it.  It holds nothing.
			return LifeNull<CMallocator>();
		}
		else
		{
			cMalloc.Init(pcLocalMallocator, true, true);
			return cMalloc;
		}
	}
	else
	{
		return LifeLocal<CMallocator>(*ppcMallocator);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMallocators::Write(CFileWriter* pcFileWriter, CMallocator* pcMalloc)
{
	if (!IsInitialised())
	{
		return false;
	}

	if (pcMalloc == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not write NULL mallocator.", NULL);
		return false;
	}

	if (!pcFileWriter->WriteString(pcMalloc->ShortName()))
	{
		gcLogger.Error2(__METHOD__, " Could not write mallocator name [", pcMalloc->ClassName(), "].", NULL);
		return false;
	}

	if (!pcMalloc->Write(pcFileWriter))
	{
		gcLogger.Error2(__METHOD__, " Could not write mallocator [", pcMalloc->ClassName(), "].", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The mallocators are known (Init or InitSystem; MemoryInit calls Init).
// Reading and writing mallocators doesn't need the global memory itself.
//
//////////////////////////////////////////////////////////////////////////
bool CMallocators::IsInitialised(void) const
{
	if (!mbInitialised)
	{
		gcLogger.Error("The mallocators have not been initialised.  Call MemoryInit() (or gcMallocators.InitSystem()).");
		return false;
	}
	return true;
}

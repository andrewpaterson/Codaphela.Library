#include "Mallocators.h"
#include "Logger.h"
#include "GlobalMemory.h"
#include "GlobalMemoryAllocator.h"


CMallocators	gcMallocators;
CConstructors	gcConstructors;
bool			gbMemory = false;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MemoryInit(void)
{
	if (gbMemory)
	{
		gcLogger.Error("Global Memory has already been initialised.");
	}

	gcMemory.Init();
	gbMemory = true;

	gcMallocators.Init();
	gcConstructors.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MemoryInit(uint16 uiDefaultAlignment, bool bDefaultFreeListParams)
{
	if (gbMemory)
	{
		gcLogger.Error("Global Memory has already been initialised.");
	}

	gcMemory.Init(uiDefaultAlignment, bDefaultFreeListParams);
	gbMemory = true;

	gcMallocators.Init();
	gcConstructors.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MemoryKill(void)
{
	if (!gbMemory)
	{
		gcLogger.Error("Global Memory has already been Killed.");
	}

	gcConstructors.Kill();
	gcMallocators.Kill();

	gcMemory.Kill();
	gbMemory = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MemoryValidate(void)
{
	if (!gbMemory)
	{
		gcLogger.Error("Global Memory has not been initialised.  Call MemoryInit().");
		return false;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// *pcMallocLife is given the life of the mallocator read, none if it can't be
// read.  A local one is refused if pcMallocLife is NULL: nothing would end it.
//
//////////////////////////////////////////////////////////////////////////
CMallocator* ReadMallocator(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	CLifeInit<CMallocator>	cMalloc;

	cMalloc = gcMallocators.Read(pcFileReader);
	if (pcMallocLife)
	{
		*pcMallocLife = cMalloc;
	}
	else if (cMalloc.MustFree())
	{
		gcLogger.Error2(__METHOD__, " Could not read local mallocator [", cMalloc.GetLife()->ClassName(), "], its reader takes no life for it.", NULL);
		cMalloc.Kill();
		return NULL;
	}
	return cMalloc.GetLife();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WriteMallocator(CFileWriter* pcFileWriter, CMallocator* pcMalloc)
{
	return gcMallocators.Write(pcFileWriter, pcMalloc);
}


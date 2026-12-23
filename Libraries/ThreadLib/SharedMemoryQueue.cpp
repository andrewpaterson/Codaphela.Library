#include "InterProcessName.h"
#include "SharedMemoryQueue.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::Init(char* szName, size uiByteSize)
{
	return InitMaster(szName, uiByteSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::Init(char* szName)
{
	return InitClient(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A queue whose Init fails holds nothing and isn't Killed: each failing
// return here, and in InitClient, kills what it had initialised.
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::InitMaster(char* szName, size uiByteSize)
{
	bool				bResult;
	SSharedMemoryMap	sMap;
	CChars				szMemoryName;
	CChars				szMutexName;

	mbMaster = true;

	InterProcessName(&szMutexName, INTER_PROCESS_MUTEX_PREFIX, szName);
	mcMutex.Init(szMutexName.Text());
	szMutexName.Kill();

	bResult = mcMutex.Create();
	if (!bResult)
	{
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	bResult = mcMutex.Lock();
	if (!bResult)
	{
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	InterProcessName(&szMemoryName, INTER_PROCESS_MEMORY_PREFIX, szName);
	bResult = mcSharedMemory.Init(szMemoryName.Text());
	szMemoryName.Kill();
	if (!bResult)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	bResult = mcSharedMemory.Create(uiByteSize + sizeof(SCircularMemoryList));
	if (!bResult)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	sMap = mcSharedMemory.Touch();
	if (!sMap.pvMemory)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}
	mcQueue.Init(sMap.pvMemory, sMap.uiSize);
	mcMutex.Unlock();

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::InitClient(char* szName)
{
	bool				bResult;
	SSharedMemoryMap	sMap;
	CChars				szMemoryName;
	CChars				szMutexName;

	mbMaster = false;

	InterProcessName(&szMutexName, INTER_PROCESS_MUTEX_PREFIX, szName);
	mcMutex.Init(szMutexName.Text());
	szMutexName.Kill();

	bResult = mcMutex.Connect();
	if (!bResult)
	{
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	bResult = mcMutex.Lock();
	if (!bResult)
	{
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	InterProcessName(&szMemoryName, INTER_PROCESS_MEMORY_PREFIX, szName);
	bResult = mcSharedMemory.Init(szMemoryName.Text());
	szMemoryName.Kill();
	if (!bResult)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	bResult = mcSharedMemory.Connect();
	if (!bResult)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}

	sMap = mcSharedMemory.Touch();
	if (!sMap.pvMemory)
	{
		mcSharedMemory.Close();
		mcSharedMemory.Kill();
		mcMutex.Unlock();
		mcMutex.Close();
		mcMutex.Kill();
		return false;
	}
	mcQueue.InitExisting((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);
	mcMutex.Unlock();

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMemoryQueue::Kill(void)
{
	bool					bEmpty;
	SCircularMemoryList*	psList;

	//Only a queue with elements in it is handed over to another client: the
	//memory may be in a file only this one has open (see CResizableSharedMemory::HandOver).
	//Memory that has moved to another file isn't this client's to hand over, so
	//it isn't Touched (which would connect to the new file).
	mcMutex.Lock();
	psList = (SCircularMemoryList*)mcSharedMemory.GetValidMemory();
	if (psList)
	{
		mcQueue.Remap(psList, mcSharedMemory.GetSize());
		bEmpty = mcQueue.IsEmpty();
	}
	else
	{
		bEmpty = true;
	}
	mcMutex.Unlock();

	mcQueue.Kill();
	mcSharedMemory.Close();
	mcSharedMemory.Kill(!bEmpty);
	mcMutex.Close();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::Push(void* pvData, size uiDataSize)
{
	void*				pvMemory;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	pvMemory = mcQueue.Push(uiDataSize);
	if (!pvMemory)
	{
		SSharedMemoryMap	sResize = mcSharedMemory.IncreaseSize(uiDataSize);
		if (!sResize.pvMemory)
		{
			mcMutex.Unlock();
			return false;
		}

		mcQueue.Remap((SCircularMemoryList*)sResize.pvMemory, sResize.uiSize);
		pvMemory = mcQueue.Push(uiDataSize);
		if (!pvMemory)
		{
			//A small element can still not fit because its descriptor was not counted.
			sResize = mcSharedMemory.IncreaseSize(uiDataSize + mcQueue.GetDescriptorSize());
			if (!sResize.pvMemory)
			{
				mcMutex.Unlock();
				return false;
			}

			mcQueue.Remap((SCircularMemoryList*)sResize.pvMemory, sResize.uiSize);
			pvMemory = mcQueue.Push(uiDataSize);
			if (!pvMemory)
			{
				mcMutex.Unlock();
				return false;
			}
		}
	}

	memcpy(pvMemory, pvData, uiDataSize);
	mcMutex.Unlock();

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::Pop(void* pvData, size* puiDataSize, size uiMaxDataSize)
{
	void*	pvMemory;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	pvMemory = mcQueue.Peek(puiDataSize);
	if (!pvMemory)
	{
		mcMutex.Unlock();
		return false;
	}

	if (*puiDataSize <= uiMaxDataSize)
	{
		memcpy(pvData, pvMemory, *puiDataSize);
		mcQueue.Drop(pvMemory);
		mcMutex.Unlock();
		return true;
	}
	else
	{
		mcMutex.Unlock();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSharedMemoryQueue::PeekSize(void)
{
	void*	pvMemory;
	size	uiDataSize;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	pvMemory = mcQueue.Peek(&uiDataSize);

	mcMutex.Unlock();
	return pvMemory ? uiDataSize : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::MayHaveElements(void)
{
	SCircularMemoryList*	psList;

	//Memory that moved to another file, or was never mapped, is only found
	//with the mutex held.  A push to the new file only happens after the old
	//one is marked invalid so an empty valid file means an empty queue.
	psList = (SCircularMemoryList*)mcSharedMemory.GetValidMemory();
	if (psList == NULL)
	{
		return true;
	}
	return *(SMemoryCacheDescriptor* volatile*)&psList->mpsTail != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::IsEmpty(void)
{
	bool	bEmpty;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);


	bEmpty = mcQueue.IsEmpty();

	mcMutex.Unlock();
	return bEmpty;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CSharedMemoryQueue::NumElements(void)
{
	int		i;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	i = (int)mcQueue.NumElements();

	mcMutex.Unlock();
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSharedMemoryQueue::GetCacheSize(void)
{
	size uiCacheSize;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	uiCacheSize = mcQueue.GetCacheSize();

	mcMutex.Unlock();
	return uiCacheSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSharedMemoryQueue::GetAllocatedSize(void)
{
	size uiAllocatedSize;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	uiAllocatedSize = mcQueue.GetAllocatedSize();

	mcMutex.Unlock();
	return uiAllocatedSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSharedMemoryQueue::ValidateQueue(void)
{
	bool	bResult;

	mcMutex.Lock();
	SSharedMemoryMap sMap = mcSharedMemory.Touch();
	mcQueue.Remap((SCircularMemoryList*)sMap.pvMemory, sMap.uiSize);

	bResult = mcQueue.ValidateCache();

	mcMutex.Unlock();
	return bResult;
}


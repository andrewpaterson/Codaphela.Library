//#define _CRTDBG_MAP_ALLOC  
#include <stdlib.h>  

//#include <crtdbg.h>  

#include "BaseLib/Logger.h"
#include "ThreadLib/MainProcessDirector.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"

int TestClientProcessMain(int argc, char* argv[]);
int TestSharedMemoryProcessMain(int argc, char* argv[]);
int TestSharedQueueProcessMain(int argc, char* argv[]);
int TestProcessChannelMain(int argc, char* argv[]);
int TestProcessOutputMain(int argc, char* argv[]);

void TestMainProcessDirector(int argc, char* argv[]);
void TestReferences(void);
void TestSafeArrayBlock(void);
void TestMutex(void);
void TestSafeLinkedListBlock(void);
void TestWorkerThreadPool(void);
void TestWorkerThreadJobs(void);
void TestJobsGroup(void);
void TestThread(void);
void TestThreadPool(void);
void TestProcessFork(void);
void TestProcess(void);
void TestSharedMemory(void);
void TestSharedMemoryQueue(void);
void TestProcessChannel(void);


int TestThreadLib(int argc, char* argv[])
{
	int iResult;

	InitTotalStatistics();

	TestMainProcessDirector(argc, argv);
	TestReferences();
	TestThread();
	TestWorkerThreadPool();
	TestWorkerThreadJobs();
	TestJobsGroup();
	TestMutex();
	TestSafeArrayBlock();
	TestSafeLinkedListBlock();
	TestThreadPool();
	TestProcessFork();
	TestProcess();
	TestSharedMemory();
	TestSharedMemoryQueue();
	TestProcessChannel();

	iResult = TestTotalStatistics();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	CMainProcessDirector	cDirector;
	bool					bMainRan;
	int						iResult;

	cDirector.Init();
	cDirector.AddRedirect("test", TestThreadLib);
	cDirector.AddRedirect("test-client-process", TestClientProcessMain);
	cDirector.AddRedirect("test-shared-memory", TestSharedMemoryProcessMain);
	cDirector.AddRedirect("test-shared-queue", TestSharedQueueProcessMain);
	cDirector.AddRedirect("test-channel", TestProcessChannelMain);
	cDirector.AddRedirect("test-process-output", TestProcessOutputMain);
	
	bMainRan = cDirector.Run(argc, argv);
	if (!bMainRan)
	{
		gcLogger.Init();
		gcLogger.Error2(__METHOD__, " TestThreadLib must be run with command line parameter [--test param1 --param:2]", NULL);
		gcLogger.Kill();
	}

	iResult = cDirector.GetResult();
	cDirector.Kill();
	return iResult;
}


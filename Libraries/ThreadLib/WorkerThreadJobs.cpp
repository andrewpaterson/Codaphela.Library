/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ThreadLib

Codaphela ThreadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ThreadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ThreadLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/NativeThread.h"
#include "WorkerThreadJobs.h"


//A job given to the pool: what to run and whose it is.
struct SWorkerThreadJob
{
	JobFunction			fJob;
	void*				pvData;
	CJobsUnfinished*	pcUnfinished;
};


//////////////////////////////////////////////////////////////////////////
//
// A pool thread runs the job, then it is counted finished.
//
//////////////////////////////////////////////////////////////////////////
static void RunWorkerThreadJob(int iThreadId, void* pvData)
{
	SWorkerThreadJob*	psJob;
	CJobsUnfinished*	pcUnfinished;

	psJob = (SWorkerThreadJob*)pvData;
	psJob->fJob(psJob->pvData);
	pcUnfinished = psJob->pcUnfinished;
	free(psJob);
	pcUnfinished->Finished();
}


//////////////////////////////////////////////////////////////////////////
//
// A thread for each the hardware runs at once.
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Init(void)
{
	Init(NumHardwareThreads());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Init(int iNumThreads)
{
	Init(iNumThreads, NULL, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its threads calls fThreadStarted before its first job and fThreadEnding after its last: see
// WorkerThreadFunction.
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Init(int iNumThreads, WorkerThreadFunction fThreadStarted, WorkerThreadFunction fThreadEnding)
{
	mcUnfinished.Init();
	mcPool.Init(iNumThreads, fThreadStarted, fThreadEnding);
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs given are finished first.
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Kill(void)
{
	Wait();
	mcPool.Kill();
	mcUnfinished.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pool that has stopped can't take the job, so it runs now.
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Run(JobFunction fJob, void* pvData)
{
	SWorkerThreadJob*	psJob;

	psJob = NewMalloc<SWorkerThreadJob>();
	psJob->fJob = fJob;
	psJob->pvData = pvData;
	psJob->pcUnfinished = &mcUnfinished;
	mcUnfinished.Given();
	if (!mcPool.Push(RunWorkerThreadJob, psJob))
	{
		RunWorkerThreadJob(-1, psJob);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkerThreadJobs::Wait(void)
{
	mcUnfinished.Wait();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CWorkerThreadJobs::NumThreads(void)
{
	return mcPool.Size();
}


/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "ConstructorCall.h"
#include "JobsGroup.h"


//A group's job, as the CJobs it's given to runs it.
struct SJobsGroupJob
{
	JobFunction			fJob;
	void*				pvData;
	CJobsUnfinished*	pcUnfinished;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsUnfinished::Init(void)
{
	mcMutex.Init();
	mcFinished.Init();
	muiUnfinished = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsUnfinished::Kill(void)
{
	mcFinished.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before the job is given, as it may have finished by the time it has
// been.
//
//////////////////////////////////////////////////////////////////////////
void CJobsUnfinished::Given(void)
{
	mcMutex.Lock();
	muiUnfinished++;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsUnfinished::Finished(void)
{
	mcMutex.Lock();
	muiUnfinished--;
	if (muiUnfinished == 0)
	{
		mcFinished.WakeAll();
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsUnfinished::Wait(void)
{
	mcMutex.Lock();
	while (muiUnfinished > 0)
	{
		mcFinished.Wait(&mcMutex);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsGroup::Init(CJobs* pcJobs)
{
	mpcJobs = pcJobs;
	mcUnfinished.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsGroup::Kill(void)
{
	mcUnfinished.Wait();
	mcUnfinished.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsGroup::Run(JobFunction fJob, void* pvData)
{
	SJobsGroupJob*	psJob;

	psJob = NewMalloc<SJobsGroupJob>();
	psJob->fJob = fJob;
	psJob->pvData = pvData;
	psJob->pcUnfinished = &mcUnfinished;
	mcUnfinished.Given();
	mpcJobs->Run(RunJob, psJob);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJobsGroup::Wait(void)
{
	mcUnfinished.Wait();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CJobsGroup::NumThreads(void)
{
	return mpcJobs->NumThreads();
}


//////////////////////////////////////////////////////////////////////////
//
// Its group may go once the job is counted finished, so that's the last
// thing done.
//
//////////////////////////////////////////////////////////////////////////
void CJobsGroup::RunJob(void* pvJob)
{
	SJobsGroupJob*		psJob;
	CJobsUnfinished*	pcUnfinished;

	psJob = (SJobsGroupJob*)pvJob;
	psJob->fJob(psJob->pvData);
	pcUnfinished = psJob->pcUnfinished;
	free(psJob);
	pcUnfinished->Finished();
}


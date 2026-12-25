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
#ifndef __JOBS_GROUP_H__
#define __JOBS_GROUP_H__
#include "Jobs.h"
#include "Mutex.h"
#include "ConditionVariable.h"


//Counts the jobs given and not finished, to wait until there are none.
//Facility: Threads and jobs
//Design page: Docs/libraries/baselib/threads.md
class CJobsUnfinished
{
protected:
	CMutex				mcMutex;
	CConditionVariable	mcFinished;
	size				muiUnfinished;

public:
	void	Init(void);
	void	Kill(void);

	void	Given(void);
	void	Finished(void);
	void	Wait(void);
};


//Some of the jobs given to another CJobs, waited for by themselves.
//Facility: Threads and jobs
//Design page: Docs/libraries/baselib/threads.md
class CJobsGroup : public CJobs
{
protected:
	CJobs*			mpcJobs;
	CJobsUnfinished	mcUnfinished;

public:
	void	Init(CJobs* pcJobs);  //It outlives this.
	void	Kill(void);  //Waits first.

	void	Run(JobFunction fJob, void* pvData) override;
	void	Wait(void) override;  //Not in a job of the same pool, which could then have no thread left to run them.
	int		NumThreads(void) override;

protected:
	static void	RunJob(void* pvJob);
};


#endif // __JOBS_GROUP_H__


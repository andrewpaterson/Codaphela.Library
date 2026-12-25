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
#ifndef __JOBS_H__
#define __JOBS_H__


typedef void (*JobFunction)(void* pvData);


//Runs jobs, each a function called once with its data.
//Facility: Threads and jobs
//Design page: Docs/libraries/baselib/threads.md
class CJobs
{
public:
	virtual void	Run(JobFunction fJob, void* pvData) =0;
	virtual void	Wait(void) =0;
	virtual int		NumThreads(void) =0;	//How many jobs can run at the same time.
};


//Runs each job as it is given, on the caller's thread.
class CSerialJobs : public CJobs
{
public:
	void	Run(JobFunction fJob, void* pvData) override;
	void	Wait(void) override;
	int		NumThreads(void) override;
};


#endif // __JOBS_H__

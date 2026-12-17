/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __EMULATOR_RUNNER_H__
#define __EMULATOR_RUNNER_H__
#include "BaseLib/ConditionVariable.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ThreadRole.h"


THREAD_NAME(Runner);	//The thread an emulated computer runs on, CEmulatorRunner::mcThread.


//The most of the computer's time it runs at once (when the host falls behind the computer slows down rather than catching up).
#define EMULATOR_RUNNER_MAX_RUN_MS		100


class CEmulatorDebugger;


//Runs an emulated computer on a thread of its own, so that it keeps running whatever the window's thread is doing, a
//dialog shown modally over the window included.  It runs to where its clock should be by now, at most
//EMULATOR_RUNNER_MAX_RUN_MS of its time at once, and sleeps when that's done.  With a debugger the debugger runs it, and
//the computer's time stands still while the debugger has it stopped.
//
//Nothing else touches the computer or the debugger while the thread runs, except between Pause and Resume, when it's
//waiting: Pause returns once it is, and the computer's clock starts again from where it was when Resume lets it go.
//Pauses can nest.  Reset is a pause of its own.  IsFinished says the debugger told the emulator to close, or the computer
//is done (IsDone), when the thread has stopped and the window should too.  Stop stops the thread for good, before the
//computer goes.
//
//SetFast (an emulator's --fast) runs it as fast as the host can, EMULATOR_RUNNER_MAX_RUN_MS of its time at once with no
//sleep between, for a test suite: its clock then has nothing to do with the host's.
//
//A class for each computer says how to run it, on the thread but for ResetMachine, which is called in a pause.  Its time
//is in ticks, GetClockRate of them a second and NumTicks so far, and it's run by the processor's cycles (RunMachine, and
//the debugger).  A computer whose processor changes speed has ticks of the same length whatever its speed, and
//TicksToCycles says how many cycles take them at the speed it has now.
class CEmulatorRunner
{
protected:
	CEmulatorDebugger*	mpcDebugger;		//Runs the computer when it's enabled.
	THREAD_ROLE(Runner);
	CNativeThread		mcThread;
	CMutex				mcMutex;
	CConditionVariable	mcChanged;			//Woken when any of the values below changes.
	int					miPauses;			//Pauses not yet resumed.  Under mcMutex, as are the next three.
	bool				mbIdle;				//The thread isn't running the computer: it's paused, stopped or not started.
	bool				mbStop;
	bool				mbFinished;
	int64				miStartTime;		//The thread's: GetDebugTickCount when the clock started, -1 to start it again.
	uint64				muiStartTicks;		//The computer's ticks then, less those it didn't run when the host fell behind.
	bool				mbFast;

public:
	virtual	~CEmulatorRunner(void) {}

	void	Init(CEmulatorDebugger* pcDebugger);
	void	Kill(void);

	bool	Start(void);
	void	Stop(void);

	THREAD_WAITS(Runner);
	void	Pause(void);
	THREAD_RESUMES(Runner);
	void	Resume(void);
	void	Reset(void);
	bool	IsFinished(void);
	void	SetFast(bool bFast);

protected:
	virtual uint64	GetClockRate(void) =0;
	virtual uint64	NumTicks(void) =0;
	virtual void	RunMachine(uint64 uiCycles) =0;
	virtual void	ResetMachine(void) =0;
	virtual bool	IsStopped(void) =0;
	virtual bool	IsDone(void);
	virtual uint64	TicksToCycles(uint64 uiTicks);

	static void	ThreadFunction(void* pvRunner);
	void		Run(void);
	THREAD_WAITS(Window);
	bool		WaitWhilePaused(void);
	bool		RunDue(void);
	uint64		TicksDue(int64 iNow);
};


#endif // __EMULATOR_RUNNER_H__

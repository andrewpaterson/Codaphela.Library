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
#include "BaseLib/Timer.h"
#include "EmulatorDebugLib/EmulatorDebugger.h"
#include "EmulatorRunner.h"


//How long the thread sleeps when there's nothing for the computer to run yet.
#define EMULATOR_RUNNER_IDLE_MS		1


//////////////////////////////////////////////////////////////////////////
//
// pcDebugger runs the computer if it's enabled, which is known before
// Start; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Init(CEmulatorDebugger* pcDebugger)
{
	mpcDebugger = pcDebugger;
	mcThread.Init();
	mcMutex.Init();
	mcChanged.Init();
	miPauses = 0;
	mbIdle = true;
	mbStop = false;
	mbFinished = false;
	miStartTime = -1;
	muiStartTicks = 0;
	mbFast = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread runs the derived class's computer, so its Kill calls this
// before it takes anything down.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Kill(void)
{
	Stop();
	mcThread.Kill();
	mcChanged.Kill();
	mcMutex.Kill();
	mpcDebugger = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread isn't idle from here, so that a Pause before it gets going
// waits for it.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorRunner::Start(void)
{
	mcMutex.Lock();
	mbIdle = false;
	mbStop = false;
	mbFinished = false;
	mcMutex.Unlock();
	miStartTime = -1;

	if (!mcThread.Start(ThreadFunction, this))
	{
		mcMutex.Lock();
		mbIdle = true;
		mcChanged.WakeAll();
		mcMutex.Unlock();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns once the thread has stopped.  Nothing happens if it wasn't
// started.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Stop(void)
{
	mcMutex.Lock();
	mbStop = true;
	mcChanged.WakeAll();
	mcMutex.Unlock();
	mcThread.Join();
}


//////////////////////////////////////////////////////////////////////////
//
// Returns once the computer isn't running.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Pause(void)
{
	mcMutex.Lock();
	miPauses++;
	while (!mbIdle)
	{
		mcChanged.Wait(&mcMutex);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Resume(void)
{
	mcMutex.Lock();
	if (miPauses > 0)
	{
		miPauses--;
	}
	mcChanged.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Through the debugger, if there is one, so that it can tell its client.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Reset(void)
{
	Pause();
	if (mpcDebugger && mpcDebugger->IsEnabled())
	{
		mpcDebugger->Reset();
	}
	else
	{
		ResetMachine();
	}
	Resume();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorRunner::IsFinished(void)
{
	bool	bFinished;

	mcMutex.Lock();
	bFinished = mbFinished;
	mcMutex.Unlock();
	return bFinished;
}


//////////////////////////////////////////////////////////////////////////
//
// Before Start.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::SetFast(bool bFast)
{
	mbFast = bFast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::ThreadFunction(void* pvRunner)
{
	((CEmulatorRunner*)pvRunner)->Run();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread: it runs the computer until it's stopped or the debugger says
// the emulator should close.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorRunner::Run(void)
{
	bool	bFinished;

	bFinished = false;
	while (WaitWhilePaused())
	{
		if (!RunDue())
		{
			bFinished = true;
			break;
		}
	}

	mcMutex.Lock();
	mbIdle = true;
	mbFinished = bFinished;
	mcChanged.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// While there's a pause the thread is idle, which lets Pause return.  The
// clock starts again after one.  False once the thread is to stop.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorRunner::WaitWhilePaused(void)
{
	bool	bPaused;
	bool	bRun;

	bPaused = false;
	mcMutex.Lock();
	while ((miPauses > 0) && !mbStop)
	{
		if (!mbIdle)
		{
			mbIdle = true;
			mcChanged.WakeAll();
		}
		bPaused = true;
		mcChanged.Wait(&mcMutex);
	}
	bRun = !mbStop;
	if (bRun)
	{
		mbIdle = false;
	}
	mcMutex.Unlock();

	if (bPaused)
	{
		miStartTime = -1;
	}
	return bRun;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the computer for the time due, or sleeps if there is none.  The
// debugger reads its messages either way, and while it has the computer
// stopped the clock starts again from where it was when it runs again.
// False when the debugger says the emulator should close, or the
// computer is done (IsDone).
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorRunner::RunDue(void)
{
	uint64	uiTicks;
	bool	bResult;

	if (mpcDebugger && mpcDebugger->IsEnabled())
	{
		uiTicks = 0;
		if (mpcDebugger->IsRunning())
		{
			uiTicks = TicksDue(GetDebugTickCount());
		}
		else
		{
			miStartTime = -1;
		}
		bResult = mpcDebugger->Tick(TicksToCycles(uiTicks));
		if (uiTicks == 0)
		{
			ThreadSleep(EMULATOR_RUNNER_IDLE_MS);
		}
		return bResult && !IsDone();
	}

	uiTicks = IsStopped() ? 0 : TicksDue(GetDebugTickCount());
	if (uiTicks == 0)
	{
		ThreadSleep(EMULATOR_RUNNER_IDLE_MS);
	}
	else
	{
		RunMachine(TicksToCycles(uiTicks));
	}
	return !IsDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The computer runs until it's stopped, unless a class says otherwise.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorRunner::IsDone(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The processor cycles that take uiTicks: a tick each, unless a class
// says otherwise.
//
//////////////////////////////////////////////////////////////////////////
uint64 CEmulatorRunner::TicksToCycles(uint64 uiTicks)
{
	return uiTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// The ticks to run for the computer's clock to be where it should be
// by iNow, at most EMULATOR_RUNNER_MAX_RUN_MS of its time.
//
//////////////////////////////////////////////////////////////////////////
uint64 CEmulatorRunner::TicksDue(int64 iNow)
{
	uint64	uiClockRate;
	uint64	uiTarget;
	uint64	uiTicks;
	uint64	uiMaxTicks;

	uiClockRate = GetClockRate();
	if (miStartTime < 0)
	{
		miStartTime = iNow;
		muiStartTicks = NumTicks();
	}

	uiMaxTicks = (uiClockRate * EMULATOR_RUNNER_MAX_RUN_MS) / 1000;
	if (mbFast)
	{
		//As much at once as ever, at once; the clock starts again from here if it stops being fast.
		miStartTime = iNow;
		muiStartTicks = NumTicks() + uiMaxTicks;
		return uiMaxTicks;
	}

	uiTarget = muiStartTicks + (uiClockRate * (uint64)(iNow - miStartTime)) / 1000;
	if (uiTarget <= NumTicks())
	{
		return 0;
	}
	uiTicks = uiTarget - NumTicks();
	if (uiTicks > uiMaxTicks)
	{
		//The host can't keep up: the computer's time falls behind (the start goes back by the ticks not run, so the next
		//target is from where it got to; it may wrap, but the targets made from it don't).
		muiStartTicks -= uiTicks - uiMaxTicks;
		uiTicks = uiMaxTicks;
	}
	return uiTicks;
}

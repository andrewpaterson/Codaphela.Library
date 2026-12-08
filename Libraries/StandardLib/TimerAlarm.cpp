/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "TimerAlarm.h"
#include "Action.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Init(CAction* pcAction, const char* szTimerName, int64 iTime, bool bRepeat)
{
	mpcAction = pcAction;
	miTime = iTime;
	mbRepeat = bRepeat;
	miId = 0;
	mszName.Init(szTimerName);  //Not to be confused with the action name.
	Reset();
	Start();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Reset(void)
{
	miRemainingTime = miTime;
	mbWaitForFirstUpdate = true;
	mbRunning = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Kill(void)
{
	Stop();
	mszName.Kill();
	mpcAction = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Start(void)
{
	mbRunning = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Stop(void)
{
	mbRunning = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float CTimerAlarm::Update(void)
{
	int64			iTimeOver;
	float			fOver;
	STimerData		sTimerData;

	if (!mbRunning)
	{
		return -1.0f;
	}

	if (mbWaitForFirstUpdate)
	{
		mbWaitForFirstUpdate = false;
		return -1.0f;
	}

	miRemainingTime -= gcTimer.miUpdateTime;
	iTimeOver = miRemainingTime;
	if (miRemainingTime <= 0)
	{
		if (mbRepeat)
		{
			//Overrun by more than a period, it fires once, in step with its period, rather than on every Update.
			miRemainingTime = miTime + miRemainingTime;
			if ((miRemainingTime <= 0) && (miTime > 0))
			{
				miRemainingTime = miTime - ((-miRemainingTime) % miTime);
			}
		}
		else
		{
			mbRunning = false;
		}
	}

	//How far past the time it is, as a fraction of the time.  A timer with no time is always due.
	if (miTime > 0)
	{
		fOver = ((float)(-iTimeOver)) / ((float)miTime);
	}
	else
	{
		fOver = 0.0f;
	}
	if (fOver >= 0.0f)
	{
		sTimerData.szTimerName = mszName.Text();
		sTimerData.fOversleep = fOver;
		mpcAction->Call(&sTimerData);
	}
	return fOver;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTimerAlarm::Pause(int64 iPauseTime)
{
	miRemainingTime += iPauseTime;
}


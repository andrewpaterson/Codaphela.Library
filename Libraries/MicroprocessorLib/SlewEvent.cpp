/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/Logger.h"
#include "Voltage.h"
#include "Timeline.h"
#include "LogicPort.h"
#include "Trace.h"
#include "DriveEvent.h"
#include "SlewEvent.h"


//////////////////////////////////////////////////////////////////////////
//
// Makes a slew iDelay from now and adds it to the timeline, which owns
// it.  NULL if it couldn't be added.
//
//////////////////////////////////////////////////////////////////////////
CSlewEvent* CSlewEvent::Schedule(CLogicPort* pcPort, float32 fEndVoltage, int64 iDelay, CTimeline* pcTimeline, int64 iTimeConstant)
{
	CSlewEvent*	pcEvent;

	pcEvent = NewMalloc<CSlewEvent>();
	pcEvent->Init(pcPort, pcTimeline->GetTime() + iDelay, fEndVoltage, iTimeConstant);
	if (pcTimeline->AddNewFutureEvent(pcEvent))
	{
		return pcEvent;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The start voltage and slew time are worked out when it executes.
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::Init(CLogicPort* pcPort, int64 iTime, float32 fEndVoltage, int64 iTimeConstant)
{
	CPortOutputEvent::Init(pcPort, iTime);
	mfStartVoltage = NoVoltage();
	mfEndVoltage = fEndVoltage;
	miSlewTime = -1;
	miTimeConstant = iTimeConstant;
}


//////////////////////////////////////////////////////////////////////////
//
// For a loaded event.
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::Init(CLogicPort* pcPort, int64 iTime, int64 iID, float32 fStartVoltage, float32 fEndVoltage, int64 iSlewTime, int64 iTimeConstant)
{
	CPortOutputEvent::Init(pcPort, iTime, iID);
	mfStartVoltage = fStartVoltage;
	mfEndVoltage = fEndVoltage;
	miSlewTime = iSlewTime;
	miTimeConstant = iTimeConstant;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::Execute(CTimeline* pcTimeline)
{
	CPortOutputEvent::Execute(pcTimeline);
	mpcPort->SlewEvent(pcTimeline, this);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts from the voltage the port is driving now, or the family's low
// voltage out when it drives nothing, and works out the slew time.  The
// port's later drives are replaced by one at the end of the slew, which
// is returned.  NULL when the chip has no power.
//
// An undriven trace takes the new level at once: the slew starts at its
// end voltage.  Logicim slews it up from the low voltage out, so an
// undriven trace being driven high read low for a while, see
// CLogicPort::TraceSlew.
//
// An RC curve starts from where the port's last curve has got to (or the
// trace's voltage) as it is, and takes RC_CURVE_TIME_CONSTANTS of its
// time constant, power or not.
//
//////////////////////////////////////////////////////////////////////////
CDriveEvent* CSlewEvent::Update(CTimeline* pcTimeline)
{
	CVoltageConfigurationSource*	pcVoltageConfiguration;
	float32							fVcc;
	int64							iNowTime;
	float32							fStartVoltage;
	float32							fPortVoltage;
	CArrayEventPtr					apcDriveEvents;

	pcVoltageConfiguration = mpcPort->GetVoltageConfigurationSource();
	fVcc = mpcPort->GetVCC(miTime);

	iNowTime = pcTimeline->GetTime();
	if ((mpcPort->GetTrace() != NULL) && !IsVoltage(mpcPort->GetTrace()->GetVoltage(iNowTime)))
	{
		mfStartVoltage = mfEndVoltage;
	}
	else if (miTimeConstant > 0)
	{
		mfStartVoltage = mpcPort->GetVoltageOut(iNowTime);
		if (!IsVoltage(mfStartVoltage) && (mpcPort->GetTrace() != NULL))
		{
			mfStartVoltage = mpcPort->GetTrace()->GetVoltage(iNowTime);
		}
		if (!IsVoltage(mfStartVoltage))
		{
			mfStartVoltage = mfEndVoltage;
		}
	}
	else
	{
		fStartVoltage = CalculateStartVoltage(iNowTime, pcVoltageConfiguration, fVcc);
		fPortVoltage = CalculateVoltageAtTime(iNowTime, fStartVoltage);
		mfStartVoltage = pcVoltageConfiguration->CalculateStartVoltage(fPortVoltage, fVcc);
	}

	if (miTimeConstant > 0)
	{
		miSlewTime = (mfStartVoltage != mfEndVoltage) ? RC_CURVE_TIME_CONSTANTS * miTimeConstant : 1;
	}
	else
	{
		miSlewTime = CalculateSlewTime(pcVoltageConfiguration, fVcc);
	}
	if (miSlewTime == MAX_INT64)
	{
		return NULL;
	}

	if (miSlewTime < 1)
	{
		gcLogger.Error2(__METHOD__, " Slew time must be in the future.", NULL);
		miSlewTime = MAX_INT64;
		return NULL;
	}

	apcDriveEvents.Init();
	mpcPort->GetFutureDriveEvents(miTime, &apcDriveEvents);
	if (apcDriveEvents.NumElements() > 0)
	{
		pcTimeline->RemoveAll(&apcDriveEvents);
	}
	apcDriveEvents.Kill();

	return CDriveEvent::Schedule(mpcPort, miSlewTime, mfEndVoltage, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The time to slew from the start to the end voltage at the family's
// rate, truncated but at least 1, as an output turned back just after it
// started to change has less than that to go; MAX_INT64 with no power.
//
//////////////////////////////////////////////////////////////////////////
int64 CSlewEvent::CalculateSlewTime(CVoltageConfigurationSource* pcVoltageConfiguration, float32 fVcc)
{
	float32	fVoltageDiff;
	float32	fVoltsPerTime;
	int64	iSlewTime;

	fVoltageDiff = mfEndVoltage - mfStartVoltage;
	if (fVoltageDiff == 0)
	{
		return 1;
	}

	fVoltsPerTime = (fVoltageDiff > 0) ? pcVoltageConfiguration->GetVoltsPerTimeLowToHigh(fVcc) : pcVoltageConfiguration->GetVoltsPerTimeHighToLow(fVcc);
	if (IsInfinite(fVoltsPerTime))
	{
		return MAX_INT64;
	}
	iSlewTime = (int64)(fabsf(fVoltageDiff) / fVoltsPerTime);
	return (iSlewTime > 0) ? iSlewTime : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What the port drives now; if nothing, the trace's voltage when only
// pulls hold it, else the family's low voltage out.
//
//////////////////////////////////////////////////////////////////////////
float32 CSlewEvent::CalculateStartVoltage(int64 iNowTime, CVoltageConfigurationSource* pcVoltageConfiguration, float32 fVcc)
{
	float32	fVoltage;
	CTrace*	pcTrace;

	fVoltage = mpcPort->GetVoltageOut(iNowTime);
	if (IsVoltage(fVoltage))
	{
		return fVoltage;
	}
	pcTrace = mpcPort->GetTrace();
	if ((pcTrace != NULL) && !pcTrace->HasStrongDriver(iNowTime))
	{
		fVoltage = pcTrace->GetVoltage(iNowTime);
		if (IsVoltage(fVoltage))
		{
			return fVoltage;
		}
	}
	return pcVoltageConfiguration->GetVoltageOut(false, fVcc);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CSlewEvent::CalculateVoltageAtTime(int64 iTime, float32 fStartVoltage)
{
	CPortOutput	cOutput;

	CopyOutput(&cOutput);
	return cOutput.CalculateVoltageAtTime(iTime, fStartVoltage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CSlewEvent::GetVoltage(int64 iTime)
{
	CPortOutput	cOutput;

	CopyOutput(&cOutput);
	return cOutput.GetVoltage(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSlewEvent::ForTime(int64 iTime)
{
	CPortOutput	cOutput;

	CopyOutput(&cOutput);
	return cOutput.ForTime(iTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CSlewEvent::GetEndTime(void)
{
	CPortOutput	cOutput;

	CopyOutput(&cOutput);
	return cOutput.GetEndTime();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::CopyOutput(CPortOutput* pcOutput)
{
	pcOutput->InitSlew(miTime, mfStartVoltage, mfEndVoltage, miSlewTime, miTimeConstant);
}


//////////////////////////////////////////////////////////////////////////
//
// The port's debug string.
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::AppendDebugString(CChars* psz)
{
	mpcPort->AppendDebugString(psz);
}


//////////////////////////////////////////////////////////////////////////
//
// Like "Slew: Time [1024] 0.2V -> 3.1V".
//
//////////////////////////////////////////////////////////////////////////
void CSlewEvent::PrintShort(CChars* psz)
{
	CPortOutputEvent::PrintShort(psz);
	psz->Append(' ');
	AppendVoltage(psz, mfStartVoltage);
	psz->Append(" -> ");
	AppendVoltage(psz, mfEndVoltage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CSlewEvent::GetStartVoltage(void) const { return mfStartVoltage; }
float32 CSlewEvent::GetEndVoltage(void) const { return mfEndVoltage; }
int64 CSlewEvent::GetSlewTime(void) const { return miSlewTime; }
int64 CSlewEvent::GetTimeConstant(void) const { return miTimeConstant; }


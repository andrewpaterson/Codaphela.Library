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
#ifndef __LOGIC_PORT_H__
#define __LOGIC_PORT_H__
#include "Port.h"
#include "PortOutput.h"
#include "Trace.h"
#include "LogicSignal.h"
#include "VoltageConfigurationSource.h"
#include "Event.h"


//Logicim's LogicPort: a chip's input or output on an analog CTrace.  Writing a value schedules a CSlewEvent after the
//family's hold time; when it executes the port slews its trace to the new voltage, schedules a CDriveEvent at the end
//of the slew, and the other logic ports on the trace schedule a CTransitionEvent for when the voltage crosses their
//input threshold.  A transition tells the chip, through its CPins, that an input has changed.  An undriven trace being
//driven takes the new level at once and the other ports see a transition next tick; Logicim slews it from the low
//voltage out, so driving low from undriven went unseen and driving high read low for a while.  Reading compares the
//trace's voltage with the family's input thresholds.  The family's voltages scale with the chip's VCC.
//
//A logic port is a CLogicSignal so a chip's pins can be wired to it or to an ideal CMetaTrace.
//
//The port keeps its pending events in time order, see CPortEvent; the timeline owns them.  What it drives its trace
//with is a CPortOutput copied from its last executed output event, as the timeline frees the event.
//
//An open drain output with an internal pull-up (SetPullUp), as a DS1813's reset, drives low strongly and, when it
//isn't driving, pulls its trace weakly to its chip's VCC.  An RS-232 receiver's input pulls it to ground (SetPullDown).
//
//An output with a resistor in series (SetSeriesResistance), that is on its trace as one, drives it as weakly as a pull:
//what drives it strongly wins, and with nothing else on it the trace follows as the resistor charges it.
//
//A chip whose times aren't its family's, a processor, gives a port its own (SetOutputDelay): from being written to
//halfway between its levels, and from letting go to being off.  Its family then has only the slew.
//
//The port remembers what it was last told to write (EPortWritten) so that when its chip's VCC changes, as a supply
//ramps, it can write it again at the new VCC (VccChanged).  WriteHalf drives VCC/2, neither high nor low, for an
//output whose chip came up from power not knowing what it remembers (EPowerUpState).
enum EPortWritten
{
	PW_None,
	PW_Low,
	PW_High,
	PW_Half,
	PW_Impedance,
	PW_Unknown,  //It drives, but to what isn't known, as an input its level comes from is undriven.
};


class CPins;
class CPowerInPort;
class CPortEvent;
class CDriveEvent;
class CSlewEvent;
class CTransitionEvent;
//Design page: Docs/libraries/microprocessorlib/logic.md
class CLogicPort : public CPort, public CLogicSignal
{
CONSTRUCTABLE(CLogicPort);
protected:
	CVoltageConfigurationSource*	mpcVoltageConfigurationSource;
	CLinkedList						mcEvents;  //Those pending, of their SEventNodes, the earliest first.
	CPortOutput						mcOutput;
	EPortWritten					meWritten;
	float32							mfPullUpResistance;  //0 for none.
	bool							mbPullDown;  //It's to ground.
	float32							mfSeriesResistance;  //Between its output and its trace, 0 for none.
	CPowerInPort*					mpcSupply;  //The VCC it's powered from, NULL for its chip's first.
	int64							miOutputDelay;  //Its chip's own time for its output, 0 for its family's.
	size							muiWatched;  //Where a signal watch keeps what it knows of the port, if it watches it.
	bool							mbLetGoAssumed;  //How long it takes to let go isn't measured, nor in a datasheet.

public:
			void							Init(EPortType eType, CPins* pcPins, const char* szName, CVoltageConfigurationSource* pcVoltageConfigurationSource);
	virtual void							Kill(void);

			void							Add(CPortEvent* pcEvent);
			void							Remove(CPortEvent* pcEvent);
			size							NumEvents(void) const;
			CPortEvent*						GetEvent(size uiIndex);
			CPortEvent*						GetFirstEvent(void) const;

			void							WriteBool(CTimeline* pcTimeline, bool bValue);
	virtual void							Write(CTimeline* pcTimeline, bool bValue);
	virtual void							WriteImpedance(CTimeline* pcTimeline);
			void							WriteUnknown(CTimeline* pcTimeline);
			void							WriteThrough(CTimeline* pcTimeline, STraceValue sInput, bool bInverting);
			void							WriteHalf(CTimeline* pcTimeline);
			void							WriteCurve(CTimeline* pcTimeline, float32 fVoltage, int64 iTimeConstant, int64 iDelay);
			bool							IsHalf(void) const;
			EPortWritten					GetWritten(void) const;
			bool							IsDriving(void) const;  //As it last was told to, to whatever level.
			void							VccChanged(CTimeline* pcTimeline, float32 fOldVcc);
	virtual void							ReadTraceLevel(CTimeline* pcTimeline);
			STraceValue						ReadValue(int64 iTime);
	virtual STraceValue						Read(CTimeline* pcTimeline);
			STraceValue						ReadHeld(CTimeline* pcTimeline);

	virtual void							Disconnect(CTimeline* pcTimeline);
			void							RemoveEvents(CTimeline* pcTimeline);
	virtual void							TraceConnected(CTimeline* pcTimeline);
	virtual void							TraceUndriven(CTimeline* pcTimeline);
	virtual void							TraceVoltageChanged(CTimeline* pcTimeline, float32 fOldVoltage);
	virtual void							Reset(void);
	virtual bool							IsLogicPort(void) const;
	virtual float32							GetVoltageOut(int64 iTime);
	virtual float32							GetDrive(int64 iTime, float32* pfResistance);
	virtual bool							IsHolding(int64 iTime, float32 fVoltage, float32 fHoldVoltage);
			void							SetPullUp(float32 fResistance);
			void							SetPullDown(float32 fResistance);
			float32							GetPullUp(void) const;
			void							SetSeriesResistance(float32 fResistance);
			float32							GetSeriesResistance(void) const;
			void							OutputChanged(void);
			void							SetOutputDelay(int64 iDelay);
			void							SetLetGoAssumed(bool bAssumed);
			bool							IsLetGoAssumed(void) const;
			void							SetWatched(size uiWatched);
			size							GetWatched(void) const;
			void							SetSupply(CPowerInPort* pcSupply);
			CPowerInPort*					GetSupply(void) const;

			void							DriveEvent(CTimeline* pcTimeline, CDriveEvent* pcDriveEvent);
			void							SlewEvent(CTimeline* pcTimeline, CSlewEvent* pcSlewEvent);
	virtual bool							TraceSlew(CTimeline* pcTimeline, CPortOutput* pcSlew, bool bTraceWasUndriven = false, float32 fPass = TRACE_PASS_ALL);
			bool							TraceSlewsInProgress(CTimeline* pcTimeline);
	virtual void							TransitionEvent(CTimeline* pcTimeline, CTransitionEvent* pcEvent);
			void							GetFutureDriveEvents(int64 iTime, CArrayEventPtr* papcDriveEvents);
			void							GetOutputEventsAfter(int64 iTime, CArrayEventPtr* papcOutputEvents);

			void							SetVoltageConfigurationSource(CVoltageConfigurationSource* pcSource);
			CVoltageConfigurationSource*	GetVoltageConfigurationSource(void) const;
			CPortOutput*					GetOutput(void);
			float32							GetVCC(int64 iTime);
			float32							GetGND(int64 iTime);
			CPins*							GetPins(void) const;
			void							AppendEvents(CChars* psz);

protected:
			void							WriteVoltage(CTimeline* pcTimeline, float32 fOutVoltage);
			void							WriteNoVoltage(CTimeline* pcTimeline);
			void							ScheduleDrive(CTimeline* pcTimeline, float32 fVoltage, int64 iDelay);
			int64							GetHalfSlewTime(float32 fVcc);
			STraceValue						GetValue(float32 fVoltage, int64 iTime);
			bool							CreateTransitionEventFromVoltage(CTimeline* pcTimeline, float32 fVoltage);
			void							NotifyTraceChange(CTimeline* pcTimeline, float32 fVoltageBefore);
			void							FollowWeakCurve(CTimeline* pcTimeline);
			bool							TraceSlewsOn(CTimeline* pcTimeline, CTrace* pcTrace, float32 fPass);
			int64							CalculateLowTransitionTime(CPortOutput* pcSlew, float32 fStartVoltage, float32 fLowVoltageIn);
			int64							CalculateHighTransitionTime(CPortOutput* pcSlew, float32 fStartVoltage, float32 fHighVoltageIn);
};


typedef CArrayTemplatePtr<CLogicPort>	CArrayLogicPortPtr;


#endif // __LOGIC_PORT_H__


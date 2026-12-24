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
#ifndef __SIGNAL_WATCH_H__
#define __SIGNAL_WATCH_H__
#include "BaseLib/HashMapTemplate.h"
#include "TraceValue.h"
#include "ChipInputs.h"


//How far apart what two outputs drive a trace to is before they fight over it, in volts: more than a 3.3V part's high and
//a TTL one's differ by.
#define SIGNAL_FIGHT_VOLTAGE	0.5f

//How long what is still so once the circuit has settled lasts: until something changes it (CSignalWatch::Settled).
#define SIGNAL_LASTING			MAX_INT64


class CCircuit;
class CIntegratedCircuit;
class CTrace;


//Two ports that have driven a trace, or two traces joined by a switch, to different levels, and the longest they have
//without a break.  One that ended as a port let go whose time to is only taken to be what it is
//(CLogicPort::SetLetGoAssumed) is kept apart.
struct SSignalFight
{
	CLogicPort*		pcPort;
	CPort*			pcOther;
	int64			iStarted;  //-1 while they aren't.
	int64			iLongest;
	int64			iLongestAt;  //When that began.
	int64			iLongestAssumed;
	int64			iLongestAssumedAt;

	void	Init(CLogicPort* pcThePort, CPort* pcTheOther);
	void	Ended(int64 iTime, bool bAssumed);
};


//A chip's input that is used while nothing drives its trace, nor pulls it: a control for longer than the trace holds its
//level, or an input taken in.
struct SSignalFloat
{
	CLogicPort*		pcPort;
	CLogicPort*		pcClock;  //What took it in, NULL for a control.
	int64			iLongest;  //Of a control.
	int64			iAt;  //When that began, or when it was first taken in.
};


//A pin whose level the watch follows: a control, a clock, or what an input is only taken in while.
struct SSignalWatched
{
	CLogicPort*		pcPort;
	bool			bControl;
	ETraceValue		eLevel;  //The last high or low.
	ETraceValue		eBefore;  //And the one before,
	int64			iChanged;  //which it was until then.
	int64			iFloating;  //Since when nothing has driven it, -1 while something does.
	CArrayInt		aiTaken;  //Of the inputs, those it's the clock of.
};


//Watches a circuit as it runs for what its chips don't show and a real one suffers: outputs that fight, and inputs that
//float while they matter (see CChipInputs).  The timeline has it (CTimeline::SetSignalWatch), and the ports tell it as
//their outputs change and as their chips see their inputs do.
//
//Outputs are compared by where they are slewing to, from when they start to.  An open drain's pull-up and a pull are no
//output.  What passes a switch is limited as it is for the trace (CTrace).  How long a fight lasts is kept, however
//short: a bus always changes hands within a fraction of a nanosecond of being let go of.
//
//What drives the circuit from outside it is left out (LeaveOut), and so is the floating of a trace that something outside
//it may drive.  An input that no output is wired to never does anything else, so isn't told of either, nor is one whose
//output drives but to what isn't known (PW_Unknown).
//
//The circuit mustn't be changed while it's watched.  What it found is there after Stop, while the circuit is.
class CSignalWatch
{
protected:
	CTimeline*								mpcTimeline;  //NULL while it isn't watching.
	CArrayTemplatePtr<CPortHolder>			mapcOutside;
	CArrayTracePtr							mapcOutsideTraces;
	CArrayTemplatePtr<SSignalWatched>		mapsWatched;
	CHashMapTemplate<CLogicPort*, size>		mcWatched;  //Each one's index.
	CArrayChipInput							masTaken;
	CArrayTemplate<SSignalFight>			masFights;
	CArrayTemplate<SSignalFloat>			masFloats;

public:
	void			Init(void);
	void			Kill(void);

	void			LeaveOut(CIntegratedCircuit* pcDriver);
	void			LeaveOut(CTrace* pcTrace);
	void			Start(CCircuit* pcCircuit, CTimeline* pcTimeline);
	void			Settled(void);
	void			Stop(void);

	void			OutputChanged(CLogicPort* pcPort);
	void			TraceJoined(CTrace* pcTrace);
	void			InputChanged(CLogicPort* pcPort);

	size			NumFights(void) const;
	SSignalFight*	GetFight(size uiIndex);
	size			NumFloats(void) const;
	SSignalFloat*	GetFloat(size uiIndex);

protected:
	void			AddInputs(CIntegratedCircuit* pcChip);
	SSignalWatched*	Watch(CLogicPort* pcPort);
	SSignalWatched*	GetWatched(CLogicPort* pcPort);
	bool			IsOutside(CTrace* pcTrace);
	bool			GetOutput(CPort* pcPort, float32 fPass, float32* pfVoltage);
	float32			GetPass(CTrace* pcFrom, CTrace* pcTo);
	bool			IsFighting(CPort* pcPort, CPort* pcOther);
	void			CheckFights(void);
	void			AddFights(CLogicPort* pcPort);
	void			AddFights(CLogicPort* pcPort, CTrace* pcTrace);
	bool			IsLetGo(CLogicPort* pcPort);
	bool			AreLetGo(CLogicPort* pcPort, CTrace* pcTrace, size* puiLetGo);
	bool			AreControlsKnown(CIntegratedCircuit* pcChip);
	void			FollowFloating(SSignalWatched* psWatched);
	void			AddFloat(CLogicPort* pcPort, CLogicPort* pcClock, int64 iLongest, int64 iAt);
	bool			WasAt(CLogicPort* pcPort, bool bHigh);
	void			CheckTaken(SSignalWatched* psClock, bool bRising);
};


#endif // __SIGNAL_WATCH_H__


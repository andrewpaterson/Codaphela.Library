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
#ifndef __TRACE_H__
#define __TRACE_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayTemplate.h"
#include "Port.h"
#include "PortOutput.h"


//A trace's capacitance unless whoever builds the circuit knows better: a few centimetres of track and its pads.
#define TRACE_CAPACITANCE	3e-12f

//How long what a trace was at when it was let go is still there to be read (GetHeldVoltage), in nanoseconds.  Its
//capacitance holds it for far longer; this is a few gates' delay.
#define TRACE_HELD_TIME		10

//More than any voltage: nothing between two traces limits what passes.
#define TRACE_PASS_ALL		1e30f


//A trace that another reaches through switches that are on: the most the switches between them pass, the level from
//which a drive only raises and doesn't hold (see CTrace), and the voltage it was at before a change (CTraceChange).
class CTrace;
struct STraceReach
{
	CTrace*		pcTrace;
	float32		fPass;
	float32		fHold;
	float32		fVoltage;
};


typedef CArrayTemplate<STraceReach>	CArrayTraceReach;


class CTraceDrives;


//Logicim's Trace: an analog wire.  Its voltage is the average of what the ports connected to it drive it with, NaN
//when nothing drives it.  Only strong drives count while there are any; with none its weak drives (pulls, see
//CPort::GetDrive) set it, sharing by conductance as a divider does.  When it stops being driven its ports are told,
//see NotifyUndriven, and it is NaN from then, though GetHeldVoltage has what it was at for a few nanoseconds more.
//It doesn't own its ports.  Every trace gets the next id unless it is given one.
//
//Let go by its last strong driver, or its pulls' level moving, a weakly held trace doesn't jump: it curves from where
//it was to its pulls' level, an RC curve of the pulls' resistance in parallel and its capacitance (SetCapacitance), and
//its logic ports are told as for a slew, so each transitions where the curve crosses its threshold (see
//NotifyVoltageChanged).  A strong driver taking it ends the curve.
//
//A switch that is on joins the traces of the two ports either side of it (CPort::Join), and each trace is then driven by
//what drives the other, but by no more than the switch passes: a field effect transistor conducts only while one side is
//far enough below its gate.  So a drive below the level the switch holds to drives the traces beyond as it does its own,
//and one at or above it only raises them, as far as the switch passes: it doesn't stop a pull taking a trace higher.
//A supply holds its trace whatever is beyond a switch, and nothing passes through its trace to another.
//Which traces are joined is worked out each time (GetReached), so nothing is left behind when a switch turns off.
//
//Most reads are of a trace that an output is holding still.  Its voltage is kept (mfSteadyVoltage) until a drive on it
//changes, which a port tells it of (DriveChanged).  While one output slews it alone, that port is asked and not the others
//(mpcMover).  Neither is kept for a trace held weakly, whose pulls' supplies move, or joined to others.
class CTrace
{
protected:
	CArrayPortPtr	mapcConnectedPorts;
	int64			miID;
	float32			mfCapacitance;  //Farads.
	CPortOutput		mcWeakCurve;  //None while there is no curve.
	float32			mfHeldVoltage;  //When it last stopped being driven.
	int64			miLetGoTime;
	size			muiJoins;  //Of its ports, those joined to another by a switch.
	CArrayPortPtr	mapcDrivers;  //Of its ports, in the order connected, those that can drive it: every logic port is one.
	CArrayPortPtr	mapcSupplies;  //And its power out ports.
	float32			mfSteadyVoltage;  //What strong drives hold it at, until one of them changes,
	int64			miSteadyFrom;  //from this time.  MAX_INT64 while it isn't known.
	int64			miMovingUntil;  //The last time that a drive on it could move by itself, as one slewing does.
	int64			miLastBegan;  //When the last of the outputs that have been on it begins.
	CPort*			mpcMover;  //The only port that drives it strongly while that port slews, NULL while it isn't known,
	int64			miMoverFrom;  //from this time.
	bool			mbReaching;  //While what drives the traces joined to it is being worked out.

public:
	void			Init(void);
	void			Init(int64 iID);
	void			Kill(void);

	float32			GetVoltage(int64 iTime);
	float32			GetHeldVoltage(int64 iTime);
	float32			GetShortVoltage(int64 iTime);
	float32			GetMinimumVoltage(int64 iTime);
	float32			GetMaximumVoltage(int64 iTime);
	bool			HasStrongDriver(int64 iTime);
	float32			GetWeakVoltage(int64 iTime, float32* pfResistance);
	void			SetCapacitance(float32 fCapacitance);
	float32			GetCapacitance(void) const;
	CPortOutput*	GetWeakCurve(void);
	void			StopWeakCurve(void);
	void			EndStaleWeakCurve(int64 iTime);
	bool			HasLogicDriver(int64 iTime);
	void			AppendVoltage(CChars* psz, int64 iTime);

	void			Connect(CPort* pcPort);
	void			NotifyUndriven(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept);
	void			NotifyVoltageChanged(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept);
	void			NotifySupplyChanged(CTimeline* pcTimeline, float32 fOldVoltage, CPort* pcExcept);
	void			NotifyConnected(CTimeline* pcTimeline, CPort* pcExcept);
	void			NotifySlew(CTimeline* pcTimeline, CPortOutput* pcSlew, bool bWasUndriven, CPort* pcExcept, float32 fPass = TRACE_PASS_ALL);
	void			NotifySlewsInProgress(CTimeline* pcTimeline);
	void			Disconnect(CPort* pcPort);
	void			DriveChanged(CPortOutput* pcOutput);
	size			NumConnectedPorts(void) const;
	CPort*			GetConnectedPort(size uiIndex);
	size			NumDrivers(void) const;
	CPort*			GetDriver(size uiIndex);
	int64			GetID(void) const;
	void			PortJoined(bool bJoined);
	bool			HasJoins(void) const;
	bool			HasSupply(void) const;
	void			GetReached(CArrayTraceReach* pasReached);

	static int64	GetID(CTrace* pcTrace);
	static void		ResetNextID(void);

protected:
	void			GetDrives(int64 iTime, CTraceDrives* pcDrives);
	bool			GetSupplyVoltage(int64 iTime, float32* pfVoltage);
	void			RemovePort(CArrayPortPtr* papcPorts, CPort* pcPort);
	void			AddReachedDrives(int64 iTime, CTraceDrives* pcDrives);
	bool			AddReachedThrough(CTrace* pcFrom, float32 fPass, float32 fHold, CArrayTraceReach* pasReached);
	float32			GetWeakCapacitance(float32 fWeakVoltage);
	bool			HasOwnLogicDriver(int64 iTime);
};


typedef CArrayTemplatePtr<CTrace>	CArrayTracePtr;


#endif // __TRACE_H__


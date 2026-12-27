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
#ifndef __PORT_H__
#define __PORT_H__
#include "BaseLib/Constructable.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "PortType.h"


//Logicim's Port: a connection from a CPortHolder, usually a chip's CPins, to an analog CTrace.  A port is made with
//NewMalloc and its Init adds it to its holder, which owns it from then on and kills and frees it.  Killing a port
//disconnects it from its trace, so ports are killed before their traces, see CCircuit.
//
//Connect builds a circuit before the simulation starts.  ConnectLive wires a port while it runs, as Logicim's editor
//does: the port sees its trace's level, and if connecting it drives an undriven trace the other ports on the trace see
//the new level too.  Disconnect, while it runs, is the reverse: if the trace was driven the port sees undriven, and if
//disconnecting it leaves the trace undriven so do the trace's other ports.  Kill disconnects without telling anyone.
//
//Logicim's OutputPortHelper.getPortOutputVoltage is GetVoltageOut here: the voltage the port drives its trace with,
//NaN for ports that don't drive.
//
//TraceVoltageChanged tells a port that its trace's voltage has moved without a slew: a supply on it has stepped, as it
//ramps (CPowerOutPort), or its last strong driver has let go of it, leaving it to its pulls.  A power port tells its
//holder, so a chip sees its power change; a logic port tells its chip if its trace is now at another level.
//
//GetDrive is what a port drives its trace with and how strongly: no resistance is a strong drive (an output, a supply),
//a resistance a weak one (a pull, CPullPort, or an open drain output's pull-up).  A trace's strong drives win over its
//weak ones (CTrace::GetVoltage).  A port that never drives anything (a chip's power port, a wire's end) says so with
//CanDrive, and its trace doesn't ask it.
//
//A switch that is on (CBusSwitch) joins its two ports, and through them their traces (see CTrace): each then sees what
//drives the other, up to the pass voltage, and a drive at or above the hold voltage only raises it.  Joining and
//unjoining tell no one: the switch tells the traces' ports what changed with a CTraceChange.
class CTimeline;
class CTrace;
class CPortHolder;
class CPort : public CConstructable
{
CONSTRUCTABLE(CPort);
protected:
	EPortType		meType;
	CChars			mszName;
	CTrace*			mpcTrace;
	CPortHolder*	mpcHolder;
	bool			mbExplicit;
	CPort*			mpcJoined;  //The other side of the switch the port is on, while it's on.
	float32			mfPassVoltage;
	float32			mfHoldVoltage;

public:
			void			Init(EPortType eType, const char* szName, CPortHolder* pcHolder);
	virtual void			Kill(void);

			bool			Connect(CTrace* pcTrace);
			bool			Connect(CTrace* pcTrace, bool bExplicit);
			bool			ConnectLive(CTrace* pcTrace, CTimeline* pcTimeline);
	virtual void			Disconnect(CTimeline* pcTimeline);
			void			TraceKilled(void);
	virtual void			TraceConnected(CTimeline* pcTimeline);
	virtual void			TraceUndriven(CTimeline* pcTimeline);
	virtual void			TraceVoltageChanged(CTimeline* pcTimeline, float32 fOldVoltage);
	virtual void			Reset(void);

	virtual bool			IsLogicPort(void) const;
	virtual bool			IsPowerIn(void) const;
	virtual bool			CanDrive(void) const;
	virtual float32			GetVoltageOut(int64 iTime);
	virtual float32			GetDrive(int64 iTime, float32* pfResistance);
	virtual bool			IsHolding(int64 iTime, float32 fVoltage, float32 fHoldVoltage);

			void			Join(CPort* pcOther, float32 fPassVoltage, float32 fHoldVoltage);
			void			Unjoin(void);
			bool			IsJoined(void) const;
			CPort*			GetJoined(void) const;
			float32			GetPassVoltage(void) const;
			float32			GetHoldVoltage(void) const;

			const char*		GetName(void) const;
			EPortType		GetPortType(void) const;
			CTrace*			GetTrace(void) const;
			int64			GetTraceID(void) const;
			CPortHolder*	GetHolder(void) const;
	virtual void			AppendDescription(CChars* psz);
	virtual void			AppendDebugString(CChars* psz);
			void			AppendType(CChars* psz);

protected:
			void			SetJoined(CPort* pcOther, float32 fPassVoltage, float32 fHoldVoltage);
};


typedef CArrayTemplatePtr<CPort>	CArrayPortPtr;


#endif // __PORT_H__


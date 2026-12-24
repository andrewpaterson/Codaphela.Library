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
#ifndef __STORAGE_REGISTER_H__
#define __STORAGE_REGISTER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"
#include "KnownBits.h"


#define SHIFT_REGISTER_TYPE			"Shift Register"
#define REGISTERED_COUNTER_TYPE		"Registered Counter"


//The pins of a shift register or counter with a storage register, in order.
enum EStorageRegisterRole
{
	SGR_Input,
	SGR_InputClock,
	SGR_Reset,
	SGR_StorageClock,
	SGR_OutputEnable,
	SGR_Output,
	SGR_Last,
	SGR_Count,
};


//A shift register, as a 74LVC595, or a counter, as a 74HC590, whose bits a storage register takes for its outputs, so they
//only change when told to.
//
//The shift register takes "DS" as its lowest bit, and moves the others up one, as "SHCP" rises, and its highest is "Q7S"
//out, the next one's DS.  The counter counts as "CPC" rises while active low "CE" is low, and its active low "RCO" is low
//while it's at its greatest.  "MR" (the counter's "MRC") low clears either at once, but not the storage.
//
//"STCP" (the counter's "CPR") rising stores the bits.  If it rises together with the other clock it stores them as they were
//before it: with the two clocks tied the outputs are one clock behind.  "Q0" up drive what is stored while "OE" is low.
//
//The bits, the bits stored and the clocks' levels are what it remembers.  A bit unknown at power up (EPowerUpState), or
//shifted in from a DS neither high nor low, is unknown wherever it goes; an unknown count stays so until it is cleared.
//Its pins are a CGroupPins of GetRoles' roles.
class CStorageRegister : public CIntegratedCircuit
{
CONSTRUCTABLE(CStorageRegister);
protected:
	bool		mbShift;
	SKnownBits	msBits;
	SKnownBits	msBefore;  //The bits before their clock last rose, at miClocked.
	int64		miClocked;
	SKnownBits	msStored;
	SKnownBits	msLast;  //What Q7S or RCO is driven to.
	CClockEdge	mcInputClock;
	CClockEdge	mcStorageClock;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bShift);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			bool			IsShift(void) const;
			uint32			GetBits(void) const;
			uint32			GetStored(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits, bool bShift);

protected:
			uint32			GetMask(void);
			void			ClockInput(CTimeline* pcTimeline);
			void			ClockStorage(CTimeline* pcTimeline);
			void			ReadLast(SKnownBits* psLast);
			void			WriteLastChange(CTimeline* pcTimeline);
			void			WriteStored(CTimeline* pcTimeline, uint32 uiWhich);
};


#endif // __STORAGE_REGISTER_H__


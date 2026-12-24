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
#ifndef __FIFO_H__
#define __FIFO_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"
#include "KnownBits.h"


#define FIFO_TYPE			"FIFO"
#define FIFO_WORDS			16
#define FIFO_STAGE_TIME		24.0  //Nanoseconds for a word to move one place.


//The pins of a FIFO, in order.
enum EFifoRole
{
	FFR_Data,
	FFR_ShiftIn,
	FFR_ShiftOut,
	FFR_Reset,
	FFR_OutputEnable,
	FFR_Output,
	FFR_InputReady,
	FFR_OutputReady,
	FFR_Count,
};


//One of its places, the first the input's and the last the output's.
struct SFifoPlace
{
	SKnownBits	sWord;
	bool		bFull;
	int64		iSince;  //When it was last filled or emptied.
};


//A first in first out register of 16 words, as a 74HCT40105: "SI" rising puts "D0" up in its first place, and each word
//moves on to the next place whenever that is empty.  "SO" falling empties the last, whose word "Q0" up drive while "OE" is
//low.  "DIR" is high while the first is empty and "DOR" while the last is full, so another FIFO's DIR and DOR can be its SO
//and SI.
//
//A word takes FIFO_STAGE_TIME to move, so 360ns to reach the outputs of an empty FIFO, and an emptied place as long to get
//back to the input of a full one.  The datasheet gives no typical times for either, only the greatest, 400ns and 500ns at
//4.5V: this keeps to both.  SI rising with the first place full waits for it, for as long as it stays high, and SO falling
//with the last place empty does nothing.
//
//"MR" high empties every place at once, but leaves their words: the outputs stay until another gets to them.  Then SI, if
//it's high, puts in a word as MR falls.  Unknown at power up (EPowerUpState) it does nothing until MR has been high.  The
//places are what it remembers.  Its pins are a CGroupPins of GetRoles' roles.
class CFifo : public CIntegratedCircuit
{
CONSTRUCTABLE(CFifo);
protected:
	SFifoPlace	masPlaces[FIFO_WORDS];
	bool		mbUnknown;  //Which places are full, since power up.
	bool		mbWaiting;  //SI has risen and its word isn't in.
	SKnownBits	msReady;  //What DIR and DOR are driven to.
	CClockEdge	mcShiftIn;
	CClockEdge	mcShiftOut;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			ExecuteTick(CTimeline* pcTimeline) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			size			NumWords(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits);

protected:
			void			SetPlace(CTimeline* pcTimeline, size uiPlace, bool bFull);
			void			ShiftIn(CTimeline* pcTimeline);
			void			Empty(CTimeline* pcTimeline);
			bool			CanMove(CTimeline* pcTimeline, size uiPlace);
			void			SetLastWord(CTimeline* pcTimeline, SKnownBits* psWord);
			void			ReadReady(SKnownBits* psReady);
			void			WriteReadyChanges(CTimeline* pcTimeline);
};


#endif // __FIFO_H__


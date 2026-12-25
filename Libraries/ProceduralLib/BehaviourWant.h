/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BEHAVIOUR_WANT_H__
#define __BEHAVIOUR_WANT_H__
#include "BehaviourPlace.h"


//What drives what's done, the quickest first.
enum EBehaviourLevel
{
	BL_Reaction,	//At once: something has happened.
	BL_Act,			//In seconds.
	BL_Task,		//In minutes.
	BL_Need,		//In hours.
	BL_Duty,		//In days.
	BL_Tie,			//For as long as it lasts.
	BL_Num,
};


#define WANT_STRONGER	16	//How much stronger a want has to be to break in on another, so that nobody goes back and forth between two.


//Why something's done, kept so that it can be shown.
struct SReason
{
	uint8	uiLevel;	//EBehaviourLevel.
	uint8	uiWhat;		//Which need, duty or reaction, by its layer's own numbers.
	uint16	uiWho;		//Whom it has to do with, or BEHAVIOUR_NONE.

	void	Init(EBehaviourLevel eLevel, uint8 uiSetWhat, uint16 uiSetWho);
	bool	Is(const SReason* psOther) const;
};

DATA_OF_FIXED_WIDTH(SReason, 4);


//Something someone would do.
struct SWant
{
	uint16	uiTask;		//BEHAVIOUR_NONE for nothing.
	uint8	uiStrength;	//Of one kind for every level, so that a need can be told against a duty.
	uint8	uiPad;
	uint32	uiOffer;	//What it's to be done at, or ITEM_NONE.
	SReason	sReason;

	void	Init(void);
	void	Init(uint16 uiSetTask, uint8 uiSetStrength, uint32 uiSetOffer, EBehaviourLevel eLevel, uint8 uiWhat, uint16 uiWho);
	bool	BreaksIn(const SWant* psOther) const;
};

DATA_OF_FIXED_WIDTH(SWant, 12);


#endif // __BEHAVIOUR_WANT_H__


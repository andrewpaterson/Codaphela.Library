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
#ifndef __PERSON_LENDING_H__
#define __PERSON_LENDING_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


enum ELending
{
	LEN_Gift,		//They've bought it, and haven't given it yet.
	LEN_Given,
	LEN_Lent,
};


//Something that somebody has which is for its owner: a present, or what was lent to them.
struct SLentThing
{
	uint32	uiItem;
	uint16	uiFrom;		//Who has it, and takes it there.
	uint16	uiDay;		//Of the birthday, or when it's to be given back.
	uint16	uiKind;		//ELending.
	uint16	uiPad;
};

DATA_OF_FIXED_WIDTH(SLentThing, 12);


class CPersonWorld;
class CFileReader;
class CFileWriter;


//What people have for each other: presents that they've bought and not given yet, and what they've lent.
class CPersonLending
{
protected:
	CPersonWorld*				mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SLentThing>	masLent;

public:
	void		Init(CPersonWorld* pcWorld);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	size		Num(void) const;
	SLentThing*	Get(size uiLent);
	SLentThing*	Find(uint32 uiItem);
	void		Add(uint32 uiItem, uint16 uiFrom, uint16 uiOwner, uint16 uiDay, ELending eKind);
	bool		WouldGiveBack(SLentThing* psLent);
	uint32		FindToBorrow(uint16 uiWho, uint16 uiOf, uint16* puiOf);
	uint16		FindGiftFor(uint16 uiWho);
	void		FindWant(uint16 uiWho, SWant* psWant);
	bool		Do(uint16 uiWho, const STaskStep* psStep);
	void		Pass(void);
	void		ForgetFrom(uint16 uiWho);

protected:
	bool		HasLent(uint16 uiWho, bool bGift);
	bool		IsStillLent(SLentThing* psLent);
	SLentThing*	FindToTake(uint16 uiWho);
	bool		FetchTheirs(uint16 uiWho);
	bool		Give(uint16 uiWho);
	bool		Borrow(uint16 uiWho);
	void		Settle(uint32 uiItem);
};


#endif // __PERSON_LENDING_H__


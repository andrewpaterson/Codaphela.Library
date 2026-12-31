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
#ifndef __PERSON_GRIEF_H__
#define __PERSON_GRIEF_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


//What somebody who's gone was to whoever grieves for them, those they grieve for longest first.
enum ESorrow
{
	SO_Partner,
	SO_Child,
	SO_Parent,
	SO_Family,
	SO_Friend,
	SO_Known,			//At work, or next door.
	SO_Left,			//A partner parted from them,
	SO_Parted,			//or they did from a partner.
	SO_ParentsParted,

	SO_Num,
};


#define SORROW_CAME		0x01	//They've been with whoever died.
#define SORROW_FAREWELL	0x02	//They've said it.
#define SORROW_FLOWERS	0x04	//They've laid some.


//That somebody's sad, and for whom.
struct SSorrow
{
	uint16	uiWho;
	uint16	uiFor;		//BEHAVIOUR_NONE once somebody else has their number.
	uint16	uiDead;		//Which of those who've died that is, or BEHAVIOUR_NONE.
	uint16	uiBegan;	//The day.
	uint16	uiVisited;	//The day that they last were where whoever died rests.
	uint8	uiDepth;	//0 to 255.
	uint8	uiKind;		//ESorrow.
	uint8	uiFlags;	//SORROW_...
	uint8	uiHeld;		//The day after that they were last held on,
	uint8	uiFed;		//and that they were last brought a meal on.
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SSorrow, 16);


//Something that was somebody's who has died, and who has it from them.
struct SKeepsake
{
	uint32	uiItem;
	uint16	uiWho;
	uint16	uiThing;	//What it is, so that it isn't taken for whatever has its number later.
};

DATA_OF_FIXED_WIDTH(SKeepsake, 8);


class CPersonWorld;
class CFileReader;
class CFileWriter;
struct SCouple;
struct SDead;


//Those who are sad and for whom, what they do about it and what others do for them, and what they keep of somebody's who has died.
class CPersonGrief
{
protected:
	CPersonWorld*				mpcWorld;		//Who they are.  It has this.
	CArrayTemplate<SSorrow>		masSorrows;		//Everybody's who grieves.
	CArrayTemplate<SKeepsake>	masKeepsakes;
	CArrayTemplate<uint8>		mauiSadness;	//By person, the depth of the deepest of their sorrows.  Not saved.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	virtual bool	FindSpot(uint16 uiWho, const SDead* psDead, SPlace* psDest);
	virtual bool	FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest);
	size			Num(void) const;
	SSorrow*		Get(size uiSorrow);
	uint8			GetSadness(uint16 uiWho);
	bool			IsHeavy(uint16 uiWho);
	SSorrow*		Find(uint16 uiWho, uint16 uiTask);
	bool			StaysHome(uint16 uiWho);
	void			LeaveToGrieve(uint16 uiWho);
	bool			IsKeepsake(uint32 uiItem);
	bool			IsAngryAtIt(uint16 uiWho);
	void			Add(uint16 uiWho, uint16 uiFor, uint16 uiDead, uint8 uiKind);
	void			GrieveFor(uint16 uiDead);
	void			GrieveParting(SCouple* psCouple, uint16 uiGoes);
	void			Forget(uint16 uiWho, bool bNew);
	void			Ease(uint16 uiWho, uint8 uiBy);
	bool			DrinksItOff(uint16 uiWho);
	bool			SitsAndGrieves(uint16 uiWho);
	bool			IsSleepless(uint16 uiWho);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			Do(uint16 uiWho, const STaskStep* psStep);
	void			Pass(void);
	uint32			FindKeepsake(uint16 uiWho);
	void			Keep(uint32 uiItem, uint16 uiWho);

protected:
	virtual bool	MayComeTo(uint16 uiWho, uint16 uiThem);
	int32			GetToFarewell(const SSorrow* psSorrow);
	void			SetSadness(void);
	uint8			GetSorrowFor(uint16 uiWho, SCreatureTie* psTie);
	bool			IsTimeFor(SSorrow* psSorrow, uint16 uiTask);
	void			FindFarewell(uint16 uiWho, SWant* psWant);
	void			FindToFeed(uint16 uiWho, SWant* psWant);
	bool			IsFedToday(uint16 uiWho);
	bool			HoldThem(uint16 uiWho);
	bool			FetchMeal(uint16 uiWho);
	bool			GiveMeal(uint16 uiWho);
	uint16			FindHolder(uint16 uiWho, uint16 uiFor);
	void			PassHolding(void);
	void			StrainCouple(const SSorrow* psSorrow);
	bool			IsStillKept(const SKeepsake* psKeepsake);
};


#endif // __PERSON_GRIEF_H__


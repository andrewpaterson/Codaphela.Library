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
#ifndef __PERSON_COUPLES_H__
#define __PERSON_COUPLES_H__
#include "BaseLib/ArrayTemplate.h"


enum ECoupleState
{
	CU_GoingOut,	//And each lives where they did.
	CU_Together,
};


//Two whose ties to each other are CTI_Partner.
struct SCouple
{
	uint16	uiWho;
	uint16	uiOther;
	uint16	uiSince;	//The day.
	uint16	uiOwner;	//Whichever of them the other came to live with.  BEHAVIOUR_NONE if the home's no more one's than the other's.
	uint8	uiState;	//ECoupleState.
	uint8	uiLow;		//For how many days one of them has thought too little of the other.
};

DATA_OF_FIXED_WIDTH(SCouple, 10);


//Somebody who's to live somewhere else, and goes there when they've time.
struct SMove
{
	uint16	uiWho;
	uint16	uiWith;		//Whom they're to live with, or BEHAVIOUR_NONE.
	uint16	uiDwelling;	//BEHAVIOUR_NONE for wherever that one lives, or if there's nobody, for one who hasn't found anywhere yet.
	uint16	uiUntil;	//The last day that they have for it.
};

DATA_OF_FIXED_WIDTH(SMove, 8);


class CPersonWorld;
class CFileReader;
class CFileWriter;


//Who's with whom, from being asked out until they part, and who's moving where.
class CPersonCouples
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SCouple>	masCouples;
	CArrayTemplate<SMove>	masMoves;

public:
	void		Init(CPersonWorld* pcWorld);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	size		Num(void) const;
	SCouple*	Get(size uiCouple);
	SCouple*	Find(uint16 uiWho);
	void		Add(uint16 uiWho, uint16 uiOther, uint8 uiState);
	uint16		GetPartner(uint16 uiWho);
	size		NumMoves(void) const;
	SMove*		FindMove(uint16 uiWho);
	uint16		GetMoveTo(uint16 uiWho);
	bool		LivesWithEx(uint16 uiWho);
	bool		IsLookingForHome(SCouple* psCouple);
	void		ForgetMove(uint16 uiWho);
	bool		MayBe(uint16 uiWho, uint16 uiOther);
	void		ThinkOfAsking(uint16 uiWho, uint16 uiOther);
	void		PassCouple(uint16 uiWho);
	void		LiveTogether(SCouple* psCouple);
	void		Part(SCouple* psCouple);
	uint16		GetWhoGoes(SCouple* psCouple);
	void		MendParted(uint16 uiWho);
	uint8		CountMovers(uint16 uiWho);
	uint16		FindEmptyHome(uint8 uiRung, uint8 uiPeople, int32 iRentMost, uint16 uiWho, uint16 uiOther);
	uint16		FindHomeForOne(uint16 uiWho);
	bool		IsPromised(uint16 uiDwelling);
	void		LookForRoom(uint16 uiWho);
	void		LetBed(uint16 uiHousehold);
	void		AddMove(uint16 uiWho, uint16 uiWith, uint16 uiDwelling);
	void		FindMoving(uint16 uiWho, SWant* psWant);
	void		PassMove(uint16 uiWho);
	bool		Pack(uint16 uiWho);
	bool		MoveIn(uint16 uiWho);
	void		Forget(uint16 uiWho);

protected:
	void		AskOut(uint16 uiWho, uint16 uiOther);
	void		WearDown(SCouple* psCouple);
	uint16		GetWayFrom(uint16 uiDwelling, uint16 uiWho);
	uint16		FindHomeForTwo(SCouple* psCouple);
	bool		HasBedToLet(uint16 uiDwelling);
	bool		WouldShare(uint16 uiWho, uint16 uiDwelling);
	void		MeetFlatmates(uint16 uiWho);
};


#endif // __PERSON_COUPLES_H__


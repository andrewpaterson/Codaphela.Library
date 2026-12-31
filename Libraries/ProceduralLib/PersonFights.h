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
#ifndef __PERSON_FIGHTS_H__
#define __PERSON_FIGHTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


#define FIGHT_STRENGTH		220
#define FIGHT_RESENTED		-30
#define FIGHT_LEAST			8		//Minutes that a fight lasts, with the one that it begins in,
#define FIGHT_MOST			10		//at least and at most.


//Two who are at each other.
struct SFight
{
	uint16	uiWho;			//Began it.
	uint16	uiOther;
	uint16	uiParts;		//Whoever's come to pull them apart, or BEHAVIOUR_NONE.
	uint16	uiBegan;
	uint16	uiUntil;		//If nobody does.
	uint16	uiDrew;			//Whoever's shown a weapon, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SFight, 12);


//How it is with a fight, and what's come of one that's over.
enum EFightEnd
{
	FE_GoesOn,
	FE_Broken,		//Something else has one of them, and it's settled nothing.
	FE_Parted,
	FE_Spent,
	FE_BackedOff,	//One showed a weapon, and that was enough for the other.
	FE_Used,		//It wasn't.
};


class CPersonWorld;
class CFileReader;
class CFileWriter;


//Those who are at each other, and whoever pulls them apart.
class CPersonFights
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SFight>	masFights;

public:
	void	Init(CPersonWorld* pcWorld);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);

	bool	Start(uint16 uiWho, uint16 uiOther);
	size	Num(void) const;
	SFight*	Get(size uiFight);
	SFight*	FindOf(uint16 uiWho);
	bool	IsFighting(uint16 uiWho);
	void	FindWant(uint16 uiWho, SWant* psWant);
	void	GoFor(uint16 uiWho, uint16 uiThem);
	bool	Begin(uint16 uiWho, uint16 uiOther);
	void	Pass(void);
	bool	IsParted(SFight* psFight);

protected:
	bool	FightBack(uint16 uiWho, uint16 uiAgainst);
	uint8	PassFight(SFight* psFight);
	bool	DrawIn(SFight* psFight);
	uint16	GetOtherIn(SFight* psFight, uint16 uiWho);
	void	Settle(SFight* psFight, uint8 uiEnd);
	void	Win(uint16 uiWho, uint16 uiWorse);
	void	CallParter(SFight* psFight);
	uint16	FindParter(uint16 uiWho, uint16 uiOther);
	uint16	HurtOne(uint16 uiWho, uint16 uiOther);
};


#endif // __PERSON_FIGHTS_H__


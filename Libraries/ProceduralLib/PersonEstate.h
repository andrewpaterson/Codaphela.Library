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
#ifndef __PERSON_ESTATE_H__
#define __PERSON_ESTATE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"


//Somebody who died here.  Their number may be somebody else's by now.
struct SDead
{
	uint16	uiWho;
	uint16	uiDay;
	SPlace	sPlace;		//Where it was.
	uint32	uiGiven;	//What they were called, by the town's numbers.
	uint16	uiFamily;
	uint8	uiYears;
	uint8	uiAge;		//ECreatureAge.
	uint8	uiBy;		//EHurtBy.
	uint8	uiFlowers;	//How many days after it some were last laid there, or DEAD_NO_FLOWERS.
	uint8	auiPad[2];
};

DATA_OF_FIXED_WIDTH(SDead, 20);


#define DEAD_NO_FLOWERS		0xff


struct SHurt;
struct SCreatureTie;
class CPersonWorld;
class CFileReader;
class CFileWriter;


//Who's died and who has what was theirs, whom the children who are left go to, who goes away for good, and who comes in their place.
class CPersonEstate
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SDead>	masDead;	//Everybody who's died, the first first.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	virtual void	HasGone(uint16 uiWho);
	virtual bool	FindStation(uint16 uiWho, SPlace* psDest);
	virtual void	HouseholdEmptied(uint16 uiHousehold, uint16 uiInto);
	size			NumDead(void) const;
	SDead*			GetDead(size uiDead);
	SDead*			FindDead(uint16 uiWho);
	void			Die(SHurt* psHurt);
	void			GoForGood(uint16 uiWho);
	uint16			FindClosest(uint16 uiHousehold, uint16 uiDead);
	uint16			FindHeir(uint16 uiWho);
	void			HandOver(uint16 uiFrom, uint16 uiTo, int32 iSharers);
	void			Pass(void);

protected:
	virtual void	HasLeft(uint16 uiWho, uint16 uiHeir);
	virtual void	HasCome(uint16 uiWho, uint16 uiFirst);
	virtual void	NameDead(uint16 uiWho, SDead* psDead);
	virtual bool	FindOutside(uint16 uiDwelling, SPlace* psDest);
	void			LeaveAll(uint16 uiWho);
	void			ForgetTies(uint16 uiWho);
	void			SettleDebts(SCreatureTie* psTie, uint16 uiWho);
	void			LeaveBehind(uint16 uiWho);
	void			PutAwayCarried(uint16 uiWho);
	void			GiveTheirs(uint16 uiHousehold, uint16 uiWho, uint16 uiHeir);
	void			EndHousehold(uint16 uiHousehold, uint16 uiInto);
	int16			GetClosenessTo(uint16 uiHousehold, uint16 uiWho);
	void			FindGuardian(uint16 uiHousehold, uint16 uiDead);
	void			SendAway(uint16 uiHousehold);
	uint8			ChooseNewcomers(uint16* puiFreed, uint8 uiFreed, uint16* puiDest);
	void			ComeToLive(uint16* puiCome, uint8 uiCome, uint16 uiDwelling);
	void			BeSomebodyNew(uint16 uiWho, uint16 uiLike);
	void			Arrive(uint16 uiWho);
};


#endif // __PERSON_ESTATE_H__


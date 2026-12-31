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
#ifndef __PERSON_HURT_H__
#define __PERSON_HURT_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourTask.h"


//What somebody went down with, or died of.
enum EHurtBy
{
	HB_Illness,
	HB_Fall,
	HB_Machine,
	HB_Vehicle,
	HB_Age,
	HB_Leaves,		//They aren't hurt, and leave the city.
	HB_Beaten,
	HB_Stabbed,
	HB_Shot,

	HB_Num,
};


//How it is with somebody who isn't well enough to do anything, or isn't there any more.
enum EHurtState
{
	HS_Down,		//They'll die unless somebody helps them.
	HS_Kept,		//Somebody does, and they've time to be fetched.
	HS_Carried,		//On a stretcher.
	HS_Healing,		//In a tank.
	HS_Dead,		//And hasn't been fetched yet.
	HS_Leaving,
	HS_Gone,		//The number's for whoever comes next.
};


#define HURT_CALLED		0x01	//Whoever can help knows.
#define HURT_COVERED	0x02


struct SHurt
{
	uint16	uiWho;
	uint16	uiUntil;	//The minute that their state's over, or for HS_Gone the day that somebody else may have the number.
	uint16	uiHelper;	//A medic, or once they're dead an officer, or BEHAVIOUR_NONE.
	uint16	uiCaller;	//Who's on their way to a telephone, or BEHAVIOUR_NONE.
	uint8	uiState;	//EHurtState.
	uint8	uiBy;		//EHurtBy.
	uint8	uiFlags;	//HURT_...
	uint8	uiPad;
};

DATA_OF_FIXED_WIDTH(SHurt, 12);


class CPersonWorld;
class CFileReader;
class CFileWriter;


//Everybody who isn't well enough to do anything, or isn't there any more: who goes down and of what, who's sent to them, and how it ends.
//By itself nobody's ever badly hurt, and nobody's fetched.
class CPersonHurt
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SHurt>	masHurts;	//Everybody who isn't well enough to do anything, or isn't there any more.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	virtual bool	IsMedicsPost(uint16 uiPost);
	virtual void	CallHelp(uint16 uiWho);
	virtual bool	CanGoDown(uint16 uiWho);
	size			Num(void) const;
	SHurt*			Get(size uiHurt);
	SHurt*			Find(uint16 uiWho);
	bool			GoDown(uint16 uiWho, uint8 uiBy);
	bool			IsHelping(uint16 uiWho);
	void			PassDanger(uint16 uiWho);
	void			Add(uint16 uiWho, uint8 uiState, uint8 uiBy, uint16 uiMinutes);
	bool			FindAid(uint16 uiWho, SWant* psWant);
	bool			DoAid(uint16 uiWho, const STaskStep* psStep);
	bool			IsSeenTo(uint16 uiWho, uint16 uiTask);
	bool			IsSeenOff(uint16 uiWho);
	void			Heal(uint16 uiWho);
	void			PayCare(uint16 uiHousehold);
	void			Pass(void);
	void			TakeAway(uint16 uiWho);
	uint8			FindFreed(uint16* puiFreed, uint8 uiMost);
	void			Forget(uint16 uiWho);

protected:
	virtual uint32	GetOneIn(uint16 uiWho);
	virtual uint32	GetOldAgeOneIn(uint16 uiWho);
	virtual uint8	GetCause(uint16 uiWho);
	virtual bool	MayHelp(uint16 uiWho);
	virtual uint16	FindOneNear(uint16 uiWho);
	virtual void	Fetch(SHurt* psHurt);
	bool			SendTo(uint16 uiWho, SHurt* psHurt);
	void			CallFor(SHurt* psHurt);
	uint16			FindHelper(SHurt* psHurt, bool bMedic);
	void			KeepHelper(SHurt* psHurt);
	void			SendHelper(SHurt* psHurt, bool bMedic);
	void			GetUp(uint16 uiWho, uint8 uiUnwell);
	void			PassDown(SHurt* psHurt);
	void			PassBody(SHurt* psHurt);
	void			PassLeaving(SHurt* psHurt);
};


const char*	GetHurtBy(uint8 uiBy);


#endif // __PERSON_HURT_H__


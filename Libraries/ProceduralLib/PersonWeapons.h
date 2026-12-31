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
#ifndef __PERSON_WEAPONS_H__
#define __PERSON_WEAPONS_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


class CPersonWorld;


//What people have that can be used on somebody, what it does to them, and who runs from it.  The things are the item store's.
class CPersonWeapons
{
protected:
	CPersonWorld*	mpcWorld;	//Who they are.  It has this.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);

	uint8			GetKind(uint32 uiItem);
	uint32			Find(uint16 uiWho);
	uint8			Get(uint16 uiWho);
	bool			IsLeftAlone(uint16 uiWho);
	bool			MayBeAttacked(uint16 uiWho);
	bool			Shoot(uint16 uiWho, uint16 uiAt);
	uint8			GetCarried(uint16 uiWho);
	bool			IsOnDuty(uint16 uiWho);
	bool			Threaten(uint16 uiWho, uint16 uiOther);
	bool			Use(uint16 uiWho, uint16 uiOn);
	bool			Wound(uint16 uiWho, uint8 uiWeapon, uint16 uiBy, int32 iFar);
	void			TakeAim(uint16 uiWho, uint16 uiAt);
	void			TakeFright(uint16 uiWho, uint16 uiFrom, bool bNear);
	virtual uint8	GetBeatenOf(void);
	virtual int32	GetShotFar(uint16 uiWho, uint16 uiAt);
	virtual bool	IsShotClear(uint16 uiWho, uint16 uiAt);
	virtual bool	MayTakeFright(uint16 uiWho);
	virtual bool	IsWithChild(uint16 uiWho);
	virtual uint8	GetInHand(uint16 uiWho);
	virtual bool	IsRegistered(uint32 uiItem);

protected:
	void			HitOthers(uint16 uiWho, uint16 uiAt, uint8 uiWeapon, bool bHit);
	void			AddAttack(uint16 uiWho, uint16 uiOn, uint8 uiWeapon, bool bDefence);
	bool			IsDefending(uint16 uiWho, uint16 uiOn);
	void			HearShot(uint16 uiWho, uint16 uiAt);
	virtual void	LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots);
	virtual void	Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon);
	virtual int32	GetHeardFar(uint16 uiWho, uint16 uiOther);
};


#endif // __PERSON_WEAPONS_H__


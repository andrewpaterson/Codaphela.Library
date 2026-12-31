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
#ifndef __PERSON_STAND_OFFS_H__
#define __PERSON_STAND_OFFS_H__
#include "BaseLib/PrimitiveTypes.h"
#include "PersonCases.h"


class CPersonWorld;


//What comes of the police going for somebody who has a gun: who comes along all the same, who holds out, and who's sent for to end it.
//The cases are the police's (CPersonCases), and one says how far it has got.
class CPersonStandOffs
{
protected:
	CPersonWorld*	mpcWorld;	//Who they are.  It has this.

public:
	void	Init(CPersonWorld* pcWorld);
	void	Kill(void);

	bool	IsArmoured(uint16 uiWho, uint8 uiWeapon);
	void	TakeWeapons(uint16 uiWho, uint8 uiKind);
	bool	Resists(uint16 uiOfficer, uint16 uiWho);
	void	FireRubber(uint16 uiOfficer, uint16 uiWho);
	bool	IsViolent(SCase* psCase);
	bool	IsWaitedFor(SCase* psCase);
	bool	Find(SCase* psCase, uint16 uiWho, SWant* psWant);
	void	End(SCase* psCase);
	bool	IsLaidLow(SCase* psCase);
	void	DressForDuty(uint16 uiWho);
	bool	IsStanding(uint16 uiWho);
	void	Pass(void);

protected:
	SCase*	FindOf(uint16 uiWho);
	bool	MayStand(SCase* psCase);
	void	Begin(SCase* psCase);
	void	PassOne(SCase* psCase);
	void	GetAway(SCase* psCase);
	void	MeetEnforcer(SCase* psCase);
	void	KeepAway(uint16 uiFrom);
	uint16	FindEnforcer(SCase* psCase);
};


#endif // __PERSON_STAND_OFFS_H__


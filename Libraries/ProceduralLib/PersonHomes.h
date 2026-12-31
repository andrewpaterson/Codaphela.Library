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
#ifndef __PERSON_HOMES_H__
#define __PERSON_HOMES_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BehaviourOffers.h"


struct SDwelling;
class CPersonWorld;


//Where households live and what it costs them: each week's rent and debts, buying and selling, and moving to somewhere better, cheaper or nearer.
//The homes and the households themselves are CHouseholds'.
class CPersonHomes
{
protected:
	CPersonWorld*	mpcWorld;	//Who they are.  It has this.

public:
	void		Init(CPersonWorld* pcWorld);
	void		Kill(void);

	int32		GetPlenty(uint16 uiHousehold);
	void		LiveWell(uint16 uiHousehold);
	int32		GetFoodMoney(uint16 uiHousehold);
	bool		IsSavingFor(uint16 uiHousehold);
	bool		Buy(uint16 uiHousehold, uint16 uiDwelling);
	void		Sell(uint16 uiHousehold);
	void		Change(uint16 uiWho, uint16 uiHousehold);
	void		BringBabies(uint16 uiHousehold);
	void		AddFamily(uint16 uiWho);
	bool		MoveTo(uint16 uiHousehold, uint16 uiDwelling);
	bool		IsToLet(uint16 uiDwelling, uint8 uiPeople, int32 iRentMost);
	SDwelling*	GetDwellingOf(uint16 uiWho);
	int32		GetWeeksWages(uint16 uiWho);
	bool		IsHeadOf(uint16 uiWho);
	bool		IsChildOf(uint16 uiChild, uint16 uiWho);
	int32		GetShare(uint16 uiWho);
	void		ChangeHousehold(uint16 uiWho, uint16 uiDwelling, bool bChildren);
	void		PassWeek(uint16 uiHousehold);
	bool		Borrow(uint16 uiHousehold);
	void		Repay(uint16 uiHousehold);
	void		MoveOn(uint16 uiHousehold, bool bUp);
	bool		MoveNearer(uint16 uiHousehold);
	uint16		GetLongestWay(uint16 uiHousehold);
	void		PayDebt(uint16 uiHousehold);

protected:
	uint16		FindNearer(uint16 uiHousehold, int32 iRentMost, uint16 uiFarMost);
	bool		HasWayToPost(uint16 uiWho);
	int32		CountSharers(uint16 uiWho);
};


#endif // __PERSON_HOMES_H__


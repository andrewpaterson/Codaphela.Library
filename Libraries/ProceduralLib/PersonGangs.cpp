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
//////////////////////////////////////////////////////////////////////////
//
// Gangs: who's in them and who leads.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "PersonTasks.h"
#include "PersonWorld.h"


#define GANGS_MOST			32
#define GANG_WAGE			45			//A day, for each who's owned,
#define FAMILY_WAGE			150			//for each of those who run a family,
#define GANG_SHARE_DAYS		3			//and what a free one has goes to its people over that many days, up to the same.
#define GANGS_AT			(10 * 60)	//The minute of the day that the first of them looks round for somebody, and the next the one after.
#define STANDING_CHANCE		40			//What makes somebody be listened to: who they are,
#define STANDING_NERVE		40			//and these.
#define STANDING_DRIVEN		20
#define STANDING_CROOKED	20
#define RECRUIT_IDLE		80			//How much readier somebody is who has no work,
#define RECRUIT_NEEDS		40			//or whose household has less than
#define RECRUIT_POOR		60			//this.
#define RECRUIT_NEAR		200			//The same of whoever lives where the others are.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonWorld::NumGangs(void) const { return masGangs.NumElements(); }
SGang* CPersonWorld::GetGang(size uiGang) { return masGangs.Get(uiGang); }
uint8 CPersonWorld::GetGangOf(uint16 uiWho) { return *mauiGangs.Get(uiWho); }
uint8 CPersonWorld::GetStreetDress(uint16 uiWho) { return (uint8)(((GetGangOf(uiWho) != GANG_NONE) && (GetGang(GetGangOf(uiWho))->uiKind != GK_Family)) ? PDR_Gang : PDR_Street); }
int32 CPersonWorld::GetGangWage(uint8 uiGang) { return (GetGang(uiGang)->uiKind == GK_Family) ? FAMILY_WAGE : GANG_WAGE; }
bool CPersonWorld::IsGangLeader(uint16 uiWho) { return (GetGangOf(uiWho) != GANG_NONE) && (GetGang(GetGangOf(uiWho))->uiLeader == uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// One with nobody in it yet.  Which it is, or GANG_NONE if there can't be any more.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::AddGang(uint8 uiKind, uint8 uiColour, uint8 uiMost, uint16 uiFrom)
{
	SGang	sGang;

	if (NumGangs() >= GANGS_MOST)
	{
		return GANG_NONE;
	}
	sGang.iMoney = 0;
	sGang.uiLeader = BEHAVIOUR_NONE;
	sGang.uiFrom = uiFrom;
	sGang.uiKind = uiKind;
	sGang.uiColour = uiColour;
	sGang.uiMost = uiMost;
	sGang.uiPays = 0;
	masGangs.Add(&sGang);
	return (uint8)(NumGangs() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How many are in it who aren't in prison.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::CountGang(uint8 uiGang)
{
	uint16	uiWho;
	int32	iIn;

	iIn = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		iIn += ((GetGangOf(uiWho) == uiGang) && !GetPrison()->IsIn(uiWho)) ? 1 : 0;
	}
	return iIn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNeededWork(uint8 uiDress)
{
	return IsDressOfLaw(uiDress) || (uiDress == PDR_Warder) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic);
}


//////////////////////////////////////////////////////////////////////////
//
// Only somebody grown who isn't honest, and isn't of the police or a medic, ever is in one.  A town says who else can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayJoinGang(uint16 uiWho, uint8)
{
	SCreature*	psCreature;
	SPerson*	psPerson;

	psCreature = GetCreature(uiWho);
	psPerson = GetPerson(uiWho);
	return (psCreature->uiAge == CAG_Grown) && (psCreature->uiLife == CLF_Well) && (psPerson->uiHousehold != BEHAVIOUR_NONE) && (GetGangOf(uiWho) == GANG_NONE) && !GetPrison()->IsIn(uiWho) &&
		(GetScaleSide(psPerson->uiScales, PSC_Honest) != SS_First) && ((psPerson->uiPost == BEHAVIOUR_NONE) || !IsNeededWork(GetPost(psPerson->uiPost)->uiDress));
}


//////////////////////////////////////////////////////////////////////////
//
// How much the others would do what they say.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::GetGangStanding(uint16 uiWho)
{
	uint32	uiStanding;

	uiStanding = HashMix32(muiSeed * 31 + uiWho) % STANDING_CHANCE;
	uiStanding += HasNerve(uiWho) ? STANDING_NERVE : 0;
	uiStanding += (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Driven) == SS_First) ? STANDING_DRIVEN : 0;
	uiStanding += (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest) == SS_Second) ? STANDING_CROOKED : 0;
	return uiStanding;
}


//////////////////////////////////////////////////////////////////////////
//
// They give up whatever work they had, and don't look for any while they're in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::JoinGang(uint16 uiWho, uint8 uiGang)
{
	if (!MayJoinGang(uiWho, uiGang))
	{
		return false;
	}
	PutInGang(uiWho, uiGang);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PutInGang(uint16 uiWho, uint8 uiGang)
{
	LosePost(uiWho);
	*mauiGangs.Get(uiWho) = uiGang;
}


//////////////////////////////////////////////////////////////////////////
//
// For a town where somebody's behind them, before they have their day's money.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FundGang(uint8)
{
}


//////////////////////////////////////////////////////////////////////////
//
// How far from where a gang is they live, for a town that knows.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetFarFromGang(uint16, uint8)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// If they led it somebody else does from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LeaveGang(uint16 uiWho)
{
	uint8	uiGang;

	uiGang = GetGangOf(uiWho);
	if (uiGang == GANG_NONE)
	{
		return;
	}
	*mauiGangs.Get(uiWho) = GANG_NONE;
	if (GetGang(uiGang)->uiLeader == uiWho)
	{
		ChooseLeader(uiGang);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the most standing of those who aren't in prison.  Nobody, if they all are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ChooseLeader(uint8 uiGang)
{
	uint16	uiWho;
	uint32	uiStanding;
	uint32	uiBest;

	uiBest = 0;
	GetGang(uiGang)->uiLeader = BEHAVIOUR_NONE;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((GetGangOf(uiWho) != uiGang) || GetPrison()->IsIn(uiWho) || (GetCreature(uiWho)->uiLife == CLF_Dead))
		{
			continue;
		}
		uiStanding = GetGangStanding(uiWho) + 1;
		if (uiStanding > uiBest)
		{
			uiBest = uiStanding;
			GetGang(uiGang)->uiLeader = uiWho;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever would come to them now, those who live near and those with the least to lose first.  BEHAVIOUR_NONE if nobody would.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindRecruit(uint8 uiGang)
{
	uint16	uiWho;
	uint16	uiFound;
	uint32	uiScore;
	uint32	uiBest;
	int32	iFar;

	uiFound = BEHAVIOUR_NONE;
	uiBest = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!MayJoinGang(uiWho, uiGang))
		{
			continue;
		}
		iFar = GetFarFromGang(uiWho, uiGang);
		uiScore = 1 + ((iFar < RECRUIT_NEAR) ? RECRUIT_NEAR - iFar : 0) + GetGangStanding(uiWho) + (IsJob(uiWho) ? 0 : RECRUIT_IDLE) + ((GetHouseholdOf(uiWho)->iMoney < RECRUIT_POOR) ? RECRUIT_NEEDS : 0);
		if (uiScore > uiBest)
		{
			uiBest = uiScore;
			uiFound = uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Each has a day's wage from whoever they're owned by, or their share of what there is.  Nobody in prison has any.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PayGang(uint8 uiGang)
{
	SGang*	psGang;
	uint16	uiWho;
	int32	iEach;

	psGang = GetGang(uiGang);
	if (CountGang(uiGang) == 0)
	{
		return;
	}
	iEach = psGang->iMoney / (GANG_SHARE_DAYS * CountGang(uiGang));
	iEach = ((psGang->uiKind != GK_Free) || (iEach > GetGangWage(uiGang))) ? GetGangWage(uiGang) : iEach;
	for (uiWho = 0; (iEach > 0) && (uiWho < NumWhos()); uiWho++)
	{
		if ((GetGangOf(uiWho) == uiGang) && (psGang->iMoney >= iEach) && !GetPrison()->IsIn(uiWho))
		{
			psGang->iMoney -= iEach;
			EarnCash(uiWho, (uint16)iEach, MW_Person);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day each finds somebody for one who's dead, gone or locked away for days, and has somebody who leads it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassGangs(void)
{
	uint16	uiWho;
	uint8	uiGang;

	if ((muiMinute < GANGS_AT) || (muiMinute >= GANGS_AT + NumGangs()))
	{
		return;
	}
	uiGang = (uint8)(muiMinute - GANGS_AT);
	if (CountGang(uiGang) < GetGang(uiGang)->uiMost)
	{
		uiWho = FindRecruit(uiGang);
		if (uiWho != BEHAVIOUR_NONE)
		{
			JoinGang(uiWho, uiGang);
		}
	}
	if ((GetGang(uiGang)->uiLeader == BEHAVIOUR_NONE) || GetPrison()->IsIn(GetGang(uiGang)->uiLeader))
	{
		ChooseLeader(uiGang);
	}
	FundGang(uiGang);
	PayGang(uiGang);
}

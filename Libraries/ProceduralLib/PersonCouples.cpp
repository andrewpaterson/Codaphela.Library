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
#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "PersonWorld.h"


#define ASK_LIKED			30		//What each has to think of the other before one of them asks.
#define ASK_ONE_IN			4		//Of the times that they've just been together.
#define ASK_YEARS			10		//Between their ages, at most.
#define ASK_REFUSED			-10		//What a no costs.
#define ASK_NEAR			15		//Of 100, how much likelier it's a yes to somebody next door,
#define ASK_FARTHER			5		//and the minutes between their homes that take 1 from it,
#define ASK_FARTHEST		150		//up to so many.
#define ASK_AGREED			10
#define GO_OUT_DAYS			7		//At least, before they live together.
#define LOOKS_ON_DAY		3		//Of a couple's week, which isn't the city's.
#define LIVE_LIKED			42		//What each has to think of the other for that.
#define PART_BELOW			15		//One who thinks less of the other than this
#define PART_DAYS			7		//for so many days ends it.
#define PARTED_FEELING		-50
#define PARTED_MENDS		5		//A week.
#define WEAR_OF_100			8		//How much of a feeling a week wears away.
#define PATCH_IN_1000		16		//How often a week's a bad one,
#define PATCH_LEAST			45		//and what it costs them.
#define PATCH_MOST			85
#define PATCH_APART_DAYS	4		//Those who haven't met for as long as this have hardly seen each other.
#define MOVE_DAYS			2		//After which it's done, whether they've walked there or not.
#define MOVE_STRENGTH		120
#define MOVE_MEALS			6		//The most that somebody takes with them.
#define HALF_OF_DAYS		0x8000		//Of those that a day's number goes round in.
#define RENT_OF_WAGES		70		//Of 100 that they earn: the most that a home costs.
#define TRIES_TO_LET		8
#define LADDER_TOP			4
#define RUNG_FOR_ONE		2			//The highest that somebody who's parted looks at.
#define HOME_FAR			180			//Minutes that somebody would go to work from a home they move to.
#define SPARE_BED			60			//Minutes further that they'd go rather than have a bed too many.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonWorld::NumCouples(void) const { return masCouples.NumElements(); }
SCouple* CPersonWorld::GetCouple(size uiCouple) { return masCouples.Get(uiCouple); }
size CPersonWorld::NumMoves(void) const { return masMoves.NumElements(); }
bool CPersonWorld::IsLetByBed(uint16) { return false; }
bool CPersonWorld::MayPair(uint16, uint16) { return true; }
bool CPersonWorld::FindDwellingPlace(uint16, SPlace*) { return false; }
void CPersonWorld::LearnWays(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// The two that somebody's one of.  NULL if they're single.
//
//////////////////////////////////////////////////////////////////////////
SCouple* CPersonWorld::FindCouple(uint16 uiWho)
{
	SCouple*	psCouple;
	size		ui;

	if (GetPartner(uiWho) == BEHAVIOUR_NONE)
	{
		return NULL;
	}
	for (ui = 0; ui < masCouples.NumElements(); ui++)
	{
		psCouple = masCouples.Get(ui);
		if ((psCouple->uiWho == uiWho) || (psCouple->uiOther == uiWho))
		{
			return psCouple;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're with, whether or not they live together.  BEHAVIOUR_NONE for nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetPartner(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpTies->Get(uiWho, uiTie);
		if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->uiKind == CTI_Partner))
		{
			return psTie->uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they aren't to move.
//
//////////////////////////////////////////////////////////////////////////
SMove* CPersonWorld::FindMove(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masMoves.NumElements(); ui++)
	{
		if (masMoves.Get(ui)->uiWho == uiWho)
		{
			return masMoves.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Two whose ties say that they're partners already.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddCouple(uint16 uiWho, uint16 uiOther, uint8 uiState)
{
	SCouple	sCouple;

	sCouple.uiWho = uiWho;
	sCouple.uiOther = uiOther;
	sCouple.uiSince = muiDay;
	sCouple.uiOwner = BEHAVIOUR_NONE;
	sCouple.uiState = uiState;
	sCouple.uiLow = 0;
	masCouples.Add(&sCouple);
}


//////////////////////////////////////////////////////////////////////////
//
// Two who've just been together and like each other well enough may be a couple from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SpendTime(uint16 uiWho, uint16 uiOther)
{
	CCreatureWorld::SpendTime(uiWho, uiOther);
	if ((mpTies->GetFeeling(uiWho, uiOther) >= ASK_LIKED) && (mpTies->GetFeeling(uiOther, uiWho) >= ASK_LIKED) && MayBeCouple(uiWho, uiOther) && (Random(1, ASK_ONE_IN) == 1))
	{
		AskOut(uiWho, uiOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOfMoney(const SCreatureTie* psTie) { return (psTie->uiKind == PTI_Owes) || (psTie->uiKind == PTI_IsOwed); }


//////////////////////////////////////////////////////////////////////////
//
// Two who are grown and single, of about an age and not family.  Not when one owes the other money: that's what they are to each
// other until it's paid.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayBeCouple(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;
	SCreatureTie*	psTheirs;
	int32			iYears;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetCreature(uiOther)->uiAge < CAG_Grown) || (GetPartner(uiWho) != BEHAVIOUR_NONE) || (GetPartner(uiOther) != BEHAVIOUR_NONE) || (FindMove(uiWho) != NULL) || (FindMove(uiOther) != NULL))
	{
		return false;
	}
	psTie = mpTies->Find(uiWho, uiOther);
	psTheirs = mpTies->Find(uiOther, uiWho);
	if ((psTie == NULL) || (psTheirs == NULL) || (psTie->uiKind == CTI_Family) || (psTheirs->uiKind == CTI_Family) || IsOfMoney(psTie) || IsOfMoney(psTheirs))
	{
		return false;
	}
	iYears = ((int32)GetCreature(uiWho)->uiBorn - (int32)GetCreature(uiOther)->uiBorn) / 365;
	return (iYears <= ASK_YEARS) && (iYears >= -ASK_YEARS) && MayPair(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The bolder one asks.  The more they're liked and the nearer they live, the likelier it's a yes.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AskOut(uint16 uiWho, uint16 uiOther)
{
	uint16	uiAsks;
	uint16	uiAsked;
	int32	iApart;

	iApart = GetDistance(uiWho, GetCreature(uiWho)->sHome, GetCreature(uiOther)->sHome);
	iApart = (iApart > ASK_FARTHEST) ? ASK_FARTHEST : iApart;
	uiAsks = (GetScaleSide(GetCreature(uiOther)->uiScales, CSC_Bold) == SS_First) ? uiOther : uiWho;
	uiAsked = (uiAsks == uiWho) ? uiOther : uiWho;
	if (Random(0, 99) >= mpTies->GetFeeling(uiAsked, uiAsks) + ASK_NEAR - iApart / ASK_FARTHER)
	{
		mpTies->Change(uiAsks, uiAsked, ASK_REFUSED, CTR_Parting, muiDay);
		return;
	}
	mpTies->Find(uiWho, uiOther)->uiKind = CTI_Partner;
	mpTies->Find(uiOther, uiWho)->uiKind = CTI_Partner;
	mpTies->Change(uiWho, uiOther, ASK_AGREED, CTR_TimeTogether, muiDay);
	mpTies->Change(uiOther, uiWho, ASK_AGREED, CTR_TimeTogether, muiDay);
	AddCouple(uiWho, uiOther, CU_GoingOut);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day for each couple, in the minute of the first of the two.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassCouple(uint16 uiWho)
{
	SCouple*	psCouple;
	int8		iLess;

	psCouple = FindCouple(uiWho);
	if ((psCouple == NULL) || (psCouple->uiWho != uiWho))
	{
		return;
	}
	if ((muiDay + uiWho) % DAYS_IN_WEEK == 0)
	{
		WearDown(psCouple);
	}
	iLess = mpTies->GetFeeling(uiWho, psCouple->uiOther);
	iLess = (mpTies->GetFeeling(psCouple->uiOther, uiWho) < iLess) ? mpTies->GetFeeling(psCouple->uiOther, uiWho) : iLess;
	psCouple->uiLow = (iLess < PART_BELOW) ? (uint8)(psCouple->uiLow + 1) : (uint8)0;
	if (psCouple->uiLow > PART_DAYS)
	{
		Part(psCouple);
		return;
	}
	if (((muiDay + uiWho) % DAYS_IN_WEEK == LOOKS_ON_DAY) && IsLookingForHome(psCouple))
	{
		LiveTogether(psCouple);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who've gone out for long enough, and like each other well enough, to live together.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLookingForHome(SCouple* psCouple)
{
	return (psCouple->uiState == CU_GoingOut) && ((uint16)(muiDay - psCouple->uiSince) >= GO_OUT_DAYS) && (mpTies->GetFeeling(psCouple->uiWho, psCouple->uiOther) >= LIVE_LIKED) && (mpTies->GetFeeling(psCouple->uiOther, psCouple->uiWho) >= LIVE_LIKED);
}


//////////////////////////////////////////////////////////////////////////
//
// A week wears a little off what each thinks of the other, which being together makes up for.  Now and then it's a bad one: oftener
// for the hot-tempered, those who owe rent, and those who've hardly seen each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WearDown(SCouple* psCouple)
{
	SCreatureTie*	psTie;
	uint16			auiBoth[2];
	int8			iCosts;
	int16			iChance;
	uint8			ui;

	auiBoth[0] = psCouple->uiWho;
	auiBoth[1] = psCouple->uiOther;
	iChance = PATCH_IN_1000;
	psTie = NULL;
	for (ui = 0; ui < 2; ui++)
	{
		psTie = mpTies->Find(auiBoth[ui], auiBoth[1 - ui]);
		psTie->iFeeling = (int8)(psTie->iFeeling - ((psTie->iFeeling > 0) ? psTie->iFeeling * WEAR_OF_100 / 100 : 0));
		iChance = (int16)(iChance + ((GetScaleSide(GetCreature(auiBoth[ui])->uiScales, CSC_Calm) == SS_Second) ? PATCH_IN_1000 : 0));
	}
	iChance = (int16)(iChance + ((GetHouseholdOf(psCouple->uiWho)->uiWeeksOwed != 0) ? PATCH_IN_1000 : 0));
	iChance = (int16)(iChance + (((uint8)((uint8)muiDay - psTie->uiMet) >= PATCH_APART_DAYS) ? PATCH_IN_1000 * 2 : 0));
	if (Random(0, 999) >= iChance)
	{
		return;
	}
	for (ui = 0; ui < 2; ui++)
	{
		psTie = mpTies->Find(auiBoth[ui], auiBoth[1 - ui]);
		iCosts = (int8)Random(PATCH_LEAST, PATCH_MOST);
		mpTies->Change(auiBoth[ui], auiBoth[1 - ui], (int8)-iCosts, CTR_Quarrel, psTie->uiMet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With whoever has room for the other, or in an empty home that they can pay for between them.  Failing both they look again in a
// week.  Nobody moves out owing rent.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LiveTogether(SCouple* psCouple)
{
	uint16	uiHost;
	uint16	uiGuest;
	uint16	uiDwelling;
	uint8	uiPass;

	if ((FindMove(psCouple->uiWho) != NULL) || (FindMove(psCouple->uiOther) != NULL) || (GetHouseholdOf(psCouple->uiWho)->uiWeeksOwed != 0) || (GetHouseholdOf(psCouple->uiOther)->uiWeeksOwed != 0))
	{
		return;
	}
	psCouple->uiOwner = BEHAVIOUR_NONE;
	if ((GetPerson(psCouple->uiWho)->uiHousehold == GetPerson(psCouple->uiOther)->uiHousehold) && !IsLetByBed(GetHouseholdOf(psCouple->uiWho)->uiDwelling))
	{
		psCouple->uiState = CU_Together;
		AddFamily(psCouple->uiWho);
		return;
	}
	uiHost = (GetDwellingOf(psCouple->uiWho)->uiRung >= GetDwellingOf(psCouple->uiOther)->uiRung) ? psCouple->uiWho : psCouple->uiOther;
	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		uiGuest = (uiHost == psCouple->uiWho) ? psCouple->uiOther : psCouple->uiWho;
		if (IsHeadOfHome(uiHost) && (GetWayFrom(GetHouseholdOf(uiHost)->uiDwelling, uiGuest) <= HOME_FAR) && (GetHouseholdOf(uiHost)->uiPeople + CountMovers(uiGuest) <= GetDwellingOf(uiHost)->uiBeds))
		{
			psCouple->uiOwner = uiHost;
			AddMove(uiGuest, uiHost, BEHAVIOUR_NONE);
			return;
		}
		uiHost = uiGuest;
	}
	uiDwelling = FindHomeForTwo(psCouple);
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		AddMove(psCouple->uiWho, psCouple->uiOther, uiDwelling);
		AddMove(psCouple->uiOther, psCouple->uiWho, uiDwelling);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDwelling* CPersonWorld::GetDwellingOf(uint16 uiWho) { return mpHouseholds->GetDwelling(GetHouseholdOf(uiWho)->uiDwelling); }
int32 CPersonWorld::GetWeeksWages(uint16 uiWho) { return (IsJob(uiWho) ? (int32)GetPost(GetPerson(uiWho)->uiPost)->uiWage * WORK_DAYS : (int32)0) + ((GetCreature(uiWho)->uiAge == CAG_Old) ? PENSION : 0); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's theirs to have somebody else live in: whoever's there beside them is a child of theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsHeadOfHome(uint16 uiWho)
{
	return !IsLetByBed(GetHouseholdOf(uiWho)->uiDwelling) && (GetHouseholdOf(uiWho)->uiPeople == CountMovers(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child goes where a parent does: they're family, and nobody else who's grown there is.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsChildOf(uint16 uiChild, uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiOther;

	psTie = mpTies->Find(uiWho, uiChild);
	if ((GetCreature(uiChild)->uiAge >= CAG_Grown) || (psTie == NULL) || (psTie->uiKind != CTI_Family) || (GetPerson(uiChild)->uiHousehold != GetPerson(uiWho)->uiHousehold))
	{
		return false;
	}
	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		psTie = mpTies->Find(uiOther, uiChild);
		if ((uiOther != uiWho) && (GetCreature(uiOther)->uiAge >= CAG_Grown) && (psTie != NULL) && (psTie->uiKind == CTI_Family))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Themselves and the children they'd take with them.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::CountMovers(uint16 uiWho)
{
	uint16	uiOther;
	uint8	uiMovers;

	uiMovers = 1;
	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		uiMovers = (uint8)(uiMovers + (((uiOther != uiWho) && IsChildOf(uiOther, uiWho)) ? 1 : 0));
	}
	return uiMovers;
}


//////////////////////////////////////////////////////////////////////////
//
// How long they'd be on their way to work from there, or without any, from where they live now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetWayFrom(uint16 uiDwelling, uint16 uiWho)
{
	SPlace	sPlace;

	if (!FindDwellingPlace(uiDwelling, &sPlace))
	{
		return 0;
	}
	return GetDistance(uiWho, sPlace, IsJob(uiWho) ? GetPost(GetPerson(uiWho)->uiPost)->sPlace : GetCreature(uiWho)->sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where the two of them work, with as few beds too many as there can be.  Both are the same one if somebody's alone.
// It's one that's let: they save together before they buy.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindEmptyHome(uint8 uiRung, uint8 uiPeople, int32 iRentMost, uint16 uiWho, uint16 uiOther)
{
	SDwelling*	psDwelling;
	uint16		uiBest;
	uint16		ui;
	uint32		uiLeast;
	uint32		uiScore;

	uiBest = BEHAVIOUR_NONE;
	uiLeast = 0xffffffff;
	for (ui = 0; ui < mpHouseholds->NumDwellings(); ui++)
	{
		psDwelling = mpHouseholds->GetDwelling(ui);
		if ((psDwelling->uiHousehold != BEHAVIOUR_NONE) || (psDwelling->uiRung != uiRung) || (psDwelling->uiBeds < uiPeople) || (psDwelling->iPrice != 0) || ((int32)psDwelling->uiRent > iRentMost) || IsPromised(ui))
		{
			continue;
		}
		uiScore = (uint32)GetWayFrom(ui, uiWho) + GetWayFrom(ui, uiOther) + (uint32)(psDwelling->uiBeds - uiPeople) * SPARE_BED;
		if (uiScore < uiLeast)
		{
			uiLeast = uiScore;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The best that they can pay for, no more than a rung over the better of what they have.  The free ones are the last that they'd take.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindHomeForTwo(SCouple* psCouple)
{
	uint16	uiDwelling;
	uint8	uiPeople;
	int32	iRung;
	int32	iMoney;
	int32	iRentMost;

	uiPeople = (uint8)(CountMovers(psCouple->uiWho) + CountMovers(psCouple->uiOther));
	iRentMost = (GetWeeksWages(psCouple->uiWho) + GetWeeksWages(psCouple->uiOther)) * RENT_OF_WAGES / 100;
	iMoney = GetShare(psCouple->uiWho) + GetShare(psCouple->uiOther);
	iRentMost = (iMoney < iRentMost) ? iMoney : iRentMost;
	iRung = GetDwellingOf(psCouple->uiWho)->uiRung;
	iRung = (GetDwellingOf(psCouple->uiOther)->uiRung > iRung) ? GetDwellingOf(psCouple->uiOther)->uiRung : iRung;
	for (iRung = (iRung < LADDER_TOP) ? iRung + 1 : LADDER_TOP; iRung >= 0; iRung--)
	{
		uiDwelling = FindEmptyHome((uint8)iRung, uiPeople, iRentMost, psCouple->uiWho, psCouple->uiOther);
		if (uiDwelling != BEHAVIOUR_NONE)
		{
			return uiDwelling;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A bed in a shared flat, else a home for one that they can pay for, else whatever there is that costs the least.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindHomeForOne(uint16 uiWho)
{
	uint16	uiDwelling;
	uint16	uiBest;
	uint16	uiWay;
	uint16	uiShortest;
	int32	iRung;
	int32	iWages;

	iWages = GetWeeksWages(uiWho);
	uiBest = BEHAVIOUR_NONE;
	uiShortest = HOME_FAR + 1;
	for (uiDwelling = 0; uiDwelling < mpHouseholds->NumDwellings(); uiDwelling++)
	{
		if ((uiDwelling != GetHouseholdOf(uiWho)->uiDwelling) && HasBedToLet(uiDwelling) && !IsPromised(uiDwelling) && ((int32)mpHouseholds->GetDwelling(uiDwelling)->uiRent / mpHouseholds->GetDwelling(uiDwelling)->uiBeds * 100 <= iWages * RENT_OF_WAGES))
		{
			uiWay = GetWayFrom(uiDwelling, uiWho);
			if (uiWay < uiShortest)
			{
				uiBest = uiDwelling;
				uiShortest = uiWay;
			}
		}
	}
	if (uiBest != BEHAVIOUR_NONE)
	{
		return uiBest;
	}
	for (iRung = RUNG_FOR_ONE; iRung >= 0; iRung--)
	{
		uiDwelling = FindEmptyHome((uint8)iRung, 1, (iRung < RUNG_FOR_ONE) ? INT32_MAX : iWages * RENT_OF_WAGES / 100, uiWho, uiWho);
		if (uiDwelling != BEHAVIOUR_NONE)
		{
			return uiDwelling;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether others who live there have a bed that's nobody's, and don't owe for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasBedToLet(uint16 uiDwelling)
{
	SDwelling*	psDwelling;

	psDwelling = mpHouseholds->GetDwelling(uiDwelling);
	return (psDwelling->uiHousehold != BEHAVIOUR_NONE) && IsLetByBed(uiDwelling) && (mpHouseholds->Get(psDwelling->uiHousehold)->uiPeople < psDwelling->uiBeds) && (mpHouseholds->Get(psDwelling->uiHousehold)->uiWeeksOwed == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's on their way to live there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsPromised(uint16 uiDwelling)
{
	size	ui;

	for (ui = 0; ui < masMoves.NumElements(); ui++)
	{
		if (masMoves.Get(ui)->uiDwelling == uiDwelling)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// uiWith is whoever they're to live with, or BEHAVIOUR_NONE.  uiDwelling is BEHAVIOUR_NONE for wherever that one lives.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddMove(uint16 uiWho, uint16 uiWith, uint16 uiDwelling)
{
	SMove	sMove;

	sMove.uiWho = uiWho;
	sMove.uiWith = uiWith;
	sMove.uiDwelling = uiDwelling;
	sMove.uiUntil = (uint16)(muiDay + MOVE_DAYS);
	masMoves.Add(&sMove);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ForgetMove(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masMoves.NumElements(); ui++)
	{
		if (masMoves.Get(ui)->uiWho == uiWho)
		{
			masMoves.RemoveAt(ui);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE if they aren't to move.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetMoveTo(uint16 uiWho)
{
	SMove*	psMove;

	psMove = FindMove(uiWho);
	if (psMove == NULL)
	{
		return BEHAVIOUR_NONE;
	}
	return ((psMove->uiDwelling == BEHAVIOUR_NONE) && (psMove->uiWith != BEHAVIOUR_NONE)) ? GetHouseholdOf(psMove->uiWith)->uiDwelling : psMove->uiDwelling;
}


//////////////////////////////////////////////////////////////////////////
//
// In their own time, by day.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindMoving(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	SMove*	psMove;

	psMove = masMoves.IsEmpty() ? NULL : FindMove(uiWho);
	if ((psMove == NULL) || (GetMoveTo(uiWho) == BEHAVIOUR_NONE) || !IsFreeToGo(uiWho))
	{
		return;
	}
	sWant.Init(PTA_MoveHome, MOVE_STRENGTH, ITEM_NONE, BL_Duty, PDU_Move, psMove->uiWith);
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Once an hour.  Whoever hasn't found the time to walk there in as long as they had is there all the same, if they're awake and
// aren't on their way.  One
// who's parted and has nowhere yet looks again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassMove(uint16 uiWho)
{
	SMove*	psMove;

	psMove = masMoves.IsEmpty() ? NULL : FindMove(uiWho);
	if ((psMove == NULL) || (muiDay == psMove->uiUntil) || ((uint16)(muiDay - psMove->uiUntil) >= HALF_OF_DAYS) || IsAsleep(uiWho) || (mpSteps->Get(uiWho)->sWant.uiTask == PTA_MoveHome))
	{
		return;
	}
	if (GetMoveTo(uiWho) != BEHAVIOUR_NONE)
	{
		MoveIn(uiWho);
		return;
	}
	ForgetMove(uiWho);
	LookForRoom(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// A bag, with their part of what there is to eat.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Pack(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint8		uiMeals;
	uint8		ui;

	if (FindMove(uiWho) == NULL)
	{
		return false;
	}
	psHousehold = GetHouseholdOf(uiWho);
	uiMeals = (psHousehold->uiLarder != ITEM_NONE) ? (uint8)(CountHeld(psHousehold->uiLarder, PIT_Food) / psHousehold->uiPeople) : (uint8)0;
	uiMeals = (uiMeals > MOVE_MEALS) ? (uint8)MOVE_MEALS : uiMeals;
	for (ui = 0; ui < uiMeals; ui++)
	{
		uiItem = mpItems->FindHeld(psHousehold->uiLarder, PIT_Food);
		mpItems->Remove(uiItem);
	}
	return mpItems->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They live there from now on, with the children they bring if it's with a partner.  False if it's been let to others, there isn't
// room any more or they owe rent: a couple looks again in a week, and one who's parted in a day or two.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MoveIn(uint16 uiWho)
{
	SCouple*	psCouple;
	uint16		uiDwelling;
	uint16		uiHousehold;
	uint16		uiWith;
	uint8		uiMovers;

	uiDwelling = GetMoveTo(uiWho);
	if (uiDwelling == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiWith = FindMove(uiWho)->uiWith;
	ForgetMove(uiWho);
	uiHousehold = mpHouseholds->GetDwelling(uiDwelling)->uiHousehold;
	uiMovers = (uiWith != BEHAVIOUR_NONE) ? CountMovers(uiWho) : (uint8)1;
	if ((uiHousehold == GetPerson(uiWho)->uiHousehold) || (GetHouseholdOf(uiWho)->uiWeeksOwed != 0) || ((uiHousehold != BEHAVIOUR_NONE) && ((uiWith != BEHAVIOUR_NONE) ? (GetPerson(uiWith)->uiHousehold != uiHousehold) : !HasBedToLet(uiDwelling))) ||
		(((uiHousehold != BEHAVIOUR_NONE) ? mpHouseholds->Get(uiHousehold)->uiPeople : 0) + uiMovers > mpHouseholds->GetDwelling(uiDwelling)->uiBeds))
	{
		if (LivesWithEx(uiWho) && (uiWith == BEHAVIOUR_NONE))
		{
			AddMove(uiWho, BEHAVIOUR_NONE, BEHAVIOUR_NONE);
		}
		return false;
	}
	ChangeHousehold(uiWho, uiDwelling, uiWith != BEHAVIOUR_NONE);
	psCouple = FindCouple(uiWho);
	if ((psCouple != NULL) && (uiWith != BEHAVIOUR_NONE) && (GetPerson(uiWho)->uiHousehold == GetPerson(uiWith)->uiHousehold))
	{
		psCouple->uiState = CU_Together;
		AddFamily(uiWho);
	}
	if ((uiWith == BEHAVIOUR_NONE) && IsLetByBed(uiDwelling))
	{
		MeetFlatmates(uiWho);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd take if they went: all of it if nobody's left who's grown, half of what they have with a partner, and an even part of
// what flatmates have between them.  What's owed goes the same way.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetShare(uint16 uiWho) { return GetHouseholdOf(uiWho)->iMoney / CountSharers(uiWho); }


int32 CPersonWorld::CountSharers(uint16 uiWho)
{
	uint16	uiOther;
	int32	iGrown;

	iGrown = 0;
	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		iGrown += (GetCreature(uiOther)->uiAge >= CAG_Grown) ? 1 : 0;
	}
	return LivesWithEx(uiWho) ? 2 : ((iGrown > 0) ? iGrown : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've parted from somebody and neither has gone yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::LivesWithEx(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpTies->Get(uiWho, uiTie);
		if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->uiKind == PTI_Parted) && (GetPerson(psTie->uiWho)->uiHousehold == GetPerson(uiWho)->uiHousehold))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Out of one and into another, or into one of their own if nobody lives there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ChangeHousehold(uint16 uiWho, uint16 uiDwelling, bool bChildren)
{
	SHousehold*	psFrom;
	SHousehold*	psTo;
	uint16		uiFrom;
	uint16		uiTo;
	uint16		uiOther;
	uint16		uiNext;
	uint16		uiDebt;
	int32		iMoney;
	uint16		uiAtHome;
	int32		iSharers;

	uiFrom = GetPerson(uiWho)->uiHousehold;
	uiTo = mpHouseholds->GetDwelling(uiDwelling)->uiHousehold;
	uiTo = (uiTo == BEHAVIOUR_NONE) ? mpHouseholds->Open(uiDwelling, muiNow) : uiTo;
	AddThingHolders(uiTo);
	psFrom = mpHouseholds->Get(uiFrom);
	psTo = mpHouseholds->Get(uiTo);
	iSharers = CountSharers(uiWho);
	for (uiOther = psFrom->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = uiNext)
	{
		uiNext = mpHouseholds->GetNext(uiOther);
		if ((uiOther != uiWho) && bChildren && IsChildOf(uiOther, uiWho))
		{
			ChangeHome(uiOther, uiTo);
		}
	}
	ChangeHome(uiWho, uiTo);

	if (psFrom->uiPeople == 0)
	{
		iSharers = 1;
		SellHome(uiFrom);
	}
	iMoney = psFrom->iMoney / iSharers;
	uiDebt = (uint16)(psFrom->uiDebt / iSharers);
	uiAtHome = (uint16)(psFrom->uiAtHome / iSharers);
	psFrom->iMoney -= iMoney;
	psTo->iMoney += iMoney;
	psFrom->uiAtHome = (uint16)(psFrom->uiAtHome - uiAtHome);
	psTo->uiAtHome = (uint16)(psTo->uiAtHome + uiAtHome);
	mpHouseholds->FitCash(uiFrom);
	mpHouseholds->FitCash(uiTo);
	psFrom->uiDebt = (uint16)(psFrom->uiDebt - uiDebt);
	psTo->uiDebt = (uint16)(psTo->uiDebt + uiDebt);
	ShareThings(uiFrom, uiTo, iSharers);
	if (psFrom->uiPeople == 0)
	{
		mpHouseholds->Close(uiFrom);
	}
	else
	{
		Settle(uiFrom);
		ShutOut(uiWho, uiFrom);
	}
	Settle(uiTo);
	BringBabies(uiTo);
	LearnWays(uiTo);
	if (psFrom->uiPeople != 0)
	{
		LearnWays(uiFrom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever moves has them along.  One that's at a nursery is fetched from there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::BringBabies(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if ((GetCreature(uiWho)->uiAge == CAG_Baby) && !IsAtPost(uiWho))
		{
			SetPlace(uiWho, GetCreature(uiWho)->sHome);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ChangeHome(uint16 uiWho, uint16 uiHousehold)
{
	mpHouseholds->Leave(GetPerson(uiWho)->uiHousehold, uiWho, muiNow);
	mpHouseholds->Join(uiHousehold, uiWho);
	GetPerson(uiWho)->uiHousehold = uiHousehold;
	GetCreature(uiWho)->uiHome = mpHouseholds->Get(uiHousehold)->uiDwelling;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who share with somebody new know them from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MeetFlatmates(uint16 uiWho)
{
	uint16	uiOther;

	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && (mpTies->Find(uiWho, uiOther) == NULL) && (mpTies->Find(uiOther, uiWho) == NULL))
		{
			mpTies->Add(uiWho, uiOther, PTI_Flatmate, (int8)Random(5, 25), CTR_TimeTogether, muiDay);
			mpTies->Add(uiOther, uiWho, PTI_Flatmate, (int8)Random(5, 25), CTR_TimeTogether, muiDay);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who live together are family to each other's children, and those to each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddFamily(uint16 uiWho)
{
	uint16	uiOne;
	uint16	uiOther;

	for (uiOne = GetHouseholdOf(uiWho)->uiFirst; uiOne != BEHAVIOUR_NONE; uiOne = mpHouseholds->GetNext(uiOne))
	{
		for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
		{
			if ((uiOne != uiOther) && (mpTies->Find(uiOne, uiOther) == NULL) && ((GetCreature(uiOne)->uiAge < CAG_Grown) || (GetCreature(uiOther)->uiAge < CAG_Grown)))
			{
				mpTies->Add(uiOne, uiOther, CTI_Family, (int8)Random(5, 25), CTR_TimeTogether, muiDay);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They keep away from each other for some weeks.  If they lived together one of them looks for somewhere else.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Part(SCouple* psCouple)
{
	uint16	uiWho;
	uint16	uiOther;
	uint16	uiGoes;
	uint8	uiNeed;

	uiWho = psCouple->uiWho;
	uiOther = psCouple->uiOther;
	uiGoes = (psCouple->uiState == CU_Together) ? GetWhoGoes(psCouple) : (uint16)BEHAVIOUR_NONE;
	masCouples.RemoveAt((size)(psCouple - masCouples.GetData()));
	ForgetMove(uiWho);
	ForgetMove(uiOther);
	mpTies->Add(uiWho, uiOther, PTI_Parted, PARTED_FEELING, CTR_Parting, muiDay);
	mpTies->Add(uiOther, uiWho, PTI_Parted, PARTED_FEELING, CTR_Parting, muiDay);
	for (uiNeed = CN_Company; uiNeed <= CN_Fun; uiNeed++)
	{
		GetCreature(uiWho)->auiLevels[uiNeed] = (uint8)(GetCreature(uiWho)->auiLevels[uiNeed] / 2);
		GetCreature(uiOther)->auiLevels[uiNeed] = (uint8)(GetCreature(uiOther)->auiLevels[uiNeed] / 2);
	}
	if (uiGoes != BEHAVIOUR_NONE)
	{
		LookForRoom(uiGoes);		//They live there until they've found some.
	}
	else
	{
		ShutOut(uiWho, GetPerson(uiOther)->uiHousehold);
		ShutOut(uiOther, GetPerson(uiWho)->uiHousehold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not whom the children are closest to, whose home it was, or who earns the more: the first of those that there is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetWhoGoes(SCouple* psCouple)
{
	uint16	uiChild;
	int32	iCloser;
	int32	iChildren;

	iCloser = 0;
	iChildren = 0;
	for (uiChild = GetHouseholdOf(psCouple->uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		if (GetCreature(uiChild)->uiAge < CAG_Grown)
		{
			iChildren++;
			iCloser += mpTies->GetFeeling(uiChild, psCouple->uiWho) + mpTies->GetFeeling(psCouple->uiWho, uiChild) - mpTies->GetFeeling(uiChild, psCouple->uiOther) - mpTies->GetFeeling(psCouple->uiOther, uiChild);
		}
	}
	if (iChildren == 0)
	{
		if (psCouple->uiOwner != BEHAVIOUR_NONE)
		{
			return (psCouple->uiOwner == psCouple->uiWho) ? psCouple->uiOther : psCouple->uiWho;
		}
		iCloser = GetWeeksWages(psCouple->uiWho) - GetWeeksWages(psCouple->uiOther);
	}
	return (iCloser >= 0) ? psCouple->uiOther : psCouple->uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// If there's nowhere they look again in a day or two.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LookForRoom(uint16 uiWho)
{
	AddMove(uiWho, BEHAVIOUR_NONE, FindHomeForOne(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a week.  What those who've parted hold against each other wears off.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MendParted(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpTies->Get(uiWho, uiTie);
		if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->uiKind == PTI_Parted) && (psTie->iFeeling < 0))
		{
			psTie->iFeeling = (int8)((psTie->iFeeling > -PARTED_MENDS) ? 0 : psTie->iFeeling + PARTED_MENDS);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bed that somebody left is let again: to a friend of one of them who lives alone and for less, or else to anybody like that.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LetBed(uint16 uiHousehold)
{
	uint16	uiDwelling;
	uint16	uiWho;
	uint8	uiTie;
	uint8	ui;

	uiDwelling = mpHouseholds->Get(uiHousehold)->uiDwelling;
	if (!HasBedToLet(uiDwelling) || IsPromised(uiDwelling))
	{
		return;
	}
	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			if ((mpTies->Get(uiWho, uiTie)->uiWho != BEHAVIOUR_NONE) && (mpTies->Get(uiWho, uiTie)->iFeeling >= TIE_LIKED) && WouldShare(mpTies->Get(uiWho, uiTie)->uiWho, uiDwelling))
			{
				AddMove(mpTies->Get(uiWho, uiTie)->uiWho, BEHAVIOUR_NONE, uiDwelling);
				return;
			}
		}
	}
	for (ui = 0; ui < TRIES_TO_LET; ui++)
	{
		uiWho = (uint16)((uint32)Random(0, 0x7fff) * NumWhos() / 0x8000);
		if (WouldShare(uiWho, uiDwelling))
		{
			AddMove(uiWho, BEHAVIOUR_NONE, uiDwelling);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives alone, on a lower rung, and can pay for their part of it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WouldShare(uint16 uiWho, uint16 uiDwelling)
{
	SDwelling*	psDwelling;

	psDwelling = mpHouseholds->GetDwelling(uiDwelling);
	return (GetCreature(uiWho)->uiAge == CAG_Grown) && (GetHouseholdOf(uiWho)->uiPeople == 1) && (GetHouseholdOf(uiWho)->uiWeeksOwed == 0) && (GetDwellingOf(uiWho)->uiRung < psDwelling->uiRung) && (GetPartner(uiWho) == BEHAVIOUR_NONE) &&
		(FindMove(uiWho) == NULL) && ((int32)psDwelling->uiRent / psDwelling->uiBeds * 100 <= GetWeeksWages(uiWho) * RENT_OF_WAGES);
}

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
#define TRIES_TO_LET		8
#define LADDER_TOP			4
#define RUNG_FOR_ONE		2			//The highest that somebody who's parted looks at.
#define HOME_FAR			180			//Minutes that somebody would go to work from a home they move to.
#define SPARE_BED			60			//Minutes further that they'd go rather than have a bed too many.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOfMoney(const SCreatureTie* psTie) { return (psTie->uiKind == PTI_Owes) || (psTie->uiKind == PTI_IsOwed); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masCouples.Init();
	masMoves.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::Kill(void)
{
	masMoves.Kill();
	masCouples.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::Write(CFileWriter* pcFile) { return masCouples.Write(pcFile) && masMoves.Write(pcFile); }
bool CPersonCouples::Read(CFileReader* pcFile) { return masCouples.Read(pcFile) && masMoves.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonCouples::Num(void) const { return masCouples.NumElements(); }
SCouple* CPersonCouples::Get(size uiCouple) { return masCouples.Get(uiCouple); }
size CPersonCouples::NumMoves(void) const { return masMoves.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The two that somebody's one of.  NULL if they're single.
//
//////////////////////////////////////////////////////////////////////////
SCouple* CPersonCouples::Find(uint16 uiWho)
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
uint16 CPersonCouples::GetPartner(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpcWorld->GetTies()->Get(uiWho, uiTie);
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
SMove* CPersonCouples::FindMove(uint16 uiWho)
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
void CPersonCouples::Add(uint16 uiWho, uint16 uiOther, uint8 uiState)
{
	SCouple	sCouple;

	sCouple.uiWho = uiWho;
	sCouple.uiOther = uiOther;
	sCouple.uiSince = mpcWorld->GetDay();
	sCouple.uiOwner = BEHAVIOUR_NONE;
	sCouple.uiState = uiState;
	sCouple.uiLow = 0;
	masCouples.Add(&sCouple);
}


//////////////////////////////////////////////////////////////////////////
//
// Once two who like each other have been together, one of them sometimes asks.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::ThinkOfAsking(uint16 uiWho, uint16 uiOther)
{
	if ((mpcWorld->GetTies()->GetFeeling(uiWho, uiOther) >= ASK_LIKED) && (mpcWorld->GetTies()->GetFeeling(uiOther, uiWho) >= ASK_LIKED) && MayBe(uiWho, uiOther) && (mpcWorld->Random(1, ASK_ONE_IN) == 1))
	{
		AskOut(uiWho, uiOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who are grown and single, of about an age and not family.  Not when one owes the other money: that's what they are to each
// other until it's paid.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::MayBe(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;
	SCreatureTie*	psTheirs;
	int32			iYears;

	if ((mpcWorld->GetCreature(uiWho)->uiAge < CAG_Grown) || (mpcWorld->GetCreature(uiOther)->uiAge < CAG_Grown) || (GetPartner(uiWho) != BEHAVIOUR_NONE) || (GetPartner(uiOther) != BEHAVIOUR_NONE) || (FindMove(uiWho) != NULL) || (FindMove(uiOther) != NULL))
	{
		return false;
	}
	psTie = mpcWorld->GetTies()->Find(uiWho, uiOther);
	psTheirs = mpcWorld->GetTies()->Find(uiOther, uiWho);
	if ((psTie == NULL) || (psTheirs == NULL) || (psTie->uiKind == CTI_Family) || (psTheirs->uiKind == CTI_Family) || IsOfMoney(psTie) || IsOfMoney(psTheirs))
	{
		return false;
	}
	iYears = ((int32)mpcWorld->GetCreature(uiWho)->uiBorn - (int32)mpcWorld->GetCreature(uiOther)->uiBorn) / 365;
	return (iYears <= ASK_YEARS) && (iYears >= -ASK_YEARS) && mpcWorld->MayPair(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The bolder one asks.  The more they're liked and the nearer they live, the likelier it's a yes.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::AskOut(uint16 uiWho, uint16 uiOther)
{
	uint16	uiAsks;
	uint16	uiAsked;
	int32	iApart;

	iApart = mpcWorld->GetDistance(uiWho, mpcWorld->GetCreature(uiWho)->sHome, mpcWorld->GetCreature(uiOther)->sHome);
	iApart = (iApart > ASK_FARTHEST) ? ASK_FARTHEST : iApart;
	uiAsks = (GetScaleSide(mpcWorld->GetCreature(uiOther)->uiScales, CSC_Bold) == SS_First) ? uiOther : uiWho;
	uiAsked = (uiAsks == uiWho) ? uiOther : uiWho;
	if (mpcWorld->Random(0, 99) >= mpcWorld->GetTies()->GetFeeling(uiAsked, uiAsks) + ASK_NEAR - iApart / ASK_FARTHER)
	{
		mpcWorld->GetTies()->Change(uiAsks, uiAsked, ASK_REFUSED, CTR_Parting, mpcWorld->GetDay());
		return;
	}
	mpcWorld->GetTies()->Find(uiWho, uiOther)->uiKind = CTI_Partner;
	mpcWorld->GetTies()->Find(uiOther, uiWho)->uiKind = CTI_Partner;
	mpcWorld->GetTies()->Change(uiWho, uiOther, ASK_AGREED, CTR_TimeTogether, mpcWorld->GetDay());
	mpcWorld->GetTies()->Change(uiOther, uiWho, ASK_AGREED, CTR_TimeTogether, mpcWorld->GetDay());
	Add(uiWho, uiOther, CU_GoingOut);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day for each couple, in the minute of the first of the two.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::PassCouple(uint16 uiWho)
{
	SCouple*	psCouple;
	int8		iLess;

	psCouple = Find(uiWho);
	if ((psCouple == NULL) || (psCouple->uiWho != uiWho))
	{
		return;
	}
	if ((mpcWorld->GetDay() + uiWho) % DAYS_IN_WEEK == 0)
	{
		WearDown(psCouple);
	}
	iLess = mpcWorld->GetTies()->GetFeeling(uiWho, psCouple->uiOther);
	iLess = (mpcWorld->GetTies()->GetFeeling(psCouple->uiOther, uiWho) < iLess) ? mpcWorld->GetTies()->GetFeeling(psCouple->uiOther, uiWho) : iLess;
	psCouple->uiLow = (iLess < PART_BELOW) ? (uint8)(psCouple->uiLow + 1) : (uint8)0;
	if (psCouple->uiLow >= PART_DAYS)
	{
		Part(psCouple);
		return;
	}
	if (((mpcWorld->GetDay() + uiWho) % DAYS_IN_WEEK == LOOKS_ON_DAY) && IsLookingForHome(psCouple))
	{
		LiveTogether(psCouple);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two who've gone out for long enough, and like each other well enough, to live together.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::IsLookingForHome(SCouple* psCouple)
{
	return (psCouple->uiState == CU_GoingOut) && ((uint16)(mpcWorld->GetDay() - psCouple->uiSince) >= GO_OUT_DAYS) && (mpcWorld->GetTies()->GetFeeling(psCouple->uiWho, psCouple->uiOther) >= LIVE_LIKED) && (mpcWorld->GetTies()->GetFeeling(psCouple->uiOther, psCouple->uiWho) >= LIVE_LIKED);
}


//////////////////////////////////////////////////////////////////////////
//
// A week wears a little off what each thinks of the other, which being together makes up for.  Now and then it's a bad one: oftener
// for the hot-tempered, those who owe rent, and those who've hardly seen each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::WearDown(SCouple* psCouple)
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
		psTie = mpcWorld->GetTies()->Find(auiBoth[ui], auiBoth[1 - ui]);
		psTie->iFeeling = (int8)(psTie->iFeeling - ((psTie->iFeeling > 0) ? psTie->iFeeling * WEAR_OF_100 / 100 : 0));
		iChance = (int16)(iChance + ((GetScaleSide(mpcWorld->GetCreature(auiBoth[ui])->uiScales, CSC_Calm) == SS_Second) ? PATCH_IN_1000 : 0));
	}
	iChance = (int16)(iChance + ((mpcWorld->GetHouseholdOf(psCouple->uiWho)->uiWeeksOwed != 0) ? PATCH_IN_1000 : 0));
	iChance = (int16)(iChance + (((uint8)((uint8)mpcWorld->GetDay() - psTie->uiMet) >= PATCH_APART_DAYS) ? PATCH_IN_1000 * 2 : 0));
	if (mpcWorld->Random(0, 999) >= iChance)
	{
		return;
	}
	for (ui = 0; ui < 2; ui++)
	{
		psTie = mpcWorld->GetTies()->Find(auiBoth[ui], auiBoth[1 - ui]);
		iCosts = (int8)mpcWorld->Random(PATCH_LEAST, PATCH_MOST);
		mpcWorld->GetTies()->Change(auiBoth[ui], auiBoth[1 - ui], (int8)-iCosts, CTR_Quarrel, psTie->uiMet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With whoever has room for the other, or in an empty home that they can pay for between them.  Failing both they look again in a
// week.  Nobody moves out owing rent.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::LiveTogether(SCouple* psCouple)
{
	uint16	uiHost;
	uint16	uiGuest;
	uint16	uiDwelling;
	uint8	uiPass;

	if ((FindMove(psCouple->uiWho) != NULL) || (FindMove(psCouple->uiOther) != NULL) || (mpcWorld->GetHouseholdOf(psCouple->uiWho)->uiWeeksOwed != 0) || (mpcWorld->GetHouseholdOf(psCouple->uiOther)->uiWeeksOwed != 0))
	{
		return;
	}
	psCouple->uiOwner = BEHAVIOUR_NONE;
	if ((mpcWorld->GetPerson(psCouple->uiWho)->uiHousehold == mpcWorld->GetPerson(psCouple->uiOther)->uiHousehold) && !mpcWorld->IsLetByBed(mpcWorld->GetHouseholdOf(psCouple->uiWho)->uiDwelling))
	{
		psCouple->uiState = CU_Together;
		mpcWorld->GetHomes()->AddFamily(psCouple->uiWho);
		return;
	}
	uiHost = (mpcWorld->GetHomes()->GetDwellingOf(psCouple->uiWho)->uiRung >= mpcWorld->GetHomes()->GetDwellingOf(psCouple->uiOther)->uiRung) ? psCouple->uiWho : psCouple->uiOther;
	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		uiGuest = (uiHost == psCouple->uiWho) ? psCouple->uiOther : psCouple->uiWho;
		if (mpcWorld->GetHomes()->IsHeadOf(uiHost) && (GetWayFrom(mpcWorld->GetHouseholdOf(uiHost)->uiDwelling, uiGuest) <= HOME_FAR) && (mpcWorld->GetHouseholdOf(uiHost)->uiPeople + CountMovers(uiGuest) <= mpcWorld->GetHomes()->GetDwellingOf(uiHost)->uiBeds))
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
// Themselves and the children they'd take with them.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCouples::CountMovers(uint16 uiWho)
{
	uint16	uiOther;
	uint8	uiMovers;

	uiMovers = 1;
	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		uiMovers = (uint8)(uiMovers + (((uiOther != uiWho) && mpcWorld->GetHomes()->IsChildOf(uiOther, uiWho)) ? 1 : 0));
	}
	return uiMovers;
}


//////////////////////////////////////////////////////////////////////////
//
// How long they'd be on their way to work from there, or without any, from where they live now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCouples::GetWayFrom(uint16 uiDwelling, uint16 uiWho)
{
	SPlace	sPlace;

	if (!mpcWorld->FindDwellingPlace(uiDwelling, &sPlace))
	{
		return 0;
	}
	return mpcWorld->GetDistance(uiWho, sPlace, mpcWorld->GetWork()->IsJob(uiWho) ? mpcWorld->GetWork()->Get(mpcWorld->GetPerson(uiWho)->uiPost)->sPlace : mpcWorld->GetCreature(uiWho)->sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to where the two of them work, with as few beds too many as there can be.  Both are the same one if somebody's alone.
// It's one that's let: they save together before they buy.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCouples::FindEmptyHome(uint8 uiRung, uint8 uiPeople, int32 iRentMost, uint16 uiWho, uint16 uiOther)
{
	SDwelling*	psDwelling;
	uint16		uiBest;
	uint16		ui;
	uint32		uiLeast;
	uint32		uiScore;

	uiBest = BEHAVIOUR_NONE;
	uiLeast = 0xffffffff;
	for (ui = 0; ui < mpcWorld->GetHouseholds()->NumDwellings(); ui++)
	{
		psDwelling = mpcWorld->GetHouseholds()->GetDwelling(ui);
		if ((psDwelling->uiRung != uiRung) || !mpcWorld->GetHomes()->IsToLet(ui, uiPeople, iRentMost))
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
uint16 CPersonCouples::FindHomeForTwo(SCouple* psCouple)
{
	uint16	uiDwelling;
	uint8	uiPeople;
	int32	iRung;
	int32	iMoney;
	int32	iRentMost;

	uiPeople = (uint8)(CountMovers(psCouple->uiWho) + CountMovers(psCouple->uiOther));
	iRentMost = (mpcWorld->GetHomes()->GetWeeksWages(psCouple->uiWho) + mpcWorld->GetHomes()->GetWeeksWages(psCouple->uiOther)) * RENT_OF_WAGES / 100;
	iMoney = mpcWorld->GetHomes()->GetShare(psCouple->uiWho) + mpcWorld->GetHomes()->GetShare(psCouple->uiOther);
	iRentMost = (iMoney < iRentMost) ? iMoney : iRentMost;
	iRung = mpcWorld->GetHomes()->GetDwellingOf(psCouple->uiWho)->uiRung;
	iRung = (mpcWorld->GetHomes()->GetDwellingOf(psCouple->uiOther)->uiRung > iRung) ? mpcWorld->GetHomes()->GetDwellingOf(psCouple->uiOther)->uiRung : iRung;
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
uint16 CPersonCouples::FindHomeForOne(uint16 uiWho)
{
	uint16	uiDwelling;
	uint16	uiBest;
	uint16	uiWay;
	uint16	uiShortest;
	int32	iRung;
	int32	iWages;

	iWages = mpcWorld->GetHomes()->GetWeeksWages(uiWho);
	uiBest = BEHAVIOUR_NONE;
	uiShortest = HOME_FAR + 1;
	for (uiDwelling = 0; uiDwelling < mpcWorld->GetHouseholds()->NumDwellings(); uiDwelling++)
	{
		if ((uiDwelling != mpcWorld->GetHouseholdOf(uiWho)->uiDwelling) && HasBedToLet(uiDwelling) && !IsPromised(uiDwelling) && ((int32)mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiRent / mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiBeds * 100 <= iWages * RENT_OF_WAGES))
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
bool CPersonCouples::HasBedToLet(uint16 uiDwelling)
{
	SDwelling*	psDwelling;

	psDwelling = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling);
	return (psDwelling->uiHousehold != BEHAVIOUR_NONE) && mpcWorld->IsLetByBed(uiDwelling) && (mpcWorld->GetHouseholds()->Get(psDwelling->uiHousehold)->uiPeople < psDwelling->uiBeds) && (mpcWorld->GetHouseholds()->Get(psDwelling->uiHousehold)->uiWeeksOwed == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's on their way to live there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::IsPromised(uint16 uiDwelling)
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
void CPersonCouples::AddMove(uint16 uiWho, uint16 uiWith, uint16 uiDwelling)
{
	SMove	sMove;

	sMove.uiWho = uiWho;
	sMove.uiWith = uiWith;
	sMove.uiDwelling = uiDwelling;
	sMove.uiUntil = (uint16)(mpcWorld->GetDay() + MOVE_DAYS);
	masMoves.Add(&sMove);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::ForgetMove(uint16 uiWho)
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
uint16 CPersonCouples::GetMoveTo(uint16 uiWho)
{
	SMove*	psMove;

	psMove = FindMove(uiWho);
	if (psMove == NULL)
	{
		return BEHAVIOUR_NONE;
	}
	return ((psMove->uiDwelling == BEHAVIOUR_NONE) && (psMove->uiWith != BEHAVIOUR_NONE) && mpcWorld->HasHome(psMove->uiWith)) ? mpcWorld->GetHouseholdOf(psMove->uiWith)->uiDwelling : psMove->uiDwelling;
}


//////////////////////////////////////////////////////////////////////////
//
// In their own time, by day.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::FindMoving(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	SMove*	psMove;

	psMove = masMoves.IsEmpty() ? NULL : FindMove(uiWho);
	if ((psMove == NULL) || (GetMoveTo(uiWho) == BEHAVIOUR_NONE) || !mpcWorld->IsFreeToGo(uiWho))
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
void CPersonCouples::PassMove(uint16 uiWho)
{
	SMove*	psMove;

	psMove = masMoves.IsEmpty() ? NULL : FindMove(uiWho);
	if ((psMove == NULL) || (mpcWorld->GetDay() == psMove->uiUntil) || ((uint16)(mpcWorld->GetDay() - psMove->uiUntil) >= HALF_OF_DAYS) || mpcWorld->IsAsleep(uiWho) || mpcWorld->GetCases()->IsLockedUp(uiWho) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_MoveHome))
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
bool CPersonCouples::Pack(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint32		uiItem;
	uint8		uiMeals;
	uint8		ui;

	if (FindMove(uiWho) == NULL)
	{
		return false;
	}
	psHousehold = mpcWorld->GetHouseholdOf(uiWho);
	uiMeals = (psHousehold->uiLarder != ITEM_NONE) ? (uint8)(mpcWorld->CountHeld(psHousehold->uiLarder, PIT_Food) / psHousehold->uiPeople) : (uint8)0;
	uiMeals = (uiMeals > MOVE_MEALS) ? (uint8)MOVE_MEALS : uiMeals;
	for (ui = 0; ui < uiMeals; ui++)
	{
		uiItem = mpcWorld->GetItems()->FindHeld(psHousehold->uiLarder, PIT_Food);
		mpcWorld->GetItems()->Remove(uiItem);
	}
	return mpcWorld->GetItems()->AddCarried(PIT_Bag, uiMeals, uiWho) != ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They live there from now on, with the children they bring if it's with a partner.  False if it's been let to others, there isn't
// room any more or they owe rent and leave others with it: a couple looks again in a week, and one who's parted in a day or two.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::MoveIn(uint16 uiWho)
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
	uiHousehold = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold;
	uiMovers = (uiWith != BEHAVIOUR_NONE) ? CountMovers(uiWho) : (uint8)1;
	if ((uiHousehold == BEHAVIOUR_NONE) && (uiWith == BEHAVIOUR_NONE) && (mpcWorld->GetHouseholdOf(uiWho)->uiPeople == 1) && (mpcWorld->GetHouseholdOf(uiWho)->uiWeeksOwed != 0) && !mpcWorld->IsLetByBed(uiDwelling))
	{
		return mpcWorld->GetHomes()->MoveTo(mpcWorld->GetPerson(uiWho)->uiHousehold, uiDwelling);		//As whoever has to go does, and there's nobody that they'd leave the debt with.
	}
	if ((uiHousehold == mpcWorld->GetPerson(uiWho)->uiHousehold) || (mpcWorld->GetHouseholdOf(uiWho)->uiWeeksOwed != 0) || ((uiHousehold != BEHAVIOUR_NONE) && ((uiWith != BEHAVIOUR_NONE) ? (mpcWorld->GetPerson(uiWith)->uiHousehold != uiHousehold) : !HasBedToLet(uiDwelling))) ||
		(((uiHousehold != BEHAVIOUR_NONE) ? mpcWorld->GetHouseholds()->Get(uiHousehold)->uiPeople : 0) + uiMovers > mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiBeds))
	{
		if (LivesWithEx(uiWho) && (uiWith == BEHAVIOUR_NONE))
		{
			AddMove(uiWho, BEHAVIOUR_NONE, BEHAVIOUR_NONE);
		}
		return false;
	}
	mpcWorld->GetHomes()->ChangeHousehold(uiWho, uiDwelling, uiWith != BEHAVIOUR_NONE);
	psCouple = Find(uiWho);
	if ((psCouple != NULL) && (uiWith != BEHAVIOUR_NONE) && (mpcWorld->GetPerson(uiWho)->uiHousehold == mpcWorld->GetPerson(uiWith)->uiHousehold))
	{
		psCouple->uiState = CU_Together;
		mpcWorld->GetHomes()->AddFamily(uiWho);
	}
	if ((uiWith == BEHAVIOUR_NONE) && mpcWorld->IsLetByBed(uiDwelling))
	{
		MeetFlatmates(uiWho);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've parted from somebody and neither has gone yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCouples::LivesWithEx(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpcWorld->GetTies()->Get(uiWho, uiTie);
		if ((psTie->uiWho != BEHAVIOUR_NONE) && (psTie->uiKind == PTI_Parted) && (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == mpcWorld->GetPerson(uiWho)->uiHousehold))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who share with somebody new know them from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::MeetFlatmates(uint16 uiWho)
{
	uint16	uiOther;

	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && (mpcWorld->GetTies()->Find(uiWho, uiOther) == NULL) && (mpcWorld->GetTies()->Find(uiOther, uiWho) == NULL))
		{
			mpcWorld->GetTies()->Add(uiWho, uiOther, PTI_Flatmate, (int8)mpcWorld->Random(5, 25), CTR_TimeTogether, mpcWorld->GetDay());
			mpcWorld->GetTies()->Add(uiOther, uiWho, PTI_Flatmate, (int8)mpcWorld->Random(5, 25), CTR_TimeTogether, mpcWorld->GetDay());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They keep away from each other for some weeks.  If they lived together one of them looks for somewhere else.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::Part(SCouple* psCouple)
{
	uint16	uiWho;
	uint16	uiOther;
	uint16	uiGoes;
	uint8	uiNeed;

	uiWho = psCouple->uiWho;
	uiOther = psCouple->uiOther;
	uiGoes = (psCouple->uiState == CU_Together) ? GetWhoGoes(psCouple) : (uint16)BEHAVIOUR_NONE;
	mpcWorld->GetGrief()->GrieveParting(psCouple, uiGoes);
	masCouples.RemoveAt((size)(psCouple - masCouples.GetData()));
	ForgetMove(uiWho);
	ForgetMove(uiOther);
	mpcWorld->GetTies()->Add(uiWho, uiOther, PTI_Parted, PARTED_FEELING, CTR_Parting, mpcWorld->GetDay());
	mpcWorld->GetTies()->Add(uiOther, uiWho, PTI_Parted, PARTED_FEELING, CTR_Parting, mpcWorld->GetDay());
	for (uiNeed = CN_Company; uiNeed <= CN_Fun; uiNeed++)
	{
		mpcWorld->GetCreature(uiWho)->auiLevels[uiNeed] = (uint8)(mpcWorld->GetCreature(uiWho)->auiLevels[uiNeed] / 2);
		mpcWorld->GetCreature(uiOther)->auiLevels[uiNeed] = (uint8)(mpcWorld->GetCreature(uiOther)->auiLevels[uiNeed] / 2);
	}
	if (uiGoes != BEHAVIOUR_NONE)
	{
		LookForRoom(uiGoes);		//They live there until they've found some.
	}
	else
	{
		mpcWorld->ShutOut(uiWho, mpcWorld->GetPerson(uiOther)->uiHousehold);
		mpcWorld->ShutOut(uiOther, mpcWorld->GetPerson(uiWho)->uiHousehold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not whom the children are closest to, whose home it was, or who earns the more: the first of those that there is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCouples::GetWhoGoes(SCouple* psCouple)
{
	uint16	uiChild;
	int32	iCloser;
	int32	iChildren;

	iCloser = 0;
	iChildren = 0;
	for (uiChild = mpcWorld->GetHouseholdOf(psCouple->uiWho)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcWorld->GetHouseholds()->GetNext(uiChild))
	{
		if (mpcWorld->GetCreature(uiChild)->uiAge < CAG_Grown)
		{
			iChildren++;
			iCloser += mpcWorld->GetTies()->GetFeeling(uiChild, psCouple->uiWho) + mpcWorld->GetTies()->GetFeeling(psCouple->uiWho, uiChild) - mpcWorld->GetTies()->GetFeeling(uiChild, psCouple->uiOther) - mpcWorld->GetTies()->GetFeeling(psCouple->uiOther, uiChild);
		}
	}
	if (iChildren == 0)
	{
		if (psCouple->uiOwner != BEHAVIOUR_NONE)
		{
			return (psCouple->uiOwner == psCouple->uiWho) ? psCouple->uiOther : psCouple->uiWho;
		}
		iCloser = mpcWorld->GetHomes()->GetWeeksWages(psCouple->uiWho) - mpcWorld->GetHomes()->GetWeeksWages(psCouple->uiOther);
	}
	return (iCloser >= 0) ? psCouple->uiOther : psCouple->uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// If there's nowhere they look again in a day or two.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::LookForRoom(uint16 uiWho)
{
	AddMove(uiWho, BEHAVIOUR_NONE, FindHomeForOne(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a week.  What those who've parted hold against each other wears off.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::MendParted(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiTie;

	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		psTie = mpcWorld->GetTies()->Get(uiWho, uiTie);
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
void CPersonCouples::LetBed(uint16 uiHousehold)
{
	uint16	uiDwelling;
	uint16	uiWho;
	uint8	uiTie;
	uint8	ui;

	uiDwelling = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiDwelling;
	if (!HasBedToLet(uiDwelling) || IsPromised(uiDwelling))
	{
		return;
	}
	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			if ((mpcWorld->GetTies()->Get(uiWho, uiTie)->uiWho != BEHAVIOUR_NONE) && (mpcWorld->GetTies()->Get(uiWho, uiTie)->iFeeling >= TIE_LIKED) && WouldShare(mpcWorld->GetTies()->Get(uiWho, uiTie)->uiWho, uiDwelling))
			{
				AddMove(mpcWorld->GetTies()->Get(uiWho, uiTie)->uiWho, BEHAVIOUR_NONE, uiDwelling);
				return;
			}
		}
	}
	for (ui = 0; ui < TRIES_TO_LET; ui++)
	{
		uiWho = (uint16)((uint32)mpcWorld->Random(0, 0x7fff) * mpcWorld->NumWhos() / 0x8000);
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
bool CPersonCouples::WouldShare(uint16 uiWho, uint16 uiDwelling)
{
	SDwelling*	psDwelling;

	psDwelling = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling);
	return (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Grown) && mpcWorld->HasHome(uiWho) && (mpcWorld->GetHouseholdOf(uiWho)->uiPeople == 1) && (mpcWorld->GetHouseholdOf(uiWho)->uiWeeksOwed == 0) && (mpcWorld->GetHomes()->GetDwellingOf(uiWho)->uiRung < psDwelling->uiRung) && (GetPartner(uiWho) == BEHAVIOUR_NONE) &&
		(FindMove(uiWho) == NULL) && ((int32)psDwelling->uiRent / psDwelling->uiBeds * 100 <= mpcWorld->GetHomes()->GetWeeksWages(uiWho) * RENT_OF_WAGES);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's gone: nobody's with them, and neither they nor whoever was to live with them moves.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCouples::Forget(uint16 uiWho)
{
	SCouple*	psCouple;
	size		ui;

	psCouple = Find(uiWho);
	if (psCouple != NULL)
	{
		masCouples.RemoveAt((size)(psCouple - masCouples.GetData()));
	}
	ForgetMove(uiWho);
	for (ui = masMoves.NumElements(); ui > 0; ui--)
	{
		if (masMoves.Get(ui - 1)->uiWith == uiWho)
		{
			masMoves.RemoveAt(ui - 1);
		}
	}
}

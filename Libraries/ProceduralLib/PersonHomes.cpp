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
#include "PersonWorld.h"


#define NEARER_WEEKS		3		//How often those who go far to work or to school look for a home that's nearer,
#define NEARER_IN_HAND		2		//and how many weeks of its rent they need to have.


//////////////////////////////////////////////////////////////////////////
//
// The other side of a home that's bought, for which it's more than 0, or sold: a town says who that is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HomeTraded(uint16, int32) {}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a bank that would lend them so much for a home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLoanToBeHad(uint16, int32) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Before they move there, whether it's bought or let.  What they have already is sold first, as that's part of what they pay with.  False
// if they can't pay for it, and then nothing's changed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BuyHome(uint16 uiHousehold, uint16 uiDwelling)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iHas;
	int32		iLent;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iPrice = mpHouseholds->GetDwelling(uiDwelling)->iPrice;
	iHas = psHousehold->iMoney + mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan - (int32)mpHouseholds->GetDwelling(uiDwelling)->uiRent * PLENTY_RENTS;		//But for some that they keep.
	iLent = (iPrice > iHas) ? iPrice - iHas : 0;
	iLent = (iLent > iPrice - mpHouseholds->GetDeposit(uiDwelling)) ? iPrice - mpHouseholds->GetDeposit(uiDwelling) : iLent;
	if ((iPrice > 0) && ((psHousehold->iMoney + mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan + iLent < iPrice) || ((iLent > 0) && !IsLoanToBeHad(uiHousehold, iLent))))
	{
		return false;
	}
	SellHome(uiHousehold);
	if (iPrice == 0)
	{
		return true;
	}
	if (iLent > 0)
	{
		mpHouseholds->Earn(uiHousehold, iLent);
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iLent, MW_Bank);
		mpHouseholds->SetLoan(uiHousehold, iLent + iLent / 100 * HOME_INTEREST);
	}
	mpHouseholds->Spend(uiHousehold, iPrice);
	HomeTraded(uiDwelling, iPrice);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// If it's theirs.  The bank has what's still owed for it first.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SellHome(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iPaid;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iPrice = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice;
	if (iPrice == 0)
	{
		return;
	}
	mpHouseholds->Earn(uiHousehold, iPrice);
	HomeTraded(psHousehold->uiDwelling, -iPrice);
	iPaid = (psHousehold->iLoan < psHousehold->iMoney) ? psHousehold->iLoan : psHousehold->iMoney;
	if ((iPaid > 0) && mpHouseholds->Spend(uiHousehold, iPaid))
	{
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Bank);
	}
	mpHouseholds->SetLoan(uiHousehold, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// All of them, whether they buy it or it's let to them.  False if they can't pay for it, and then nothing's changed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MoveTo(uint16 uiHousehold, uint16 uiDwelling)
{
	uint16	uiWho;

	if (!BuyHome(uiHousehold, uiDwelling))
	{
		return false;
	}
	mpHouseholds->Move(uiHousehold, uiDwelling);
	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		GetCreature(uiWho)->uiHome = uiDwelling;
	}
	Settle(uiHousehold);
	BringBabies(uiHousehold);
	LearnWays(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who have a long way to work or to school live somewhere that's no more than half as far, if there's a home to let there that they can
// pay for.  Whoever owns theirs stays, and so do those who share a flat by the bed.  Not all of them look in the same week.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MoveNearer(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiDwelling;
	uint16		uiFar;
	uint16		uiWho;
	int32		iRentMost;

	psHousehold = mpHouseholds->Get(uiHousehold);
	uiDwelling = psHousehold->uiDwelling;
	if (((muiDay / DAYS_IN_WEEK + uiHousehold) % NEARER_WEEKS != 0) || (psHousehold->uiWeeksOwed != 0) || (mpHouseholds->GetDwelling(uiDwelling)->iPrice != 0) || IsLetByBed(uiDwelling) || IsPromised(uiDwelling))
	{
		return false;
	}
	uiFar = GetLongestWay(uiHousehold);
	if (uiFar <= FAR_FROM_WORK)
	{
		return false;
	}
	iRentMost = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (FindMove(uiWho) != NULL)
		{
			return false;
		}
		iRentMost += GetWeeksWages(uiWho);
	}
	iRentMost = iRentMost * RENT_OF_WAGES / 100;
	iRentMost = (psHousehold->iMoney / NEARER_IN_HAND < iRentMost) ? psHousehold->iMoney / NEARER_IN_HAND : iRentMost;
	uiDwelling = FindNearerHome(uiHousehold, iRentMost, (uint16)(uiFar / 2));
	return (uiDwelling != BEHAVIOUR_NONE) && MoveTo(uiHousehold, uiDwelling);
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever has the longest way has the shortest there is, on the rung they're on or one beside it.  Nobody goes to a free one for that.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindNearerHome(uint16 uiHousehold, int32 iRentMost, uint16 uiFarMost)
{
	CArrayTemplate<uint16>	auiLongest;		//Minutes from each home, or BEHAVIOUR_NONE for those that they can't have.
	SHousehold*				psHousehold;
	int32					iRung;
	int32					iFound;
	uint16					uiFar;
	uint16					uiBest;
	uint16					uiLeast;
	uint16					uiWho;
	uint16					ui;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iRung = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRung;
	auiLongest.Init();
	for (ui = 0; ui < mpHouseholds->NumDwellings(); ui++)
	{
		iFound = mpHouseholds->GetDwelling(ui)->uiRung;
		uiFar = ((iFound >= iRung - 1) && (iFound <= iRung + 1) && ((iFound != 0) || (iRung == 0)) && IsHomeToLet(ui, psHousehold->uiPeople, iRentMost) && !IsLetByBed(ui)) ? (uint16)0 : (uint16)BEHAVIOUR_NONE;
		auiLongest.Add(&uiFar);
	}
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (HasWayToPost(uiWho))
		{
			MeasureHomes(uiWho, &auiLongest);
		}
	}
	uiBest = BEHAVIOUR_NONE;
	uiLeast = (uint16)(uiFarMost + 1);
	for (ui = 0; ui < auiLongest.NumElements(); ui++)
	{
		if (*auiLongest.Get(ui) < uiLeast)
		{
			uiBest = ui;
			uiLeast = *auiLongest.Get(ui);
		}
	}
	auiLongest.Kill();
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is to their post from each home that isn't BEHAVIOUR_NONE in pauiLongest, if that's farther than what's there.  A town that has
// streets measures it along them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MeasureHomes(uint16 uiWho, CArrayTemplate<uint16>* pauiLongest)
{
	SPlace	sPlace;
	uint16	uiFar;
	uint16	ui;

	for (ui = 0; ui < pauiLongest->NumElements(); ui++)
	{
		if ((*pauiLongest->Get(ui) != BEHAVIOUR_NONE) && FindDwellingPlace(ui, &sPlace))
		{
			uiFar = GetDistance(uiWho, sPlace, GetPost(GetPerson(uiWho)->uiPost)->sPlace);
			*pauiLongest->Get(ui) = (uiFar > *pauiLongest->Get(ui)) ? uiFar : *pauiLongest->Get(ui);
		}
	}
}


//A cot at a nursery is found again wherever they live.
bool CPersonWorld::HasWayToPost(uint16 uiWho) { return (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (GetCreature(uiWho)->uiAge != CAG_Baby); }


//////////////////////////////////////////////////////////////////////////
//
// In minutes from where they live, of those who have a post or go to school.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetLongestWay(uint16 uiHousehold)
{
	uint16	uiWho;
	uint16	uiFar;
	uint16	uiLongest;

	uiLongest = 0;
	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		uiFar = HasWayToPost(uiWho) ? GetWayToWork(uiWho, GetPerson(uiWho)->uiPost) : (uint16)0;
		uiLongest = (uiFar > uiLongest) ? uiFar : uiLongest;
	}
	return uiLongest;
}


//////////////////////////////////////////////////////////////////////////
//
// Empty, with a bed for each of them and no more than that a week.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsHomeToLet(uint16 uiDwelling, uint8 uiPeople, int32 iRentMost)
{
	SDwelling*	psDwelling;

	psDwelling = mpHouseholds->GetDwelling(uiDwelling);
	return (psDwelling->uiHousehold == BEHAVIOUR_NONE) && (psDwelling->uiBeds >= uiPeople) && (psDwelling->iPrice == 0) && ((int32)psDwelling->uiRent <= iRentMost) && !IsPromised(uiDwelling);
}

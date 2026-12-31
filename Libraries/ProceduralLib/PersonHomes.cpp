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
#define DEBT_MOST			60000


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::Kill(void)
{
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Before they move there, whether it's bought or let.  What they have already is sold first, as that's part of what they pay with.  False
// if they can't pay for it, and then nothing's changed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::Buy(uint16 uiHousehold, uint16 uiDwelling)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iHas;
	int32		iLent;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	iPrice = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->iPrice;
	iHas = psHousehold->iMoney + mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan - (int32)mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiRent * PLENTY_RENTS;		//But for some that they keep.
	iLent = (iPrice > iHas) ? iPrice - iHas : 0;
	iLent = (iLent > iPrice - mpcWorld->GetHouseholds()->GetDeposit(uiDwelling)) ? iPrice - mpcWorld->GetHouseholds()->GetDeposit(uiDwelling) : iLent;
	if ((iPrice > 0) && ((psHousehold->iMoney + mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan + iLent < iPrice) || ((iLent > 0) && !mpcWorld->IsLoanToBeHad(uiHousehold, iLent))))
	{
		return false;
	}
	Sell(uiHousehold);
	if (iPrice == 0)
	{
		return true;
	}
	if (iLent > 0)
	{
		mpcWorld->GetHouseholds()->Earn(uiHousehold, iLent);
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iLent, MW_Bank);
		mpcWorld->GetHouseholds()->SetLoan(uiHousehold, iLent + iLent / 100 * HOME_INTEREST);
	}
	mpcWorld->GetHouseholds()->Spend(uiHousehold, iPrice);
	mpcWorld->HomeTraded(uiDwelling, iPrice);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// If it's theirs.  The bank has what's still owed for it first.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::Sell(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iPaid;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	iPrice = mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->iPrice;
	if (iPrice == 0)
	{
		return;
	}
	mpcWorld->GetHouseholds()->Earn(uiHousehold, iPrice);
	mpcWorld->HomeTraded(psHousehold->uiDwelling, -iPrice);
	iPaid = (psHousehold->iLoan < psHousehold->iMoney) ? psHousehold->iLoan : psHousehold->iMoney;
	if ((iPaid > 0) && mpcWorld->GetHouseholds()->Spend(uiHousehold, iPaid))
	{
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Bank);
	}
	mpcWorld->GetHouseholds()->SetLoan(uiHousehold, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// All of them, whether they buy it or it's let to them.  False if they can't pay for it, and then nothing's changed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::MoveTo(uint16 uiHousehold, uint16 uiDwelling)
{
	uint16	uiWho;

	if (!Buy(uiHousehold, uiDwelling))
	{
		return false;
	}
	mpcWorld->GetHouseholds()->Move(uiHousehold, uiDwelling);
	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		mpcWorld->GetCreature(uiWho)->uiHome = uiDwelling;
	}
	mpcWorld->Settle(uiHousehold);
	BringBabies(uiHousehold);
	mpcWorld->LearnWays(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who have a long way to work or to school live somewhere that's no more than half as far, if there's a home to let there that they can
// pay for.  Whoever owns theirs stays, and so do those who share a flat by the bed.  Not all of them look in the same week.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::MoveNearer(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiDwelling;
	uint16		uiFar;
	uint16		uiWho;
	int32		iRentMost;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiDwelling = psHousehold->uiDwelling;
	if (((mpcWorld->GetDay() / DAYS_IN_WEEK + uiHousehold) % NEARER_WEEKS != 0) || (psHousehold->uiWeeksOwed != 0) || (mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->iPrice != 0) || mpcWorld->IsLetByBed(uiDwelling) || mpcWorld->GetCouples()->IsPromised(uiDwelling))
	{
		return false;
	}
	uiFar = GetLongestWay(uiHousehold);
	if (uiFar <= FAR_FROM_WORK)
	{
		return false;
	}
	iRentMost = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (mpcWorld->GetCouples()->FindMove(uiWho) != NULL)
		{
			return false;
		}
		iRentMost += GetWeeksWages(uiWho);
	}
	iRentMost = iRentMost * RENT_OF_WAGES / 100;
	iRentMost = (psHousehold->iMoney / NEARER_IN_HAND < iRentMost) ? psHousehold->iMoney / NEARER_IN_HAND : iRentMost;
	uiDwelling = FindNearer(uiHousehold, iRentMost, (uint16)(uiFar / 2));
	return (uiDwelling != BEHAVIOUR_NONE) && MoveTo(uiHousehold, uiDwelling);
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever has the longest way has the shortest there is, on the rung they're on or one beside it.  Nobody goes to a free one for that.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonHomes::FindNearer(uint16 uiHousehold, int32 iRentMost, uint16 uiFarMost)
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

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	iRung = mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRung;
	auiLongest.Init();
	for (ui = 0; ui < mpcWorld->GetHouseholds()->NumDwellings(); ui++)
	{
		iFound = mpcWorld->GetHouseholds()->GetDwelling(ui)->uiRung;
		uiFar = ((iFound >= iRung - 1) && (iFound <= iRung + 1) && ((iFound != 0) || (iRung == 0)) && IsToLet(ui, psHousehold->uiPeople, iRentMost) && !mpcWorld->IsLetByBed(ui)) ? (uint16)0 : (uint16)BEHAVIOUR_NONE;
		auiLongest.Add(&uiFar);
	}
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (HasWayToPost(uiWho))
		{
			mpcWorld->MeasureHomes(uiWho, &auiLongest);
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
bool CPersonHomes::HasWayToPost(uint16 uiWho) { return (mpcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(uiWho)->uiAge != CAG_Baby); }


//////////////////////////////////////////////////////////////////////////
//
// In minutes from where they live, of those who have a post or go to school.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonHomes::GetLongestWay(uint16 uiHousehold)
{
	uint16	uiWho;
	uint16	uiFar;
	uint16	uiLongest;

	uiLongest = 0;
	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		uiFar = HasWayToPost(uiWho) ? mpcWorld->GetWork()->GetWayToWork(uiWho, mpcWorld->GetPerson(uiWho)->uiPost) : (uint16)0;
		uiLongest = (uiFar > uiLongest) ? uiFar : uiLongest;
	}
	return uiLongest;
}


//////////////////////////////////////////////////////////////////////////
//
// Empty, with a bed for each of them and no more than that a week.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::IsToLet(uint16 uiDwelling, uint8 uiPeople, int32 iRentMost)
{
	SDwelling*	psDwelling;

	psDwelling = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling);
	return (psDwelling->uiHousehold == BEHAVIOUR_NONE) && (psDwelling->uiBeds >= uiPeople) && (psDwelling->iPrice == 0) && ((int32)psDwelling->uiRent <= iRentMost) && !mpcWorld->GetCouples()->IsPromised(uiDwelling);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDwelling* CPersonHomes::GetDwellingOf(uint16 uiWho) { return mpcWorld->GetHouseholds()->GetDwelling(mpcWorld->GetHouseholdOf(uiWho)->uiDwelling); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHomes::GetWeeksWages(uint16 uiWho) { return (mpcWorld->GetWork()->IsJob(uiWho) ? (int32)mpcWorld->GetWork()->Get(mpcWorld->GetPerson(uiWho)->uiPost)->uiWage * WORK_DAYS : (int32)0) + ((mpcWorld->GetCreature(uiWho)->uiAge == CAG_Old) ? PENSION : 0); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's theirs to have somebody else live in: whoever's there beside them is a child of theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::IsHeadOf(uint16 uiWho)
{
	return !mpcWorld->IsLetByBed(mpcWorld->GetHouseholdOf(uiWho)->uiDwelling) && (mpcWorld->GetHouseholdOf(uiWho)->uiPeople == mpcWorld->GetCouples()->CountMovers(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a child goes where a parent does: they're family, and nobody else who's grown there is.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::IsChildOf(uint16 uiChild, uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiOther;

	psTie = mpcWorld->GetTies()->Find(uiWho, uiChild);
	if ((mpcWorld->GetCreature(uiChild)->uiAge >= CAG_Grown) || (psTie == NULL) || (psTie->uiKind != CTI_Family) || (mpcWorld->GetPerson(uiChild)->uiHousehold != mpcWorld->GetPerson(uiWho)->uiHousehold))
	{
		return false;
	}
	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		psTie = mpcWorld->GetTies()->Find(uiOther, uiChild);
		if ((uiOther != uiWho) && (mpcWorld->GetCreature(uiOther)->uiAge >= CAG_Grown) && (psTie != NULL) && (psTie->uiKind == CTI_Family))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd take if they went: all of it if nobody's left who's grown, half of what they have with a partner, and an even part of
// what flatmates have between them.  What's owed goes the same way.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHomes::GetShare(uint16 uiWho) { return mpcWorld->GetHouseholdOf(uiWho)->iMoney / CountSharers(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHomes::CountSharers(uint16 uiWho)
{
	uint16	uiOther;
	int32	iGrown;

	iGrown = 0;
	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		iGrown += (mpcWorld->GetCreature(uiOther)->uiAge >= CAG_Grown) ? 1 : 0;
	}
	return mpcWorld->GetCouples()->LivesWithEx(uiWho) ? 2 : ((iGrown > 0) ? iGrown : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of one and into another, or into one of their own if nobody lives there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::ChangeHousehold(uint16 uiWho, uint16 uiDwelling, bool bChildren)
{
	SHousehold*	psFrom;
	uint16		uiFrom;
	uint16		uiTo;
	uint16		uiOther;
	uint16		uiNext;
	int32		iSharers;

	uiFrom = mpcWorld->GetPerson(uiWho)->uiHousehold;
	uiTo = mpcWorld->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold;
	uiTo = (uiTo == BEHAVIOUR_NONE) ? mpcWorld->GetHouseholds()->Open(uiDwelling, mpcWorld->GetNow()) : uiTo;
	mpcWorld->GetBelongings()->AddHolders(uiTo);
	psFrom = mpcWorld->GetHouseholds()->Get(uiFrom);
	iSharers = CountSharers(uiWho);
	for (uiOther = psFrom->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = uiNext)
	{
		uiNext = mpcWorld->GetHouseholds()->GetNext(uiOther);
		if ((uiOther != uiWho) && bChildren && IsChildOf(uiOther, uiWho))
		{
			Change(uiOther, uiTo);
		}
	}
	Change(uiWho, uiTo);

	if (psFrom->uiPeople == 0)
	{
		iSharers = 1;
		Sell(uiFrom);
	}
	mpcWorld->GetEstate()->HandOver(uiFrom, uiTo, iSharers);
	if (psFrom->uiPeople == 0)
	{
		mpcWorld->GetPrison()->ForgetLeftHome(uiFrom);
		mpcWorld->GetHouseholds()->Close(uiFrom);
	}
	else
	{
		mpcWorld->Settle(uiFrom);
		mpcWorld->ShutOut(uiWho, uiFrom);
	}
	mpcWorld->Settle(uiTo);
	BringBabies(uiTo);
	mpcWorld->LearnWays(uiTo);
	if (psFrom->uiPeople != 0)
	{
		mpcWorld->LearnWays(uiFrom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever moves has them along.  One that's at a nursery is fetched from there.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::BringBabies(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if ((mpcWorld->GetCreature(uiWho)->uiAge == CAG_Baby) && !mpcWorld->GetWork()->IsAtPost(uiWho))
		{
			mpcWorld->SetPlace(uiWho, mpcWorld->GetCreature(uiWho)->sHome);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::Change(uint16 uiWho, uint16 uiHousehold)
{
	mpcWorld->GetHouseholds()->Leave(mpcWorld->GetPerson(uiWho)->uiHousehold, uiWho, mpcWorld->GetNow());
	mpcWorld->GetHouseholds()->Join(uiHousehold, uiWho);
	mpcWorld->GetPerson(uiWho)->uiHousehold = uiHousehold;
	mpcWorld->GetCreature(uiWho)->uiHome = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiDwelling;
}


//////////////////////////////////////////////////////////////////////////
//
// Two who live together are family to each other's children, and those to each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::AddFamily(uint16 uiWho)
{
	uint16	uiOne;
	uint16	uiOther;

	for (uiOne = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOne != BEHAVIOUR_NONE; uiOne = mpcWorld->GetHouseholds()->GetNext(uiOne))
	{
		for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
		{
			if ((uiOne != uiOther) && (mpcWorld->GetTies()->Find(uiOne, uiOther) == NULL) && ((mpcWorld->GetCreature(uiOne)->uiAge < CAG_Grown) || (mpcWorld->GetCreature(uiOther)->uiAge < CAG_Grown)))
			{
				mpcWorld->GetTies()->Add(uiOne, uiOther, CTI_Family, (int8)mpcWorld->Random(5, 25), CTR_TimeTogether, mpcWorld->GetDay());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they owe a friend, the rent, what a car costs them, and whether they stay where they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::PassWeek(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	ERentWeek	eRent;
	int32		iBefore;
	uint16		uiWho;
	uint8		ui;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		return;
	}
	for (ui = 0; ui < PCH_Num; ui++)
	{
		if (IsMinutePast(mpcWorld->GetNow(), psHousehold->auiClaimed[ui]))
		{
			psHousehold->auiClaimed[ui] = mpcWorld->GetNow();		//The minutes' numbers go round in some weeks, and it'd be ahead of them.
		}
	}
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Old)
		{
			mpcWorld->GetHouseholds()->Earn(uiHousehold, PENSION);
			mpcWorld->MoneyMoved(uiHousehold, uiWho, PENSION, MW_City);
		}
	}
	mpcWorld->GetBelongings()->SellPledges(uiHousehold);
	Repay(uiHousehold);
	if ((psHousehold->iMoney < (int32)mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent) && (psHousehold->uiWeeksOwed != 0))
	{
		Borrow(uiHousehold);
	}
	iBefore = psHousehold->iMoney;
	eRent = mpcWorld->GetHouseholds()->PayRent(uiHousehold);
	mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Landlord);
	iBefore = psHousehold->iMoney;
	eRent = mpcWorld->GetHouseholds()->PayLoan(uiHousehold) ? eRent : RW_MustGo;
	mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Bank);
	iBefore = psHousehold->iMoney;
	mpcWorld->GetHouseholds()->SpendMost(uiHousehold, mpcWorld->GetCarCost(uiHousehold));
	mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, psHousehold->iMoney - iBefore, MW_Repairers);
	PayDebt(uiHousehold);
	mpcWorld->GetHurt()->PayCare(uiHousehold);
	if (eRent == RW_MustGo)
	{
		MoveOn(uiHousehold, false);
	}
	else if (eRent == RW_CanMoveUp)
	{
		MoveOn(uiHousehold, true);
	}
	else if (!MoveNearer(uiHousehold))
	{
		LiveWell(uiHousehold);
	}
	mpcWorld->GetCouples()->LetBed(uiHousehold);
	iBefore = GetFoodMoney(uiHousehold);		//After the rent, which would have had it.
	if (iBefore > 0)
	{
		mpcWorld->GetHouseholds()->Earn(uiHousehold, iBefore);
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iBefore, MW_City);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A week's rent, from the friend of one of them whose household can best spare
// it.  It's a tie from then on, one way and the other.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::Borrow(uint16 uiHousehold)
{
	SHousehold*		psHousehold;
	SHousehold*		psFriends;
	SCreatureTie*	psTie;
	uint16			uiRent;
	uint16			uiWho;
	uint8			uiTie;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiRent = mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpcWorld->GetTies()->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || (psTie->uiKind == PTI_Owes) || (psTie->uiKind == CTI_Partner) || (psTie->uiKind == CTI_Family) || (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == uiHousehold) || (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetTies()->GetFeeling(psTie->uiWho, uiWho) < TIE_LIKED))
			{
				continue;
			}
			psFriends = mpcWorld->GetHouseholdOf(psTie->uiWho);
			if ((psFriends->iMoney >= (int32)uiRent * 4) && mpcWorld->GetHouseholds()->Spend(mpcWorld->GetPerson(psTie->uiWho)->uiHousehold, uiRent))
			{
				mpcWorld->GetHouseholds()->Earn(uiHousehold, uiRent);
				mpcWorld->GetTies()->Add(psTie->uiWho, uiWho, PTI_IsOwed, mpcWorld->GetTies()->GetFeeling(psTie->uiWho, uiWho), PTR_Favour, mpcWorld->GetDay());
				psTie->uiKind = PTI_Owes;
				mpcWorld->GetTies()->Change(uiWho, psTie->uiWho, 10, PTR_Favour, mpcWorld->GetDay());
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What was borrowed was a week's rent, and is given back when they've two.
// A friend who isn't paid likes them less each week.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::Repay(uint16 uiHousehold)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiRent;
	uint16			uiWho;
	uint8			uiTie;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiRent = mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiRent;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpcWorld->GetTies()->Get(uiWho, uiTie);
			if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->uiKind != PTI_Owes) || (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE))		//They may be leaving the town.
			{
				continue;
			}
			if ((psHousehold->iMoney >= (int32)uiRent * 2) && mpcWorld->GetHouseholds()->Spend(uiHousehold, uiRent))
			{
				mpcWorld->GetHouseholds()->Earn(mpcWorld->GetPerson(psTie->uiWho)->uiHousehold, uiRent);
				psTie->uiKind = PTI_Friend;
				mpcWorld->GetTies()->Add(psTie->uiWho, uiWho, PTI_Friend, mpcWorld->GetTies()->GetFeeling(psTie->uiWho, uiWho), PTR_Favour, mpcWorld->GetDay());
				mpcWorld->GetTies()->Change(psTie->uiWho, uiWho, 10, PTR_Favour, mpcWorld->GetDay());
			}
			else
			{
				mpcWorld->GetTies()->Change(psTie->uiWho, uiWho, -8, PTR_Unpaid, mpcWorld->GetDay());
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up the ladder or down it, if there's a home for them there that nobody's about to move to.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::MoveOn(uint16 uiHousehold, bool bUp)
{
	uint16	uiDwelling;

	uiDwelling = mpcWorld->GetHouseholds()->FindOnLadder(uiHousehold, bUp);
	if ((uiDwelling != BEHAVIOUR_NONE) && !mpcWorld->GetCouples()->IsPromised(uiDwelling))
	{
		MoveTo(uiHousehold, uiDwelling);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much they have over what anybody would want put by.  0 or less for most.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHomes::GetPlenty(uint16 uiHousehold)
{
	return mpcWorld->GetHouseholds()->Get(uiHousehold)->iMoney - mpcWorld->GetHouseholds()->GetWeeksCost(uiHousehold) * PLENTY_RENTS - PLENTY_MONEY;
}


//////////////////////////////////////////////////////////////////////////
//
// Better food and clothes, and whatever else those with plenty buy, which nobody's seen going for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::LiveWell(uint16 uiHousehold)
{
	int32	iSpent;

	if (mpcWorld->IsTimeToBuyCar(uiHousehold) || IsSavingFor(uiHousehold))
	{
		return;		//They keep it for that.
	}
	iSpent = GetPlenty(uiHousehold) / PLENTY_PART;
	if ((iSpent > 0) && mpcWorld->GetHouseholds()->Spend(uiHousehold, iSpent))
	{
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iSpent, MW_Shops);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the town gives those who have next to nothing, for each of them that nobody pays: whoever has no work, and the children.
// Prisons feed their own.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHomes::GetFoodMoney(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;
	int32		iFood;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	if (psHousehold->iMoney >= (int32)psHousehold->uiPeople * FOOD_MONEY * FOOD_WEEKS)
	{
		return 0;
	}
	iFood = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		iFood += ((mpcWorld->GetCreature(uiWho)->uiAge == CAG_Old) || mpcWorld->GetWork()->IsJob(uiWho) || mpcWorld->GetPrison()->IsIn(uiWho)) ? 0 : FOOD_MONEY;
	}
	return iFood;
}


//////////////////////////////////////////////////////////////////////////
//
// The thrifty do, by whoever's first of them, if there's a better one than theirs to be had.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHomes::IsSavingFor(uint16 uiHousehold)
{
	uint16	uiFirst;

	uiFirst = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst;
	return (uiFirst != BEHAVIOUR_NONE) && (GetScaleSide(mpcWorld->GetPerson(uiFirst)->uiScales, PSC_Thrifty) == SS_First) && (mpcWorld->GetHouseholds()->FindOnLadder(uiHousehold, true) != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Half of what they have each week until it's paid, and a tenth more is owed for
// what isn't.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHomes::PayDebt(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPaid;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	if (psHousehold->uiDebt == 0)
	{
		return;
	}
	iPaid = (psHousehold->iMoney > 0) ? (psHousehold->iMoney >> 1) : 0;
	iPaid = (iPaid > (int32)psHousehold->uiDebt) ? (int32)psHousehold->uiDebt : iPaid;
	psHousehold->iMoney -= iPaid;
	mpcWorld->GetHouseholds()->FitCash(uiHousehold);
	psHousehold->uiDebt = (uint16)(psHousehold->uiDebt - (uint16)iPaid);
	mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Lender);
	if (psHousehold->uiDebt < DEBT_MOST - DEBT_MOST / 10)
	{
		psHousehold->uiDebt = (uint16)(psHousehold->uiDebt + psHousehold->uiDebt / 10);
	}
}

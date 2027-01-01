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
#include "PersonHouseholds.h"




//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetSmaller(int32 i1, int32 i2) { return (i1 < i2) ? i1 : i2; }


//////////////////////////////////////////////////////////////////////////
//
// All of them empty, free and for nobody until the town says.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Init(uint16 uiDwellings, uint16 uiWhos)
{
	SDwelling*	psDwelling;
	uint16		ui;

	PreInit();
	masHouseholds.Init();
	masDwellings.Init();
	masDwellings.GrowToAtLeastNumElements(uiDwellings);
	for (ui = 0; ui < uiDwellings; ui++)
	{
		psDwelling = masDwellings.Get(ui);
		psDwelling->uiHousehold = BEHAVIOUR_NONE;
		psDwelling->uiRent = 0;
		psDwelling->uiBeds = 0;
		psDwelling->uiRung = 0;
		psDwelling->uiPad = 0;
		psDwelling->iPrice = 0;
	}
	mauiNext.Init();
	mauiNext.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		SetNext(ui, BEHAVIOUR_NONE);
	}
	mauiPockets.Init();
	mauiPockets.AddNum(uiWhos);
	mauiPockets.Zero();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Class(void)
{
	U_Unknown(CArrayTemplate<SHousehold>, masHouseholds);
	U_Unknown(CArrayTemplate<SDwelling>, masDwellings);
	U_Unknown(CArrayTemplate<uint16>, mauiNext);
	U_Unknown(CArrayTemplate<uint16>, mauiPockets);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Free(void)
{
	mauiPockets.Kill();
	mauiNext.Kill();
	masDwellings.Kill();
	masHouseholds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(masHouseholds.Write(pcFile));
	ReturnOnFalse(masDwellings.Write(pcFile));
	ReturnOnFalse(mauiNext.Write(pcFile));
	return mauiPockets.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(masHouseholds.Read(pcFile));
	ReturnOnFalse(masDwellings.Read(pcFile));
	ReturnOnFalse(mauiNext.Read(pcFile));
	return mauiPockets.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::NumHouseholds(void) { return (uint16)masHouseholds.NumElements(); }
uint16 CHouseholds::NumDwellings(void) { return (uint16)masDwellings.NumElements(); }
SHousehold* CHouseholds::Get(uint16 uiHousehold) { return masHouseholds.Get(uiHousehold); }
SDwelling* CHouseholds::GetDwelling(uint16 uiDwelling) { return masDwellings.Get(uiDwelling); }
uint16 CHouseholds::GetNext(uint16 uiWho) { return *mauiNext.Get(uiWho); }
void CHouseholds::SetNext(uint16 uiWho, uint16 uiNext) { *mauiNext.Get(uiWho) = uiNext; }


//////////////////////////////////////////////////////////////////////////
//
// One of a household, the first being 0.  BEHAVIOUR_NONE if there aren't as many.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::GetMember(uint16 uiHousehold, uint8 uiMember)
{
	uint16	uiWho;

	for (uiWho = Get(uiHousehold)->uiFirst; (uiWho != BEHAVIOUR_NONE) && (uiMember > 0); uiMember--)
	{
		uiWho = GetNext(uiWho);
	}
	return uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// People uiFirst and on live in a home that nobody does yet, or somewhere else than in the town if uiDwelling is BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::Add(uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney)
{
	SHousehold*	psHousehold;
	uint8		ui;

	psHousehold = masHouseholds.Add();
	psHousehold->uiThings = ITEM_NONE;
	psHousehold->uiPledged = ITEM_NONE;
	StartHousehold(psHousehold, uiDwelling, uiFirst, uiPeople, iMoney);
	for (ui = 0; ui < uiPeople; ui++)
	{
		SetNext((uint16)(uiFirst + ui), (ui + 1 < uiPeople) ? (uint16)(uiFirst + ui + 1) : (uint16)BEHAVIOUR_NONE);
	}
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		GetDwelling(uiDwelling)->uiHousehold = (uint16)(NumHouseholds() - 1);
	}
	return (uint16)(NumHouseholds() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// All but the holders of what it owns, which are of its number.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::StartHousehold(SHousehold* psHousehold, uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney)
{
	uint8	ui;

	psHousehold->iMoney = iMoney;
	psHousehold->uiAtHome = (uint16)GetSmaller(iMoney / 2, HOME_CASH_FIRST);
	psHousehold->uiDwelling = uiDwelling;
	psHousehold->uiFirst = uiFirst;
	psHousehold->uiPeople = uiPeople;
	psHousehold->uiWeeksOwed = 0;
	psHousehold->uiMoves = 0;
	psHousehold->uiLooked = 0;
	psHousehold->uiDebt = 0;
	psHousehold->iLoan = 0;
	psHousehold->uiLoanWeek = 0;
	psHousehold->uiLoanMissed = 0;
	psHousehold->uiPad = 0;
	psHousehold->uiCareOwed = 0;
	psHousehold->uiPadCare = 0;
	for (ui = 0; ui < PCH_Num; ui++)
	{
		psHousehold->auiClaimed[ui] = 0;
		psHousehold->auiClaimer[ui] = uiFirst;
	}
	psHousehold->uiPledgedOn = 0;
	psHousehold->sLitter.Init(0, 0);
	psHousehold->uiLitter = 0;
	psHousehold->uiLarder = ITEM_NONE;
	psHousehold->uiBin = ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One with nobody in it yet, in a home where nobody lives.  It has the number of one that there isn't any more, if there is one.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::Open(uint16 uiDwelling, uint16 uiNow)
{
	uint16	uiHousehold;
	uint8	ui;

	for (uiHousehold = 0; (uiHousehold < NumHouseholds()) && ((Get(uiHousehold)->uiDwelling != BEHAVIOUR_NONE) || (Get(uiHousehold)->uiPeople != 0)); uiHousehold++)
	{
	}
	if (uiHousehold == NumHouseholds())
	{
		masHouseholds.Add();
		Get(uiHousehold)->uiThings = ITEM_NONE;
		Get(uiHousehold)->uiPledged = ITEM_NONE;
	}
	StartHousehold(Get(uiHousehold), uiDwelling, BEHAVIOUR_NONE, 0, 0);
	for (ui = 0; ui < PCH_Num; ui++)
	{
		Get(uiHousehold)->auiClaimed[ui] = uiNow;
	}
	GetDwelling(uiDwelling)->uiHousehold = uiHousehold;
	return uiHousehold;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody lives there then.  A household may have none.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::LeaveDwelling(uint16 uiHousehold)
{
	if (Get(uiHousehold)->uiDwelling != BEHAVIOUR_NONE)
	{
		GetDwelling(Get(uiHousehold)->uiDwelling)->uiHousehold = BEHAVIOUR_NONE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone has left it, and its home's to let.  The others keep their numbers.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Close(uint16 uiHousehold)
{
	LeaveDwelling(uiHousehold);
	StartHousehold(Get(uiHousehold), BEHAVIOUR_NONE, BEHAVIOUR_NONE, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// As the last of it.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Join(uint16 uiHousehold, uint16 uiWho)
{
	SHousehold*	psHousehold;

	psHousehold = Get(uiHousehold);
	if (psHousehold->uiPeople == 0)
	{
		psHousehold->uiFirst = uiWho;
	}
	else
	{
		SetNext(GetMember(uiHousehold, (uint8)(psHousehold->uiPeople - 1)), uiWho);
	}
	SetNext(uiWho, BEHAVIOUR_NONE);
	psHousehold->uiPeople++;
}


//////////////////////////////////////////////////////////////////////////
//
// What they had in hand is anybody's again.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Leave(uint16 uiHousehold, uint16 uiWho, uint16 uiNow)
{
	SHousehold*	psHousehold;
	uint16		uiBefore;
	uint8		ui;

	psHousehold = Get(uiHousehold);
	if (psHousehold->uiFirst == uiWho)
	{
		psHousehold->uiFirst = GetNext(uiWho);
	}
	else
	{
		for (uiBefore = psHousehold->uiFirst; GetNext(uiBefore) != uiWho; uiBefore = GetNext(uiBefore))
		{
		}
		SetNext(uiBefore, GetNext(uiWho));
	}
	SetNext(uiWho, BEHAVIOUR_NONE);
	psHousehold->uiPeople--;
	for (ui = 0; ui < PCH_Num; ui++)
	{
		if (psHousehold->auiClaimer[ui] == uiWho)
		{
			psHousehold->auiClaimer[ui] = psHousehold->uiFirst;
			psHousehold->auiClaimed[ui] = uiNow;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Into the bank.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Earn(uint16 uiHousehold, int32 iMoney)
{
	Get(uiHousehold)->iMoney += iMoney;
}


//////////////////////////////////////////////////////////////////////////
//
// By nobody in particular, such as the rent: out of the bank, and what isn't there out of what's at home or in their pockets.
// False if they haven't got it.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Spend(uint16 uiHousehold, int32 iMoney)
{
	if (Get(uiHousehold)->iMoney < (int32)iMoney)
	{
		return false;
	}
	Get(uiHousehold)->iMoney -= iMoney;
	FitCash(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As much of it as they have.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::SpendMost(uint16 uiHousehold, uint16 uiMoney) { Spend(uiHousehold, (uint16)GetSmaller((int32)uiMoney, Get(uiHousehold)->iMoney)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::GetPocket(uint16 uiWho) { return *mauiPockets.Get(uiWho); }
void CHouseholds::SetPocket(uint16 uiWho, uint16 uiCash) { *mauiPockets.Get(uiWho) = uiCash; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CHouseholds::GetInBank(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;
	int32		iCash;

	psHousehold = Get(uiHousehold);
	iCash = psHousehold->uiAtHome;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = GetNext(uiWho))
	{
		iCash += GetPocket(uiWho);
	}
	return psHousehold->iMoney - iCash;
}


//////////////////////////////////////////////////////////////////////////
//
// Such as a wage, into somebody's pocket.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::EarnCash(uint16 uiHousehold, uint16 uiWho, uint16 uiMoney)
{
	Get(uiHousehold)->iMoney += uiMoney;
	SetPocket(uiWho, (uint16)GetSmaller((int32)GetPocket(uiWho) + uiMoney, 0xffff));
}


//////////////////////////////////////////////////////////////////////////
//
// By one of them, with what's on them, then with what's at home if they're there, and otherwise by cheque.  False if they haven't
// got it.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Pay(uint16 uiHousehold, uint16 uiWho, uint16 uiMoney, bool bHome)
{
	SHousehold*	psHousehold;
	int32		iCash;

	psHousehold = Get(uiHousehold);
	if (psHousehold->iMoney < (int32)uiMoney)
	{
		return false;
	}
	iCash = GetSmaller((int32)GetPocket(uiWho), (int32)uiMoney);
	SetPocket(uiWho, (uint16)(GetPocket(uiWho) - iCash));
	if (bHome)
	{
		psHousehold->uiAtHome = (uint16)(psHousehold->uiAtHome - GetSmaller(psHousehold->uiAtHome, (int32)uiMoney - iCash));
	}
	psHousehold->iMoney -= uiMoney;
	FitCash(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's at home leaves what they don't need there, or takes some with them.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::PutBy(uint16 uiHousehold, uint16 uiWho)
{
	SHousehold*	psHousehold;
	int32		iPocket;
	int32		iMove;

	iPocket = GetPocket(uiWho);
	if ((iPocket >= POCKET_LEAST) && (iPocket <= POCKET_MOST))
	{
		return;
	}
	psHousehold = Get(uiHousehold);
	iMove = GetSmaller(POCKET_FILLED - iPocket, psHousehold->uiAtHome);		//Less than 0 when it's left there.
	psHousehold->uiAtHome = (uint16)GetSmaller((int32)psHousehold->uiAtHome - iMove, 0xffff);
	SetPocket(uiWho, (uint16)(iPocket + iMove));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's more cash than anybody should have at home, or next to none and some in the bank.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::IsTimeToBank(uint16 uiHousehold, uint16 uiWho)
{
	int32	iCash;

	iCash = (int32)Get(uiHousehold)->uiAtHome + GetPocket(uiWho);
	return (iCash > HOME_CASH_MOST) || ((iCash < HOME_CASH_LEAST) && (GetInBank(uiHousehold) >= HOME_CASH_FIRST));
}


//////////////////////////////////////////////////////////////////////////
//
// What's to go to the bank, by whoever takes it there.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::TakeCash(uint16 uiHousehold, uint16 uiWho)
{
	SHousehold*	psHousehold;
	int32		iTaken;

	psHousehold = Get(uiHousehold);
	iTaken = GetSmaller((int32)psHousehold->uiAtHome - HOME_CASH_FIRST, 0xffff - (int32)GetPocket(uiWho));
	if (iTaken > 0)
	{
		psHousehold->uiAtHome = (uint16)(psHousehold->uiAtHome - iTaken);
		SetPocket(uiWho, (uint16)(GetPocket(uiWho) + iTaken));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They pay in all but what they'd have on them, or with no more than that draw some out to take home.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Bank(uint16 uiHousehold, uint16 uiWho)
{
	int32	iWanted;

	iWanted = POCKET_FILLED;
	if (GetPocket(uiWho) <= POCKET_MOST)
	{
		iWanted = GetPocket(uiWho) + GetSmaller(GetInBank(uiHousehold), HOME_CASH_FIRST);
	}
	SetPocket(uiWho, (uint16)iWanted);
}


//////////////////////////////////////////////////////////////////////////
//
// How much was taken, of what somebody has on them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::Rob(uint16 uiHousehold, uint16 uiWho, uint16 uiMost)
{
	uint16	uiCash;

	uiCash = (GetPocket(uiWho) < uiMost) ? GetPocket(uiWho) : uiMost;
	SetPocket(uiWho, (uint16)(GetPocket(uiWho) - uiCash));
	Get(uiHousehold)->iMoney -= uiCash;
	return uiCash;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, of the cash that's kept at home.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::RobHome(uint16 uiHousehold, uint16 uiMost)
{
	SHousehold*	psHousehold;
	uint16		uiCash;

	psHousehold = Get(uiHousehold);
	uiCash = (psHousehold->uiAtHome < uiMost) ? psHousehold->uiAtHome : uiMost;
	psHousehold->uiAtHome = (uint16)(psHousehold->uiAtHome - uiCash);
	psHousehold->iMoney -= uiCash;
	return uiCash;
}


//////////////////////////////////////////////////////////////////////////
//
// Once what they have is less than their cash, what's at home goes first and then what's in their pockets.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::FitCash(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint16		uiWho;
	int32		iOver;
	int32		iCash;

	psHousehold = Get(uiHousehold);
	iOver = -GetInBank(uiHousehold);
	if (iOver <= 0)
	{
		return;
	}
	iCash = GetSmaller(psHousehold->uiAtHome, iOver);
	psHousehold->uiAtHome = (uint16)(psHousehold->uiAtHome - iCash);
	iOver -= iCash;
	for (uiWho = psHousehold->uiFirst; (uiWho != BEHAVIOUR_NONE) && (iOver > 0); uiWho = GetNext(uiWho))
	{
		iCash = GetSmaller((int32)GetPocket(uiWho), iOver);
		SetPocket(uiWho, (uint16)(GetPocket(uiWho) - iCash));
		iOver -= iCash;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A week's, and what's owed from before if there's enough for it.
//
//////////////////////////////////////////////////////////////////////////
ERentWeek CHouseholds::PayRent(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SDwelling*	psDwelling;
	uint16		uiUp;

	psHousehold = Get(uiHousehold);
	psDwelling = GetDwelling(psHousehold->uiDwelling);
	psHousehold->uiWeeksOwed++;
	while ((psHousehold->uiWeeksOwed > 0) && Spend(uiHousehold, psDwelling->uiRent))
	{
		psHousehold->uiWeeksOwed--;
	}
	if (psHousehold->uiWeeksOwed >= RENT_WEEKS_OWED)
	{
		return RW_MustGo;
	}
	if (psHousehold->uiWeeksOwed > 0)
	{
		return RW_Owed;
	}
	uiUp = FindOnLadder(uiHousehold, true);
	if ((uiUp != BEHAVIOUR_NONE) && (psHousehold->uiLoanMissed == 0) && (psHousehold->iMoney >= (int32)GetDwelling(uiUp)->uiRent * RENT_WEEKS_SAVED + GetDeposit(uiUp)))
	{
		return RW_CanMoveUp;
	}
	return RW_Paid;
}


//////////////////////////////////////////////////////////////////////////
//
// What they have to have to buy it, 0 for one that's let.
//
//////////////////////////////////////////////////////////////////////////
int32 CHouseholds::GetDeposit(uint16 uiDwelling) { return GetDwelling(uiDwelling)->iPrice / 100 * HOME_DEPOSIT; }


//////////////////////////////////////////////////////////////////////////
//
// Rent, or what it takes to keep their own home up and to pay for it.
//
//////////////////////////////////////////////////////////////////////////
int32 CHouseholds::GetWeeksCost(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iRent;

	psHousehold = Get(uiHousehold);
	iRent = (psHousehold->uiDwelling != BEHAVIOUR_NONE) ? (int32)GetDwelling(psHousehold->uiDwelling)->uiRent : 0;
	return iRent + ((psHousehold->iLoan > 0) ? psHousehold->uiLoanWeek : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Paid back over so many weeks from now.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::SetLoan(uint16 uiHousehold, int32 iLoan)
{
	SHousehold*	psHousehold;

	psHousehold = Get(uiHousehold);
	psHousehold->iLoan = iLoan;
	psHousehold->uiLoanWeek = (uint16)((iLoan + HOME_LOAN_WEEKS - 1) / HOME_LOAN_WEEKS);
	psHousehold->uiLoanMissed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A week's part of it, and one that they missed if they can.  False if they've missed so many that they have to go.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::PayLoan(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPart;

	psHousehold = Get(uiHousehold);
	if (psHousehold->iLoan <= 0)
	{
		return true;
	}
	psHousehold->uiLoanMissed++;
	iPart = GetSmaller(psHousehold->uiLoanWeek, psHousehold->iLoan);
	while ((psHousehold->uiLoanMissed > 0) && (iPart > 0) && Spend(uiHousehold, iPart))
	{
		psHousehold->uiLoanMissed--;
		psHousehold->iLoan -= iPart;
		iPart = GetSmaller(psHousehold->uiLoanWeek, psHousehold->iLoan);
	}
	psHousehold->uiLoanMissed = (psHousehold->iLoan == 0) ? (uint8)0 : psHousehold->uiLoanMissed;
	return psHousehold->uiLoanMissed < LOAN_WEEKS_MISSED;
}


//////////////////////////////////////////////////////////////////////////
//
// What they can pay of it at once and have enough left to live on for some weeks.
//
//////////////////////////////////////////////////////////////////////////
int32 CHouseholds::GetLoanToPayOff(uint16 uiHousehold)
{
	int32	iSpare;

	iSpare = Get(uiHousehold)->iMoney - GetWeeksCost(uiHousehold) * LOAN_WEEKS_KEPT;
	return (iSpare > 0) ? GetSmaller(Get(uiHousehold)->iLoan, iSpare) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty home of a rung with beds for so many, the first there is from uiFrom
// on of those with the fewest to spare, so that the bigger ones are left for
// those who need them.  One that's bought is only for those with iMoney
// enough for the deposit.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::FindDwelling(uint8 uiRung, uint8 uiPeople, uint16 uiFrom, int32 iMoney)
{
	SDwelling*	psDwelling;
	uint16		uiDwelling;
	uint16		uiBest;
	uint16		ui;

	uiDwelling = uiFrom;
	uiBest = BEHAVIOUR_NONE;
	for (ui = 0; ui < NumDwellings(); ui++)
	{
		uiDwelling = (uiDwelling >= NumDwellings()) ? (uint16)0 : uiDwelling;
		psDwelling = GetDwelling(uiDwelling);
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) && (psDwelling->uiRung == uiRung) && (psDwelling->uiBeds >= uiPeople) && (GetDeposit(uiDwelling) <= iMoney) && ((uiBest == BEHAVIOUR_NONE) || (psDwelling->uiBeds < GetDwelling(uiBest)->uiBeds)))
		{
			uiBest = uiDwelling;
			if (psDwelling->uiBeds == uiPeople)
			{
				break;
			}
		}
		uiDwelling++;
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The empty home on the nearest rung over theirs, or under it, that there's
// one on.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::FindOnLadder(uint16 uiHousehold, bool bUp)
{
	SHousehold*	psHousehold;
	uint16		uiFound;
	uint8		uiRung;

	psHousehold = Get(uiHousehold);
	uiRung = GetDwelling(psHousehold->uiDwelling)->uiRung;
	while (bUp ? (uiRung < HOME_RUNGS - 1) : (uiRung > 0))
	{
		uiRung = bUp ? (uint8)(uiRung + 1) : (uint8)(uiRung - 1);
		uiFound = FindDwelling(uiRung, psHousehold->uiPeople, psHousehold->uiDwelling, bUp ? psHousehold->iMoney : 0);		//Whoever has to go rents.
		if (uiFound != BEHAVIOUR_NONE)
		{
			return uiFound;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What they owed stays behind.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Move(uint16 uiHousehold, uint16 uiDwelling)
{
	SHousehold*	psHousehold;

	psHousehold = Get(uiHousehold);
	LeaveDwelling(uiHousehold);
	psHousehold->uiDwelling = uiDwelling;
	psHousehold->uiWeeksOwed = 0;
	psHousehold->uiMoves = (uint8)(psHousehold->uiMoves + 1);
	psHousehold->uiLitter = 0;
	GetDwelling(uiDwelling)->uiHousehold = uiHousehold;
}


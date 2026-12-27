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


#define LADDER_RUNGS	8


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
	}
	mauiNext.Init();
	mauiNext.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		SetNext(ui, BEHAVIOUR_NONE);
	}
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Free(void)
{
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
	return mauiNext.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(masHouseholds.Read(pcFile));
	ReturnOnFalse(masDwellings.Read(pcFile));
	return mauiNext.Read(pcFile);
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
// People uiFirst and on live in a home that nobody does yet.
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
	GetDwelling(uiDwelling)->uiHousehold = (uint16)(NumHouseholds() - 1);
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
	psHousehold->uiDwelling = uiDwelling;
	psHousehold->uiFirst = uiFirst;
	psHousehold->uiPeople = uiPeople;
	psHousehold->uiWeeksOwed = 0;
	psHousehold->uiMoves = 0;
	psHousehold->uiLooked = 0;
	psHousehold->uiDebt = 0;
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

	for (uiHousehold = 0; (uiHousehold < NumHouseholds()) && (Get(uiHousehold)->uiDwelling != BEHAVIOUR_NONE); uiHousehold++)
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
// Everyone has left it, and its home's to let.  The others keep their numbers.
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Close(uint16 uiHousehold)
{
	GetDwelling(Get(uiHousehold)->uiDwelling)->uiHousehold = BEHAVIOUR_NONE;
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
//
//////////////////////////////////////////////////////////////////////////
void CHouseholds::Earn(uint16 uiHousehold, uint16 uiMoney)
{
	Get(uiHousehold)->iMoney += uiMoney;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they haven't got it.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseholds::Spend(uint16 uiHousehold, uint16 uiMoney)
{
	if (Get(uiHousehold)->iMoney < (int32)uiMoney)
	{
		return false;
	}
	Get(uiHousehold)->iMoney -= uiMoney;
	return true;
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
	if ((uiUp != BEHAVIOUR_NONE) && (psHousehold->iMoney >= (int32)GetDwelling(uiUp)->uiRent * RENT_WEEKS_SAVED))
	{
		return RW_CanMoveUp;
	}
	return RW_Paid;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty home of a rung with beds for so many, the first there is from uiFrom
// on of those with the fewest to spare, so that the bigger ones are left for
// those who need them.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CHouseholds::FindDwelling(uint8 uiRung, uint8 uiPeople, uint16 uiFrom)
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
		if ((psDwelling->uiHousehold == BEHAVIOUR_NONE) && (psDwelling->uiRung == uiRung) && (psDwelling->uiBeds >= uiPeople) && ((uiBest == BEHAVIOUR_NONE) || (psDwelling->uiBeds < GetDwelling(uiBest)->uiBeds)))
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
	while (bUp ? (uiRung < LADDER_RUNGS) : (uiRung > 0))
	{
		uiRung = bUp ? (uint8)(uiRung + 1) : (uint8)(uiRung - 1);
		uiFound = FindDwelling(uiRung, psHousehold->uiPeople, psHousehold->uiDwelling);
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
	GetDwelling(psHousehold->uiDwelling)->uiHousehold = BEHAVIOUR_NONE;
	psHousehold->uiDwelling = uiDwelling;
	psHousehold->uiWeeksOwed = 0;
	psHousehold->uiMoves = (uint8)(psHousehold->uiMoves + 1);
	psHousehold->uiLitter = 0;
	GetDwelling(uiDwelling)->uiHousehold = uiHousehold;
}


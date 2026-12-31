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
// Things taken from homes while everybody's out, and from shops at night, with somebody else on the look-out.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonWorld.h"


#define DEFENDS				35			//Of 100 with the nerve for it who come home to a burglar, how many use what they have.
#define BURGLE_CASH_MOST	400
#define BURGLE_SMALL		3			//How many small things somebody takes at once,
#define BURGLE_LARGE		1			//and how many that need an arm.
#define BURGLE_AWAY			120			//Minutes until they're home with it.
#define TRACED				25			//Of 100, how often what's missing says who took it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonBurglaries::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonBurglaries::Kill(void)
{
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose home it is, or BEHAVIOUR_NONE if it isn't one, or nobody's by now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonBurglaries::GetBurgled(SCrime* psCrime)
{
	uint16	uiHousehold;

	if ((psCrime->uiKind != CRM_Burglary) || (psCrime->uiAgainst == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	uiHousehold = mpcWorld->GetPerson(psCrime->uiAgainst)->uiHousehold;
	return ((uiHousehold != BEHAVIOUR_NONE) && (mpcWorld->GetHouseholds()->Get(uiHousehold)->uiDwelling == psCrime->uiWhat)) ? uiHousehold : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody of a household who's at home and awake, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonBurglaries::FindAnyoneIn(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if ((mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Teen) && (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well) && !mpcWorld->IsAsleep(uiWho) && mpcWorld->IsHome(uiWho))
		{
			return uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Not even somebody who's asleep, or the young.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBurglaries::IsEverybodyOut(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (mpcWorld->IsHome(uiWho))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How they get in, by the town, an EWayIn.  WI_None if they can't.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonBurglaries::FindWayIn(SCrime*) { return WI_Open; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever hears a door being forced, by the town, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonBurglaries::FindWhoHears(SCrime*) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// What a town does about a door that somebody got in by.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBurglaries::MakeSafe(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// At the door.  False, and they leave it, if they can't get in or somebody's there after all.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBurglaries::OpenUp(SCrime* psCrime)
{
	uint16	uiHousehold;
	uint16	uiHears;

	uiHousehold = GetBurgled(psCrime);
	if ((uiHousehold != BEHAVIOUR_NONE) && !IsEverybodyOut(uiHousehold))
	{
		psCrime->uiState = CRS_Away;
		return false;
	}
	psCrime->uiHow = FindWayIn(psCrime);
	psCrime->uiState = (uint8)((psCrime->uiHow != WI_None) ? CRS_At : CRS_Away);
	if ((psCrime->uiHow == WI_None) || (psCrime->uiHow == WI_Forced))
	{
		uiHears = FindWhoHears(psCrime);
		if (uiHears != BEHAVIOUR_NONE)
		{
			mpcWorld->GetCases()->AddReport(psCrime->uiWho, psCrime->uiAgainst, CK_Burglary, uiHears);
		}
	}
	return psCrime->uiState == CRS_At;
}


//////////////////////////////////////////////////////////////////////////
//
// The dearest of what they can carry, and what cash there is.  Whoever lives there finds out when they come home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBurglaries::Ransack(SCrime* psCrime)
{
	uint32	uiHolder;
	uint16	uiHousehold;
	uint16	uiMoney;
	int32	iTaken;

	psCrime->uiState = CRS_Away;
	psCrime->uiUntil = (uint16)(mpcWorld->GetNow() + BURGLE_AWAY);
	uiHousehold = GetBurgled(psCrime);
	uiHolder = (uiHousehold != BEHAVIOUR_NONE) ? mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings : ((psCrime->uiAgainst == BEHAVIOUR_NONE) ? mpcWorld->GetBelongings()->FindShelfOf(psCrime->uiWhat) : ITEM_NONE);
	if (uiHolder == ITEM_NONE)
	{
		return false;
	}
	mpcWorld->GetCases()->TroubleAt(psCrime->sPlace, CK_Burglary);
	iTaken = TakeDearest(psCrime, uiHolder, TZ_Armful, BURGLE_LARGE) + TakeDearest(psCrime, uiHolder, TZ_Pocket, BURGLE_SMALL);
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		MakeSafe(psCrime->uiWhat, psCrime->uiHow);
		return iTaken > 0;
	}
	uiMoney = mpcWorld->GetHouseholds()->RobHome(uiHousehold, BURGLE_CASH_MOST);
	ShareLoot(psCrime, uiMoney);
	mpcWorld->GetBelongings()->Changed(uiHousehold);
	mpcWorld->GetCrimes()->AddRobbed(psCrime->uiAgainst, CRM_Burglary)->uiHow = psCrime->uiHow;
	return (iTaken > 0) || (uiMoney > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// So many of one size, by what they're worth.  How many there were that they could.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonBurglaries::TakeDearest(SCrime* psCrime, uint32 uiHolder, uint8 uiSize, int32 iMost)
{
	return TakeDearestOf(psCrime->uiWho, psCrime->uiAgainst, (psCrime->uiAgainst == BEHAVIOUR_NONE) ? psCrime->uiWhat : (uint16)BEHAVIOUR_NONE, uiHolder, uiSize, iMost);
}
int32 CPersonBurglaries::TakeDearestOf(uint16 uiBy, uint16 uiAgainst, uint16 uiShop, uint32 uiHolder, uint8 uiSize, int32 iMost)
{
	SThingTerms	sTerms;
	uint32		uiItem;
	uint32		uiBest;
	uint16		uiOwner;
	int32		iTaken;

	for (iTaken = 0; iTaken < iMost; iTaken++)
	{
		uiBest = ITEM_NONE;
		for (uiItem = mpcWorld->GetItems()->GetFirstHeld(uiHolder); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
		{
			if (mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && (sTerms.uiSize == uiSize) && !mpcWorld->GetBelongings()->IsBroken(uiItem) && ((uiBest == ITEM_NONE) || (mpcWorld->GetBelongings()->GetWorth(uiItem) > mpcWorld->GetBelongings()->GetWorth(uiBest))))
			{
				uiBest = uiItem;
			}
		}
		if (uiBest == ITEM_NONE)
		{
			return iTaken;
		}
		uiOwner = mpcWorld->GetItems()->GetOwner(uiBest);
		if (!mpcWorld->GetItems()->PickUp(uiBest, uiBy))
		{
			return iTaken;
		}
		mpcWorld->GetStealing()->Add(uiBest, uiBy, (uiOwner != ITEM_NO_OWNER) ? uiOwner : uiAgainst, uiShop);
	}
	return iTaken;
}


//////////////////////////////////////////////////////////////////////////
//
// Half of it's for whoever looked out for them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBurglaries::ShareLoot(SCrime* psCrime, uint16 uiMoney)
{
	uint16	uiTheirs;

	uiTheirs = (uint16)(((psCrime->uiWith != BEHAVIOUR_NONE) && (mpcWorld->GetPerson(psCrime->uiWith)->uiHousehold != BEHAVIOUR_NONE)) ? uiMoney / 2 : 0);
	if (uiTheirs > 0)
	{
		mpcWorld->EarnCash(psCrime->uiWith, uiTheirs, MW_Person);
		mpcWorld->GetCrimes()->ShareWithGang(psCrime->uiWith, uiTheirs);
	}
	if (uiMoney > uiTheirs)
	{
		mpcWorld->EarnCash(psCrime->uiWho, (uint16)(uiMoney - uiTheirs), MW_Person);
		mpcWorld->GetCrimes()->ShareWithGang(psCrime->uiWho, (uint16)(uiMoney - uiTheirs));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's come home while they're in there.  They run for it, and nobody has seen who it was if
// there's somebody on the look-out.  False if nobody has come.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBurglaries::IsWalkedInOn(SCrime* psCrime)
{
	uint16	uiHousehold;
	uint16	uiSees;
	uint16	uiWho;

	uiHousehold = (psCrime->uiState == CRS_At) ? GetBurgled(psCrime) : (uint16)BEHAVIOUR_NONE;
	uiSees = (uiHousehold != BEHAVIOUR_NONE) ? FindAnyoneIn(uiHousehold) : (uint16)BEHAVIOUR_NONE;
	if (uiSees == BEHAVIOUR_NONE)
	{
		return false;
	}
	psCrime->uiState = CRS_Away;
	if (!IsLookingOut(psCrime))
	{
		mpcWorld->GetCases()->Add(psCrime->uiWho, uiSees, CK_Burglary, true);
	}
	uiWho = psCrime->uiWho;
	if ((mpcWorld->GetWeapons()->Get(uiSees) > mpcWorld->GetWeapons()->Get(uiWho)) && mpcWorld->HasNerve(uiSees) && (mpcWorld->Random(0, 99) < DEFENDS))
	{
		mpcWorld->GetWeapons()->TakeAim(uiSees, uiWho);
		if (mpcWorld->GetWeapons()->Use(uiSees, uiWho))
		{
			return true;
		}
	}
	mpcWorld->RunFrom(uiWho, uiSees);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's there for it, and not still on the way.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonBurglaries::IsLookingOut(SCrime* psCrime)
{
	return (psCrime->uiWith != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(psCrime->uiWith)->sWant.uiTask == PTA_LookOut) && (mpcWorld->GetSteps()->Get(psCrime->uiWith)->uiStep > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute, until one of them's come home to it.  Everybody grown who lives there feels unsafe from then on, and the door has another
// code.  Now and then what's missing says who it was.
//
//////////////////////////////////////////////////////////////////////////
void CPersonBurglaries::Pass(void)
{
	SRobbed*	psRobbed;
	uint16		uiHousehold;
	uint16		uiFinds;
	uint16		uiWho;
	uint16		uiHow;
	uint16		uiBy;
	size		ui;

	for (ui = mpcWorld->GetCrimes()->NumRobbed(); ui > 0; ui--)
	{
		psRobbed = mpcWorld->GetCrimes()->GetRobbed(ui - 1);
		uiHousehold = psRobbed->uiHousehold;
		uiHow = psRobbed->uiHow;
		if ((uiHow == WI_None) || (uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetPerson(psRobbed->uiWho)->uiHousehold != uiHousehold))
		{
			continue;
		}
		uiFinds = FindAnyoneIn(uiHousehold);
		if (uiFinds == BEHAVIOUR_NONE)
		{
			continue;
		}
		psRobbed->uiHow = WI_None;
		uiBy = mpcWorld->GetStealing()->FindWhoStoleFrom(uiHousehold, psRobbed->uiDay);
		for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
		{
			if ((mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Grown) && !mpcWorld->GetCrimes()->IsRobbedLately(uiWho))
			{
				mpcWorld->GetCrimes()->AddRobbed(uiWho, CRM_Burglary);
			}
		}
		MakeSafe(mpcWorld->GetHouseholds()->Get(uiHousehold)->uiDwelling, uiHow);
		if ((uiBy != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(uiBy)->uiLife == CLF_Well) && (mpcWorld->Random(0, 99) < TRACED))
		{
			mpcWorld->GetCases()->AddReport(uiBy, uiFinds, CK_Burglary, uiFinds);
		}
	}
}

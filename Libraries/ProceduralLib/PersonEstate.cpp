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


#define BODY_MOST			(12 * 60)	//How long the dead lie there, if nobody can fetch them.
#define THROWN_OUT_MOST		3		//Of what somebody had whom nobody has it from, that's put out in the street.  The rest is sold.
#define LEAVING_MOST		(6 * 60)	//Minutes that somebody who leaves the city has to get to the station.
#define SOLD_FOR_PART		4		//One part in so many of what it was worth.


//////////////////////////////////////////////////////////////////////////
//
// How many have died so far, and each of them, the first first.
//
//////////////////////////////////////////////////////////////////////////
size CPersonWorld::NumDead(void) const { return masDead.NumElements(); }
SDead* CPersonWorld::GetDead(size uiDead) { return masDead.Get(uiDead); }


//////////////////////////////////////////////////////////////////////////
//
// The last who had that number and died, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SDead* CPersonWorld::FindDead(uint16 uiWho)
{
	size	ui;

	for (ui = masDead.NumElements(); ui > 0; ui--)
	{
		if (masDead.Get(ui - 1)->uiWho == uiWho)
		{
			return masDead.Get(ui - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// They lie there until they're fetched.  What was theirs is somebody else's from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Die(SHurt* psHurt)
{
	SDead	sDead;
	uint32	uiKeepsake;
	uint16	uiHeir;
	uint16	uiWho;

	uiWho = psHurt->uiWho;
	memset(&sDead, 0, sizeof(SDead));
	psHurt->uiState = HS_Dead;
	psHurt->uiHelper = BEHAVIOUR_NONE;
	psHurt->uiCaller = BEHAVIOUR_NONE;
	psHurt->uiUntil = (uint16)(muiNow + BODY_MOST);
	sDead.uiWho = uiWho;
	sDead.uiDay = muiDay;
	sDead.uiYears = (uint8)(((uint32)GetCreature(uiWho)->uiBorn + muiDay) / 365);
	sDead.uiAge = GetCreature(uiWho)->uiAge;
	sDead.uiBy = psHurt->uiBy;
	sDead.uiFlowers = DEAD_NO_FLOWERS;
	sDead.sPlace = GetPlace(uiWho);
	NameDead(uiWho, &sDead);
	masDead.Add(&sDead);
	GetCreature(uiWho)->uiLife = CLF_Dead;
	GetFeuds()->OweFor(uiWho);
	DiedOfIt(uiWho);
	GetGrief()->GrieveFor(uiWho);
	uiKeepsake = GetGrief()->FindKeepsake(uiWho);
	uiHeir = FindHeir(uiWho);
	LeaveAll(uiWho);
	GetGrief()->Keep(uiKeepsake, uiHeir);
	KeepTo(uiWho, PTA_BeDead);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's about them any more: their work, whom they were with, where they were to live and what the police wanted of them.  They're of no
// household from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LeaveAll(uint16 uiWho)
{
	SCouple*	psCouple;
	size		ui;

	HasLeft(uiWho, FindHeir(uiWho));
	LosePost(uiWho);
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		SettleDebts(mpTies->Get(uiWho, (uint8)ui), uiWho);
	}
	psCouple = FindCouple(uiWho);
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
	for (ui = masCases.NumElements(); ui > 0; ui--)
	{
		ForgetInCase(ui - 1, uiWho);
	}
	ForgetCrimes(uiWho);
	GetPrison()->Forget(uiWho);
	LeaveBehind(uiWho);
	GetGangs()->Leave(uiWho);
	GetInquiries()->Forget(uiWho);
	ForgetJobs(uiWho);
	ForgetTies(uiWho);
	GetGrief()->Forget(uiWho, false);
}


//////////////////////////////////////////////////////////////////////////
//
// They feel nothing for anybody any more.  Whoever they were with isn't anybody's partner, and doesn't forget it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ForgetTies(uint16 uiWho)
{
	SCreatureTie*	psBack;
	uint16			uiPartner;
	uint8			ui;

	uiPartner = GetPartner(uiWho);
	psBack = (uiPartner != BEHAVIOUR_NONE) ? mpTies->Find(uiPartner, uiWho) : NULL;
	if (psBack != NULL)
	{
		psBack->uiKind = PTI_Died;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		mpTies->Get(uiWho, ui)->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What friends owed each other isn't owed any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SettleDebts(SCreatureTie* psTie, uint16 uiWho)
{
	SCreatureTie*	psBack;

	psBack = (psTie->uiWho != BEHAVIOUR_NONE) ? mpTies->Find(psTie->uiWho, uiWho) : NULL;
	if ((psBack != NULL) && ((psBack->uiKind == PTI_Owes) || (psBack->uiKind == PTI_IsOwed)))
	{
		psBack->uiKind = PTI_Friend;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they did is over, and so is what only they saw.  If they were the officer, another's looked for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ForgetInCase(size uiCase, uint16 uiWho)
{
	SCase*	psCase;

	psCase = masCases.Get(uiCase);
	if ((psCase->uiWho == uiWho) || ((psCase->uiTells == uiWho) && (psCase->uiState == CS_Seen)))
	{
		masCases.RemoveAt(uiCase);
		return;
	}
	psCase->uiEnforcer = (psCase->uiEnforcer == uiWho) ? (uint16)BEHAVIOUR_NONE : psCase->uiEnforcer;
	psCase->uiAgainst = (psCase->uiAgainst == uiWho) ? (uint16)BEHAVIOUR_NONE : psCase->uiAgainst;
	if (psCase->uiOfficer == uiWho)
	{
		psCase->uiOfficer = BEHAVIOUR_NONE;
		psCase->uiState = (uint8)((psCase->uiState == CS_Sent) ? CS_Told : psCase->uiState);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who has what was theirs alone: their partner, or else whoever's grown and lives with them and is family, or else family elsewhere, those they
// were closest to first.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindHeir(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiBest;
	int16			iScore;
	int16			iBest;
	uint8			ui;

	uiBest = BEHAVIOUR_NONE;
	iBest = INT16_MIN;
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || ((psTie->uiKind != CTI_Family) && (psTie->uiKind != CTI_Partner)) || (GetCreature(psTie->uiWho)->uiLife > CLF_Hurt) || (GetCreature(psTie->uiWho)->uiAge < CAG_Grown) || (GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE))
		{
			continue;
		}
		iScore = (int16)(psTie->iFeeling + ((psTie->uiKind == CTI_Partner) ? 4 * TIE_MOST : 0) + ((GetPerson(psTie->uiWho)->uiHousehold == GetPerson(uiWho)->uiHousehold) ? 2 * TIE_MOST : 0));
		if (iScore > iBest)
		{
			iBest = iScore;
			uiBest = psTie->uiWho;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that one household has is the other's, or one part in so many of it: money, what's owed and things.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HandOver(uint16 uiFrom, uint16 uiTo, int32 iSharers)
{
	SHousehold*	psFrom;
	SHousehold*	psTo;
	uint16		uiDebt;
	uint16		uiAtHome;
	uint16		uiCare;
	int32		iMoney;

	psFrom = mpHouseholds->Get(uiFrom);
	psTo = mpHouseholds->Get(uiTo);
	iMoney = psFrom->iMoney / iSharers;
	uiDebt = (uint16)(psFrom->uiDebt / iSharers);
	uiCare = (uint16)(psFrom->uiCareOwed / iSharers);
	uiAtHome = (uint16)(psFrom->uiAtHome / iSharers);
	psFrom->iMoney -= iMoney;
	psTo->iMoney += iMoney;
	psFrom->uiAtHome = (uint16)(psFrom->uiAtHome - uiAtHome);
	psTo->uiAtHome = (uint16)(psTo->uiAtHome + uiAtHome);
	mpHouseholds->FitCash(uiFrom);
	mpHouseholds->FitCash(uiTo);
	psFrom->uiDebt = (uint16)(psFrom->uiDebt - uiDebt);
	psTo->uiDebt = (uint16)(psTo->uiDebt + uiDebt);
	psFrom->uiCareOwed = (uint16)(psFrom->uiCareOwed - uiCare);
	psTo->uiCareOwed = (uint16)(psTo->uiCareOwed + uiCare);
	ShareThings(uiFrom, uiTo, iSharers);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they lived with has it all.  Whoever was alone leaves it to family elsewhere, or else it's sold for the city.  Children who are left
// with nobody grown go to somebody.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::LeaveBehind(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint16		uiHousehold;
	uint16		uiHeir;
	uint16		uiOther;
	bool		bGrown;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	psHousehold = mpHouseholds->Get(uiHousehold);
	uiHeir = FindHeir(uiWho);
	PutAwayCarried(uiWho);
	mpHouseholds->SetPocket(uiWho, 0);		//It's at home, with the rest.
	mpHouseholds->Leave(uiHousehold, uiWho, muiNow);
	GetPerson(uiWho)->uiHousehold = BEHAVIOUR_NONE;
	GiveTheirs(uiHousehold, uiWho, uiHeir);
	bGrown = false;
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		bGrown = bGrown || (GetCreature(uiOther)->uiAge >= CAG_Grown);
	}
	if (bGrown)
	{
		mpHouseholds->FitCash(uiHousehold);
		Settle(uiHousehold);
		LearnWays(uiHousehold);
		return;
	}
	if (psHousehold->uiPeople != 0)
	{
		FindGuardian(uiHousehold, uiWho);
		return;
	}
	EndHousehold(uiHousehold, (uiHeir != BEHAVIOUR_NONE) ? GetPerson(uiHeir)->uiHousehold : (uint16)BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Anything of worth that they had on them is with the rest of what's at home.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PutAwayCarried(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiNext;

	for (uiItem = mpItems->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		if ((mpItems->GetKind(uiItem) != PIT_Valuable) || !mpItems->PutIn(uiItem, GetHouseholdOf(uiWho)->uiThings))
		{
			mpItems->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was theirs alone is their heir's, wherever that one lives, and what's lent to or by them is settled as it is when anybody has something
// for good.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GiveTheirs(uint16 uiHousehold, uint16 uiWho, uint16 uiHeir)
{
	SLentThing*	psLent;
	uint32		uiItem;
	uint32		uiNext;
	uint32		uiHolder;
	size		ui;

	uiHolder = mpHouseholds->Get(uiHousehold)->uiThings;
	for (uiItem = (uiHolder != ITEM_NONE) ? mpItems->GetFirstHeld(uiHolder) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		psLent = GetLending()->Find(uiItem);
		if ((psLent != NULL) && (psLent->uiFrom == uiWho) && (psLent->uiKind != LEN_Given) && HasHome(mpItems->GetOwner(uiItem)))
		{
			mpItems->PutIn(uiItem, GetHouseholdOf(mpItems->GetOwner(uiItem))->uiThings);	//Whoever it's for has it now.
		}
		else if ((mpItems->GetOwner(uiItem) == uiWho) && (uiHeir != BEHAVIOUR_NONE) && (GetPerson(uiHeir)->uiHousehold != uiHousehold))
		{
			AddThingHolders(GetPerson(uiHeir)->uiHousehold);
			mpItems->PutIn(uiItem, GetHouseholdOf(uiHeir)->uiThings);
		}
	}
	for (uiItem = 0; uiItem < mpItems->GetItemsEnd(); uiItem++)
	{
		if (mpItems->IsItem(uiItem) && (mpItems->GetKind(uiItem) == PIT_Valuable) && (mpItems->GetOwner(uiItem) == uiWho))
		{
			mpItems->SetOwner(uiItem, uiHeir);		//Wherever else it is: pawned, lost, stolen or lent.
		}
	}
	GetLending()->ForgetFrom(uiWho);
	for (ui = 0; ui < masLost.NumElements(); ui++)
	{
		masLost.Get(ui)->uiFinder = (masLost.Get(ui)->uiFinder == uiWho) ? (uint16)BEHAVIOUR_NONE : masLost.Get(ui)->uiFinder;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The home's empty, and is sold if it was theirs.  uiInto has the rest, or for BEHAVIOUR_NONE the city does, once a few things have been put
// out for whoever wants them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::EndHousehold(uint16 uiHousehold, uint16 uiInto)
{
	SHousehold*	psHousehold;
	SPlace		sOut;
	uint32		uiItem;
	uint32		uiNext;
	int32		iSold;
	uint8		uiOut;
	bool		bOut;

	psHousehold = mpHouseholds->Get(uiHousehold);
	SellHome(uiHousehold);
	GetPrison()->ForgetLeftHome(uiHousehold);
	if (uiInto != BEHAVIOUR_NONE)
	{
		AddThingHolders(uiInto);
		HandOver(uiHousehold, uiInto, 1);
		mpHouseholds->Close(uiHousehold);
		return;
	}
	iSold = 0;
	uiOut = 0;
	bOut = FindOutside(psHousehold->uiDwelling, &sOut);
	for (uiItem = (psHousehold->uiThings != ITEM_NONE) ? mpItems->GetFirstHeld(psHousehold->uiThings) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		if (bOut && (uiOut < THROWN_OUT_MOST) && !IsBroken(uiItem) && mpItems->PutDown(uiItem, sOut))
		{
			mpItems->SetOwner(uiItem, ITEM_NO_OWNER);
			AddLost(uiItem);
			uiOut++;
			continue;
		}
		iSold += GetWorth(uiItem) / SOLD_FOR_PART;
		mpItems->Remove(uiItem);
	}
	for (uiItem = (psHousehold->uiPledged != ITEM_NONE) ? mpItems->GetFirstHeld(psHousehold->uiPledged) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpItems->GetNext(uiItem);
		mpItems->Remove(uiItem);		//The pawn shop sells it.
	}
	if (iSold > 0)
	{
		mpHouseholds->Earn(uiHousehold, iSold);
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iSold, MW_Shops);
	}
	if (psHousehold->iMoney != 0)
	{
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -psHousehold->iMoney, MW_City);
	}
	ThingsChanged(uiHousehold);
	HouseholdEmptied(uiHousehold, BEHAVIOUR_NONE);
	mpHouseholds->Close(uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Where something from a home would be put out, in the street.  False where there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindOutside(uint16, SPlace*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Of the grown whom the children who are left know, or whom whoever's died or gone to prison was family to, the one they're closest to
// between them.  With a bed for each if there's any such, or else without.  BEHAVIOUR_NONE if they've nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindClosest(uint16 uiHousehold, uint16 uiDead)
{
	SCreatureTie*	psTie;
	uint16			uiChild;
	uint16			uiOther;
	uint16			uiBest;
	int16			iScore;
	int16			iBest;
	uint8			ui;

	uiBest = FindHeir(uiDead);
	if ((uiBest != BEHAVIOUR_NONE) && (GetPrison()->IsIn(uiBest) || (GetPerson(uiBest)->uiHousehold == uiHousehold)))
	{
		uiBest = BEHAVIOUR_NONE;
	}
	iBest = (uiBest != BEHAVIOUR_NONE) ? GetClosenessTo(uiHousehold, uiBest) : (int16)0;
	for (uiChild = mpHouseholds->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		for (ui = 0; ui < TIES_EACH; ui++)
		{
			psTie = mpTies->Get(uiChild, ui);
			uiOther = psTie->uiWho;
			if ((uiOther == BEHAVIOUR_NONE) || (GetCreature(uiOther)->uiLife != CLF_Well) || (GetCreature(uiOther)->uiAge < CAG_Grown) || (GetPerson(uiOther)->uiHousehold == BEHAVIOUR_NONE) || (GetPerson(uiOther)->uiHousehold == uiHousehold) || GetPrison()->IsIn(uiOther))
			{
				continue;
			}
			iScore = GetClosenessTo(uiHousehold, uiOther);
			if (iScore > iBest)
			{
				iBest = iScore;
				uiBest = uiOther;
			}
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// What all of them together feel for somebody, and more if there's a bed for each of them there.
//
//////////////////////////////////////////////////////////////////////////
int16 CPersonWorld::GetClosenessTo(uint16 uiHousehold, uint16 uiWho)
{
	SHousehold*	psThere;
	uint16		uiChild;
	int16		iScore;

	psThere = GetHouseholdOf(uiWho);
	iScore = (int16)((psThere->uiPeople + mpHouseholds->Get(uiHousehold)->uiPeople <= mpHouseholds->GetDwelling(psThere->uiDwelling)->uiBeds) ? 2 * TIE_MOST : 0);
	for (uiChild = mpHouseholds->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpHouseholds->GetNext(uiChild))
	{
		iScore = (int16)(iScore + mpTies->GetFeeling(uiChild, uiWho));
	}
	return iScore;
}


//////////////////////////////////////////////////////////////////////////
//
// The children all go to the same one, brothers and sisters together, and are family there.  With nobody to go to they leave the city.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindGuardian(uint16 uiHousehold, uint16 uiDead)
{
	uint16	uiGuardian;
	uint16	uiTo;
	uint16	uiChild;
	uint16	uiNext;

	uiGuardian = FindClosest(uiHousehold, uiDead);
	if (uiGuardian == BEHAVIOUR_NONE)
	{
		SendAway(uiHousehold);
		return;
	}
	uiTo = GetPerson(uiGuardian)->uiHousehold;
	for (uiChild = mpHouseholds->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = uiNext)
	{
		uiNext = mpHouseholds->GetNext(uiChild);
		ForgetMove(uiChild);
		mpHouseholds->SetPocket(uiChild, 0);
		ChangeHome(uiChild, uiTo);
	}
	EndHousehold(uiHousehold, uiTo);
	AddFamily(uiGuardian);
	Settle(uiTo);
	BringBabies(uiTo);
	LearnWays(uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// By train, each with a bag.  Babies are taken along by whoever sees them off.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SendAway(uint16 uiHousehold)
{
	uint16	uiChild;
	uint16	uiNext;

	for (uiChild = mpHouseholds->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = uiNext)
	{
		uiNext = mpHouseholds->GetNext(uiChild);
		GoForGood(uiChild);
	}
	EndHousehold(uiHousehold, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// They're of no household any more, and on their way out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GoForGood(uint16 uiWho)
{
	if (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		HasLeft(uiWho, BEHAVIOUR_NONE);
		LosePost(uiWho);
		ForgetMove(uiWho);
		mpHouseholds->SetPocket(uiWho, 0);
		mpHouseholds->Leave(GetPerson(uiWho)->uiHousehold, uiWho, muiNow);
		GetPerson(uiWho)->uiHousehold = BEHAVIOUR_NONE;
	}
	if (GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return;		//They're in a hospital, and go once they're up again.
	}
	GetHurt()->Add(uiWho, HS_Leaving, HB_Leaves, LEAVING_MOST);
	GetCreature(uiWho)->uiLife = CLF_Leaving;
	DropAll(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to pass on of whoever dies or leaves, before it's done here.  uiHeir may be BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HasLeft(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// The same, for what they were called, which is written on the wall.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::NameDead(uint16, SDead*) {}

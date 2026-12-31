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
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
	masDead.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::Kill(void)
{
	masDead.Kill();
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonEstate::Write(CFileWriter* pcFile) { return masDead.Write(pcFile); }
bool CPersonEstate::Read(CFileReader* pcFile) { return masDead.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// How many have died so far, and each of them, the first first.
//
//////////////////////////////////////////////////////////////////////////
size CPersonEstate::NumDead(void) const { return masDead.NumElements(); }
SDead* CPersonEstate::GetDead(size uiDead) { return masDead.Get(uiDead); }


//////////////////////////////////////////////////////////////////////////
//
// The last who had that number and died, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SDead* CPersonEstate::FindDead(uint16 uiWho)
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
void CPersonEstate::Die(SHurt* psHurt)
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
	psHurt->uiUntil = (uint16)(mpcWorld->GetNow() + BODY_MOST);
	sDead.uiWho = uiWho;
	sDead.uiDay = mpcWorld->GetDay();
	sDead.uiYears = (uint8)(((uint32)mpcWorld->GetCreature(uiWho)->uiBorn + mpcWorld->GetDay()) / 365);
	sDead.uiAge = mpcWorld->GetCreature(uiWho)->uiAge;
	sDead.uiBy = psHurt->uiBy;
	sDead.uiFlowers = DEAD_NO_FLOWERS;
	sDead.sPlace = mpcWorld->GetPlace(uiWho);
	NameDead(uiWho, &sDead);
	masDead.Add(&sDead);
	mpcWorld->GetCreature(uiWho)->uiLife = CLF_Dead;
	mpcWorld->GetFeuds()->OweFor(uiWho);
	mpcWorld->GetCases()->DiedOfIt(uiWho);
	mpcWorld->GetGrief()->GrieveFor(uiWho);
	uiKeepsake = mpcWorld->GetGrief()->FindKeepsake(uiWho);
	uiHeir = FindHeir(uiWho);
	LeaveAll(uiWho);
	mpcWorld->GetGrief()->Keep(uiKeepsake, uiHeir);
	mpcWorld->KeepTo(uiWho, PTA_BeDead);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's about them any more: their work, whom they were with, where they were to live and what the police wanted of them.  They're of no
// household from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::LeaveAll(uint16 uiWho)
{
	size	ui;

	HasLeft(uiWho, FindHeir(uiWho));
	mpcWorld->GetWork()->Lose(uiWho);
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		SettleDebts(mpcWorld->GetTies()->Get(uiWho, (uint8)ui), uiWho);
	}
	mpcWorld->GetCouples()->Forget(uiWho);
	mpcWorld->GetCases()->Forget(uiWho);
	mpcWorld->GetCrimes()->Forget(uiWho);
	mpcWorld->GetPrison()->Forget(uiWho);
	LeaveBehind(uiWho);
	mpcWorld->GetGangs()->Leave(uiWho);
	mpcWorld->GetInquiries()->Forget(uiWho);
	mpcWorld->GetJobs()->Forget(uiWho);
	ForgetTies(uiWho);
	mpcWorld->GetGrief()->Forget(uiWho, false);
}


//////////////////////////////////////////////////////////////////////////
//
// They feel nothing for anybody any more.  Whoever they were with isn't anybody's partner, and doesn't forget it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::ForgetTies(uint16 uiWho)
{
	SCreatureTie*	psBack;
	uint16			uiPartner;
	uint8			ui;

	uiPartner = mpcWorld->GetCouples()->GetPartner(uiWho);
	psBack = (uiPartner != BEHAVIOUR_NONE) ? mpcWorld->GetTies()->Find(uiPartner, uiWho) : NULL;
	if (psBack != NULL)
	{
		psBack->uiKind = PTI_Died;
	}
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		mpcWorld->GetTies()->Get(uiWho, ui)->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What friends owed each other isn't owed any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::SettleDebts(SCreatureTie* psTie, uint16 uiWho)
{
	SCreatureTie*	psBack;

	psBack = (psTie->uiWho != BEHAVIOUR_NONE) ? mpcWorld->GetTies()->Find(psTie->uiWho, uiWho) : NULL;
	if ((psBack != NULL) && ((psBack->uiKind == PTI_Owes) || (psBack->uiKind == PTI_IsOwed)))
	{
		psBack->uiKind = PTI_Friend;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who has what was theirs alone: their partner, or else whoever's grown and lives with them and is family, or else family elsewhere, those they
// were closest to first.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonEstate::FindHeir(uint16 uiWho)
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
		psTie = mpcWorld->GetTies()->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || ((psTie->uiKind != CTI_Family) && (psTie->uiKind != CTI_Partner)) || (mpcWorld->GetCreature(psTie->uiWho)->uiLife > CLF_Hurt) || (mpcWorld->GetCreature(psTie->uiWho)->uiAge < CAG_Grown) || (mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == BEHAVIOUR_NONE))
		{
			continue;
		}
		iScore = (int16)(psTie->iFeeling + ((psTie->uiKind == CTI_Partner) ? 4 * TIE_MOST : 0) + ((mpcWorld->GetPerson(psTie->uiWho)->uiHousehold == mpcWorld->GetPerson(uiWho)->uiHousehold) ? 2 * TIE_MOST : 0));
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
void CPersonEstate::HandOver(uint16 uiFrom, uint16 uiTo, int32 iSharers)
{
	SHousehold*	psFrom;
	SHousehold*	psTo;
	uint16		uiDebt;
	uint16		uiAtHome;
	uint16		uiCare;
	int32		iMoney;

	psFrom = mpcWorld->GetHouseholds()->Get(uiFrom);
	psTo = mpcWorld->GetHouseholds()->Get(uiTo);
	iMoney = psFrom->iMoney / iSharers;
	uiDebt = (uint16)(psFrom->uiDebt / iSharers);
	uiCare = (uint16)(psFrom->uiCareOwed / iSharers);
	uiAtHome = (uint16)(psFrom->uiAtHome / iSharers);
	psFrom->iMoney -= iMoney;
	psTo->iMoney += iMoney;
	psFrom->uiAtHome = (uint16)(psFrom->uiAtHome - uiAtHome);
	psTo->uiAtHome = (uint16)(psTo->uiAtHome + uiAtHome);
	mpcWorld->GetHouseholds()->FitCash(uiFrom);
	mpcWorld->GetHouseholds()->FitCash(uiTo);
	psFrom->uiDebt = (uint16)(psFrom->uiDebt - uiDebt);
	psTo->uiDebt = (uint16)(psTo->uiDebt + uiDebt);
	psFrom->uiCareOwed = (uint16)(psFrom->uiCareOwed - uiCare);
	psTo->uiCareOwed = (uint16)(psTo->uiCareOwed + uiCare);
	mpcWorld->GetBelongings()->Share(uiFrom, uiTo, iSharers);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they lived with has it all.  Whoever was alone leaves it to family elsewhere, or else it's sold for the city.  Children who are left
// with nobody grown go to somebody.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::LeaveBehind(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint16		uiHousehold;
	uint16		uiHeir;
	uint16		uiOther;
	bool		bGrown;

	uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	uiHeir = FindHeir(uiWho);
	PutAwayCarried(uiWho);
	mpcWorld->GetHouseholds()->SetPocket(uiWho, 0);		//It's at home, with the rest.
	mpcWorld->GetHouseholds()->Leave(uiHousehold, uiWho, mpcWorld->GetNow());
	mpcWorld->GetPerson(uiWho)->uiHousehold = BEHAVIOUR_NONE;
	GiveTheirs(uiHousehold, uiWho, uiHeir);
	bGrown = false;
	for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		bGrown = bGrown || (mpcWorld->GetCreature(uiOther)->uiAge >= CAG_Grown);
	}
	if (bGrown)
	{
		mpcWorld->GetHouseholds()->FitCash(uiHousehold);
		mpcWorld->Settle(uiHousehold);
		mpcWorld->LearnWays(uiHousehold);
		return;
	}
	if (psHousehold->uiPeople != 0)
	{
		FindGuardian(uiHousehold, uiWho);
		return;
	}
	EndHousehold(uiHousehold, (uiHeir != BEHAVIOUR_NONE) ? mpcWorld->GetPerson(uiHeir)->uiHousehold : (uint16)BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Anything of worth that they had on them is with the rest of what's at home.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::PutAwayCarried(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiNext;

	for (uiItem = mpcWorld->GetItems()->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		if ((mpcWorld->GetItems()->GetKind(uiItem) != PIT_Valuable) || !mpcWorld->GetItems()->PutIn(uiItem, mpcWorld->GetHouseholdOf(uiWho)->uiThings))
		{
			mpcWorld->GetItems()->Remove(uiItem);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was theirs alone is their heir's, wherever that one lives, and what's lent to or by them is settled as it is when anybody has something
// for good.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::GiveTheirs(uint16 uiHousehold, uint16 uiWho, uint16 uiHeir)
{
	SLentThing*	psLent;
	uint32		uiItem;
	uint32		uiNext;
	uint32		uiHolder;

	uiHolder = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings;
	for (uiItem = (uiHolder != ITEM_NONE) ? mpcWorld->GetItems()->GetFirstHeld(uiHolder) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		psLent = mpcWorld->GetLending()->Find(uiItem);
		if ((psLent != NULL) && (psLent->uiFrom == uiWho) && (psLent->uiKind != LEN_Given) && mpcWorld->HasHome(mpcWorld->GetItems()->GetOwner(uiItem)))
		{
			mpcWorld->GetItems()->PutIn(uiItem, mpcWorld->GetHouseholdOf(mpcWorld->GetItems()->GetOwner(uiItem))->uiThings);	//Whoever it's for has it now.
		}
		else if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiWho) && (uiHeir != BEHAVIOUR_NONE) && (mpcWorld->GetPerson(uiHeir)->uiHousehold != uiHousehold))
		{
			mpcWorld->GetBelongings()->AddHolders(mpcWorld->GetPerson(uiHeir)->uiHousehold);
			mpcWorld->GetItems()->PutIn(uiItem, mpcWorld->GetHouseholdOf(uiHeir)->uiThings);
		}
	}
	for (uiItem = 0; uiItem < mpcWorld->GetItems()->GetItemsEnd(); uiItem++)
	{
		if (mpcWorld->GetItems()->IsItem(uiItem) && (mpcWorld->GetItems()->GetKind(uiItem) == PIT_Valuable) && (mpcWorld->GetItems()->GetOwner(uiItem) == uiWho))
		{
			mpcWorld->GetItems()->SetOwner(uiItem, uiHeir);		//Wherever else it is: pawned, lost, stolen or lent.
		}
	}
	mpcWorld->GetLending()->ForgetFrom(uiWho);
	mpcWorld->GetLosing()->ForgetFinder(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The home's empty, and is sold if it was theirs.  uiInto has the rest, or for BEHAVIOUR_NONE the city does, once a few things have been put
// out for whoever wants them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::EndHousehold(uint16 uiHousehold, uint16 uiInto)
{
	SHousehold*	psHousehold;
	SPlace		sOut;
	uint32		uiItem;
	uint32		uiNext;
	int32		iSold;
	uint8		uiOut;
	bool		bOut;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	mpcWorld->GetHomes()->Sell(uiHousehold);
	mpcWorld->GetPrison()->ForgetLeftHome(uiHousehold);
	if (uiInto != BEHAVIOUR_NONE)
	{
		mpcWorld->GetBelongings()->AddHolders(uiInto);
		HandOver(uiHousehold, uiInto, 1);
		mpcWorld->GetHouseholds()->Close(uiHousehold);
		return;
	}
	iSold = 0;
	uiOut = 0;
	bOut = FindOutside(psHousehold->uiDwelling, &sOut);
	for (uiItem = (psHousehold->uiThings != ITEM_NONE) ? mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiThings) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		if (bOut && (uiOut < THROWN_OUT_MOST) && !mpcWorld->GetBelongings()->IsBroken(uiItem) && mpcWorld->GetItems()->PutDown(uiItem, sOut))
		{
			mpcWorld->GetItems()->SetOwner(uiItem, ITEM_NO_OWNER);
			mpcWorld->GetLosing()->Add(uiItem);
			uiOut++;
			continue;
		}
		iSold += mpcWorld->GetBelongings()->GetWorth(uiItem) / SOLD_FOR_PART;
		mpcWorld->GetItems()->Remove(uiItem);
	}
	for (uiItem = (psHousehold->uiPledged != ITEM_NONE) ? mpcWorld->GetItems()->GetFirstHeld(psHousehold->uiPledged) : ITEM_NONE; uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		mpcWorld->GetItems()->Remove(uiItem);		//The pawn shop sells it.
	}
	if (iSold > 0)
	{
		mpcWorld->GetHouseholds()->Earn(uiHousehold, iSold);
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iSold, MW_Shops);
	}
	if (psHousehold->iMoney != 0)
	{
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -psHousehold->iMoney, MW_City);
	}
	mpcWorld->GetBelongings()->Changed(uiHousehold);
	HouseholdEmptied(uiHousehold, BEHAVIOUR_NONE);
	mpcWorld->GetHouseholds()->Close(uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Where something from a home would be put out, in the street.  False where there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonEstate::FindOutside(uint16, SPlace*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Of the grown whom the children who are left know, or whom whoever's died or gone to prison was family to, the one they're closest to
// between them.  With a bed for each if there's any such, or else without.  BEHAVIOUR_NONE if they've nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonEstate::FindClosest(uint16 uiHousehold, uint16 uiDead)
{
	SCreatureTie*	psTie;
	uint16			uiChild;
	uint16			uiOther;
	uint16			uiBest;
	int16			iScore;
	int16			iBest;
	uint8			ui;

	uiBest = FindHeir(uiDead);
	if ((uiBest != BEHAVIOUR_NONE) && (mpcWorld->GetPrison()->IsIn(uiBest) || (mpcWorld->GetPerson(uiBest)->uiHousehold == uiHousehold)))
	{
		uiBest = BEHAVIOUR_NONE;
	}
	iBest = (uiBest != BEHAVIOUR_NONE) ? GetClosenessTo(uiHousehold, uiBest) : (int16)0;
	for (uiChild = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcWorld->GetHouseholds()->GetNext(uiChild))
	{
		for (ui = 0; ui < TIES_EACH; ui++)
		{
			psTie = mpcWorld->GetTies()->Get(uiChild, ui);
			uiOther = psTie->uiWho;
			if ((uiOther == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiOther)->uiLife != CLF_Well) || (mpcWorld->GetCreature(uiOther)->uiAge < CAG_Grown) || (mpcWorld->GetPerson(uiOther)->uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetPerson(uiOther)->uiHousehold == uiHousehold) || mpcWorld->GetPrison()->IsIn(uiOther))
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
int16 CPersonEstate::GetClosenessTo(uint16 uiHousehold, uint16 uiWho)
{
	SHousehold*	psThere;
	uint16		uiChild;
	int16		iScore;

	psThere = mpcWorld->GetHouseholdOf(uiWho);
	iScore = (int16)((psThere->uiPeople + mpcWorld->GetHouseholds()->Get(uiHousehold)->uiPeople <= mpcWorld->GetHouseholds()->GetDwelling(psThere->uiDwelling)->uiBeds) ? 2 * TIE_MOST : 0);
	for (uiChild = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcWorld->GetHouseholds()->GetNext(uiChild))
	{
		iScore = (int16)(iScore + mpcWorld->GetTies()->GetFeeling(uiChild, uiWho));
	}
	return iScore;
}


//////////////////////////////////////////////////////////////////////////
//
// The children all go to the same one, brothers and sisters together, and are family there.  With nobody to go to they leave the city.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::FindGuardian(uint16 uiHousehold, uint16 uiDead)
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
	uiTo = mpcWorld->GetPerson(uiGuardian)->uiHousehold;
	for (uiChild = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = uiNext)
	{
		uiNext = mpcWorld->GetHouseholds()->GetNext(uiChild);
		mpcWorld->GetCouples()->ForgetMove(uiChild);
		mpcWorld->GetHouseholds()->SetPocket(uiChild, 0);
		mpcWorld->GetHomes()->Change(uiChild, uiTo);
	}
	EndHousehold(uiHousehold, uiTo);
	mpcWorld->GetHomes()->AddFamily(uiGuardian);
	mpcWorld->Settle(uiTo);
	mpcWorld->GetHomes()->BringBabies(uiTo);
	mpcWorld->LearnWays(uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// By train, each with a bag.  Babies are taken along by whoever sees them off.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::SendAway(uint16 uiHousehold)
{
	uint16	uiChild;
	uint16	uiNext;

	for (uiChild = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = uiNext)
	{
		uiNext = mpcWorld->GetHouseholds()->GetNext(uiChild);
		GoForGood(uiChild);
	}
	EndHousehold(uiHousehold, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// They're of no household any more, and on their way out of the city.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::GoForGood(uint16 uiWho)
{
	if (mpcWorld->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		HasLeft(uiWho, BEHAVIOUR_NONE);
		mpcWorld->GetWork()->Lose(uiWho);
		mpcWorld->GetCouples()->ForgetMove(uiWho);
		mpcWorld->GetHouseholds()->SetPocket(uiWho, 0);
		mpcWorld->GetHouseholds()->Leave(mpcWorld->GetPerson(uiWho)->uiHousehold, uiWho, mpcWorld->GetNow());
		mpcWorld->GetPerson(uiWho)->uiHousehold = BEHAVIOUR_NONE;
	}
	if (mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return;		//They're in a hospital, and go once they're up again.
	}
	mpcWorld->GetHurt()->Add(uiWho, HS_Leaving, HB_Leaves, LEAVING_MOST);
	mpcWorld->GetCreature(uiWho)->uiLife = CLF_Leaving;
	mpcWorld->DropAll(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to pass on of whoever dies or leaves, before it's done here.  uiHeir may be BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::HasLeft(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// The same, for what they were called, which is written on the wall.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::NameDead(uint16, SDead*) {}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to put away of whoever isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::HasGone(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's left in it, and whoever was the last has taken all there was into the other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonEstate::HouseholdEmptied(uint16 uiHousehold, uint16 uiInto)
{
}

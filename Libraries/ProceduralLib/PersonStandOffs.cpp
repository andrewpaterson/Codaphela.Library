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
// What the police do about whoever has a weapon: an officer only shoots back, and keeps away from a heavy gun until there's an enforcer.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonTasks.h"
#include "PersonWorld.h"


#define LAW_STRENGTH		255
#define RESISTS				25		//Of 100 with a weapon that isn't heavy, how many don't come along,
#define RESISTS_WORSE		50		//and of those who've badly hurt somebody.
#define TASER_WORKS			80		//Of 100 of those with nothing to shoot with, how many come along after all.
#define RUBBER_FAR			6		//Cells that a rubber bullet's fired from,
#define RUBBER_STOPS		25		//and how often in 100 minutes one stops whoever runs.
#define STAND_FAR			8		//How near an officer comes to a heavy gun.
#define STAND_SHOOTS		25		//Of 100 who hold out, how many shoot at whoever has come for them.
#define STAND_ALONE			90		//Minutes until they've got away, when there's nobody to send,
#define LOW_FOR				360		//and until the police come for them again,
#define LOW_MOST			1080	//by when somebody has to have been sent,
#define TRIES_MOST			4		//so many times.
#define STAND_MOST			480		//Minutes that any of it takes.
#define GIVEN_UP_MOST		240		//Minutes until whoever gives up has been taken.
#define ENFORCE_FAR			6		//How near an enforcer comes before it's settled.
#define GIVES_UP			35		//Of 100, how many give up each minute once there's one there.
#define HELD_ON_LEAST		5		//Minutes that an automatic has to be held on an enforcer for,
#define HELD_ON_HURTS		25		//and of 100, how often a hit brings them down from then on.
#define KEPT_AWAY			8		//How far from somebody who holds out nobody's let.
#define CALLED_FAR			600		//Minutes that an enforcer comes from, at most: in the van it's a third of that.
#define WAITED_FOR			60		//Minutes at a time that whoever's in hospital is waited for.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsHeavyWeapon(uint8 uiWeapon) { return (uiWeapon == WE_Shotgun) || (uiWeapon == WE_Automatic); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::Kill(void)
{
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What's found on somebody who's caught, and isn't given back: all of it if they've used it, or else what nobody's allowed to have.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::TakeWeapons(uint16 uiWho, uint8 uiKind)
{
	uint32	uiItem;
	uint32	uiNext;
	uint8	uiWeapon;
	bool	bUsed;

	if (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	bUsed = (uiKind == CK_Wounding) || (uiKind == CK_Killing) || (uiKind == CK_Gun) || (uiKind == CK_Defence);
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = uiNext)
	{
		uiNext = mpcWorld->GetItems()->GetNext(uiItem);
		uiWeapon = mpcWorld->GetWeapons()->GetKind(uiItem);
		if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiWho) && (uiWeapon != WE_None) && (bUsed || IsHeavyWeapon(uiWeapon) || !mpcWorld->GetWeapons()->IsRegistered(uiItem)))
		{
			mpcWorld->GetItems()->Remove(uiItem);
		}
	}
	mpcWorld->GetBelongings()->Changed(mpcWorld->GetPerson(uiWho)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody with a knife or a pistol who won't come along.  A taser mostly settles it if they've nothing to shoot with, and an officer only
// shoots once they've been shot at.  True if it isn't over yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::Resists(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;
	uint8	uiWeapon;
	int32	iResists;

	psCase = mpcWorld->GetCases()->FindOf(uiWho, CS_Sent);
	uiWeapon = mpcWorld->GetWeapons()->Get(uiWho);
	if ((psCase == NULL) || (uiWeapon == WE_None) || mpcWorld->IsAsleep(uiWho) || (psCase->uiStand == SO_GivesUp) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_Stunned))
	{
		return false;
	}
	iResists = ((psCase->uiKind == CK_Wounding) || (psCase->uiKind == CK_Killing)) ? RESISTS_WORSE : RESISTS;
	if (mpcWorld->Random(0, 99) >= iResists)
	{
		return false;
	}
	if (uiWeapon < WE_Pistol)
	{
		return (mpcWorld->Random(0, 99) >= TASER_WORKS) && mpcWorld->GetWeapons()->Use(uiWho, uiOfficer);
	}
	psCase->uiKind = (uint8)(((psCase->uiKind == CK_Wounding) || (psCase->uiKind == CK_Killing)) ? psCase->uiKind : (uint8)CK_Gun);
	return mpcWorld->GetWeapons()->Shoot(uiWho, uiOfficer) || mpcWorld->GetWeapons()->Shoot(uiOfficer, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// At whoever runs and has done worse than steal something.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::FireRubber(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;
	SWant	sWant;

	psCase = mpcWorld->GetCases()->FindOf(uiWho, CS_Sent);
	if ((psCase == NULL) || ((psCase->uiKind != CK_Mugging) && !IsViolent(psCase)))
	{
		return;
	}
	if ((mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask != CTA_Leave) || (mpcWorld->GetWeapons()->GetShotFar(uiOfficer, uiWho) > RUBBER_FAR) || (mpcWorld->Random(0, 99) >= RUBBER_STOPS) || !mpcWorld->GetWeapons()->MayBeAttacked(uiWho) || !mpcWorld->GetWeapons()->MayTakeFright(uiWho) || !mpcWorld->GetWeapons()->IsShotClear(uiOfficer, uiWho))
	{
		return;
	}
	sWant.Init(PTA_Stunned, LAW_STRENGTH, ITEM_NONE, BL_Reaction, CN_Safety, uiOfficer);
	mpcWorld->DropAll(uiWho);
	mpcWorld->GetSteps()->Begin(mpcWorld, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's for badly hurting or killing somebody, having a gun out, or robbing a home or a bank with others.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::IsViolent(SCase* psCase) { return (psCase->uiKind == CK_HomeRobbery) || (psCase->uiKind == CK_BankRobbery) || (psCase->uiKind == CK_Wounding) || (psCase->uiKind == CK_Killing) || (psCase->uiKind == CK_Gun); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in hospital with something like that to answer for is fetched when they're well.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::IsWaitedFor(SCase* psCase)
{
	if (((psCase->uiState != CS_Told) && (psCase->uiState != CS_Sent)) || !IsViolent(psCase))
	{
		return false;
	}
	if ((mpcWorld->GetCreature(psCase->uiWho)->uiLife == CLF_Well) && !mpcWorld->GetCases()->IsInCare(psCase->uiWho))
	{
		return false;
	}
	End(psCase);
	psCase->uiState = CS_Told;
	psCase->uiOfficer = BEHAVIOUR_NONE;
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + WAITED_FOR);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody's to do about one who holds out: they, the officer who's come for them, or the enforcer.  False if it's nothing to them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::Find(SCase* psCase, uint16 uiWho, SWant* psWant)
{
	if ((psCase->uiStand == SO_None) || ((psCase->uiState != CS_Told) && (psCase->uiState != CS_Sent)))
	{
		return false;
	}
	if (psCase->uiWho == uiWho)
	{
		psWant->Init((uint16)((psCase->uiStand == SO_HoldsOut) ? PTA_HoldOut : PTA_GiveUp), LAW_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, (psCase->uiEnforcer != BEHAVIOUR_NONE) ? psCase->uiEnforcer : psCase->uiOfficer);
		return true;
	}
	if ((psCase->uiEnforcer == uiWho) && (psCase->uiOfficer != uiWho))
	{
		psWant->Init(PTA_Enforce, LAW_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Wanted, psCase->uiWho);
		return true;
	}
	if ((psCase->uiOfficer == uiWho) && (psCase->uiStand == SO_HoldsOut))
	{
		psWant->Init(PTA_KeepBack, LAW_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Wanted, psCase->uiWho);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they're at because of one still is what they should be.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::IsStanding(uint16 uiWho)
{
	SWant	sWant;
	SCase*	psCase;

	psCase = FindOf(uiWho);
	return (psCase != NULL) && Find(psCase, uiWho, &sWant) && (sWant.uiTask == mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// The case of whoever holds out that somebody has to do with, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCase* CPersonStandOffs::FindOf(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < mpcWorld->GetCases()->Num(); ui++)
	{
		psCase = mpcWorld->GetCases()->Get(ui);
		if ((psCase->uiStand != SO_None) && ((psCase->uiWho == uiWho) || (psCase->uiOfficer == uiWho) || (psCase->uiEnforcer == uiWho)))
		{
			return psCase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever the police have come for has a heavy gun and sees them.  Nobody holds out from their bed, or from where neither could stay.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::MayStand(SCase* psCase)
{
	uint16	uiWho;

	uiWho = psCase->uiWho;
	return (psCase->uiState == CS_Sent) && IsHeavyWeapon(mpcWorld->GetWeapons()->Get(uiWho)) && (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well) && !mpcWorld->IsAsleep(uiWho) && !mpcWorld->GetCases()->IsInCare(uiWho) && !mpcWorld->GetFights()->IsFighting(uiWho) && IsArrestTask(mpcWorld->GetSteps()->Get(psCase->uiOfficer)->sWant.uiTask) &&
		(mpcWorld->GetPerson(psCase->uiOfficer)->uiDress != PDR_Enforcer) && (mpcWorld->GetWeapons()->GetShotFar(psCase->uiOfficer, uiWho) <= STAND_FAR) && mpcWorld->GetCases()->MayBeCaught(uiWho) && mpcWorld->GetWeapons()->MayTakeFright(uiWho) && mpcWorld->GetWeapons()->MayTakeFright(psCase->uiOfficer);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Anybody may be shot, and then some cases aren't where they were.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::Pass(void)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = mpcWorld->GetCases()->Num(); ui > 0; ui--)
	{
		if (ui > mpcWorld->GetCases()->Num())
		{
			continue;
		}
		psCase = mpcWorld->GetCases()->Get((uint8)(ui - 1));
		if (psCase->uiStand != SO_None)
		{
			PassOne(psCase);
		}
		else if (MayStand(psCase))
		{
			Begin(psCase);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both stop where they are, and some shoot.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::Begin(SCase* psCase)
{
	uint16	uiWho;
	uint16	uiOfficer;

	uiWho = psCase->uiWho;
	uiOfficer = psCase->uiOfficer;
	psCase->uiStand = SO_HoldsOut;
	psCase->uiStood = mpcWorld->GetNow();
	psCase->uiHeldOn = 0;
	psCase->uiEnforcer = BEHAVIOUR_NONE;
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + STAND_MOST);
	psCase->uiKind = (uint8)(((psCase->uiKind == CK_Wounding) || (psCase->uiKind == CK_Killing)) ? psCase->uiKind : (uint8)CK_Gun);
	mpcWorld->DropAll(uiWho);
	mpcWorld->DropAll(uiOfficer);
	if (mpcWorld->Random(0, 99) < STAND_SHOOTS)
	{
		mpcWorld->GetWeapons()->Shoot(uiWho, uiOfficer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::End(SCase* psCase)
{
	psCase->uiStand = SO_None;
	psCase->uiEnforcer = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who's been hurt is out of it, and so is an enforcer.  With no enforcer to send they get away for now.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::PassOne(SCase* psCase)
{
	if ((mpcWorld->GetCreature(psCase->uiWho)->uiLife != CLF_Well) || (psCase->uiState > CS_Sent) || ((psCase->uiStand == SO_HoldsOut) && !IsHeavyWeapon(mpcWorld->GetWeapons()->Get(psCase->uiWho))))
	{
		End(psCase);
		return;
	}
	if ((psCase->uiOfficer != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(psCase->uiOfficer)->uiLife != CLF_Well))
	{
		mpcWorld->GetCases()->HandBack(psCase);
	}
	if ((psCase->uiEnforcer != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(psCase->uiEnforcer)->uiLife != CLF_Well))
	{
		psCase->uiEnforcer = BEHAVIOUR_NONE;
		psCase->uiHeldOn = 0;
	}
	if (psCase->uiOfficer != BEHAVIOUR_NONE)
	{
		mpcWorld->GetPerson(psCase->uiOfficer)->uiAtPost = mpcWorld->GetNow();		//It isn't counted against them.
	}
	if (psCase->uiStand == SO_GivesUp)
	{
		return;
	}
	KeepAway(psCase->uiWho);
	if (psCase->uiEnforcer == BEHAVIOUR_NONE)
	{
		psCase->uiEnforcer = FindEnforcer(psCase);
		if (psCase->uiEnforcer != BEHAVIOUR_NONE)
		{
			DressForDuty(psCase->uiEnforcer);
			mpcWorld->Decide(psCase->uiEnforcer);
		}
		else if ((uint16)(mpcWorld->GetNow() - psCase->uiStood) >= STAND_ALONE)
		{
			GetAway(psCase);
		}
		return;
	}
	mpcWorld->GetPerson(psCase->uiEnforcer)->uiAtPost = mpcWorld->GetNow();
	if ((mpcWorld->GetSteps()->Get(psCase->uiEnforcer)->sWant.uiTask == PTA_Enforce) && (mpcWorld->GetWeapons()->GetShotFar(psCase->uiEnforcer, psCase->uiWho) <= ENFORCE_FAR) && (mpcWorld->GetWeapons()->IsShotClear(psCase->uiEnforcer, psCase->uiWho) || (mpcWorld->GetSteps()->Get(psCase->uiEnforcer)->uiStep > 0)))
	{
		MeetEnforcer(psCase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're looked for again some hours later, or not any more after some times.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::GetAway(SCase* psCase)
{
	psCase->uiTries++;
	if (psCase->uiTries >= TRIES_MOST)
	{
		mpcWorld->GetCases()->Remove(psCase);
		return;
	}
	End(psCase);
	psCase->uiOfficer = BEHAVIOUR_NONE;
	psCase->uiState = CS_Told;
	psCase->uiStood = mpcWorld->GetNow();
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + LOW_FOR + LOW_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they got away a little while ago, and nobody knows where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::IsLaidLow(SCase* psCase) { return (psCase->uiStand == SO_None) && (psCase->uiTries > 0) && ((uint16)(mpcWorld->GetNow() - psCase->uiStood) < LOW_FOR); }


//////////////////////////////////////////////////////////////////////////
//
// They give up, or it's one or the other of them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::MeetEnforcer(SCase* psCase)
{
	uint16	uiWho;
	uint16	uiEnforcer;

	uiWho = psCase->uiWho;
	uiEnforcer = psCase->uiEnforcer;
	if (mpcWorld->Random(0, 99) < GIVES_UP)
	{
		psCase->uiStand = SO_GivesUp;
		if (psCase->uiState != CS_Sent)
		{
			psCase->uiState = CS_Sent;
			psCase->uiOfficer = uiEnforcer;
		}
		psCase->uiUntil = (uint16)(mpcWorld->GetNow() + GIVEN_UP_MOST);
		return;
	}
	psCase->uiHeldOn = (uint8)((psCase->uiHeldOn < UINT8_MAX) ? psCase->uiHeldOn + 1 : psCase->uiHeldOn);
	if (!mpcWorld->GetWeapons()->Shoot(uiWho, uiEnforcer))
	{
		mpcWorld->GetWeapons()->Shoot(uiEnforcer, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing hurts an enforcer but an automatic that's been held on them for long.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonStandOffs::IsArmoured(uint16 uiWho, uint8 uiWeapon)
{
	SCase*	psCase;

	if ((mpcWorld->GetPerson(uiWho)->uiDress != PDR_Enforcer) || !mpcWorld->GetWeapons()->IsOnDuty(uiWho))
	{
		return false;
	}
	psCase = FindOf(uiWho);
	return (uiWeapon != WE_Automatic) || (psCase == NULL) || (psCase->uiHeldOn <= HELD_ON_LEAST) || (mpcWorld->Random(0, 99) >= HELD_ON_HURTS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever comes near is sent away.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::KeepAway(uint16 uiFrom)
{
	uint16	uiWho;
	uint16	uiTask;

	for (uiWho = 0; uiWho < mpcWorld->NumWhos(); uiWho++)
	{
		if ((uiWho == uiFrom) || (mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well) || (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Baby) || (mpcWorld->GetWeapons()->GetShotFar(uiFrom, uiWho) > KEPT_AWAY) || IsDressOfLaw(mpcWorld->GetPerson(uiWho)->uiDress))
		{
			continue;
		}
		uiTask = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask;
		if ((uiTask != CTA_Leave) && (uiTask != PTA_GetDown) && !mpcWorld->GetWeapons()->IsLeftAlone(uiWho) && !mpcWorld->IsAsleep(uiWho) && !mpcWorld->GetCases()->IsLockedUp(uiWho) && !mpcWorld->GetCases()->IsInCare(uiWho) && !mpcWorld->GetFights()->IsFighting(uiWho) && mpcWorld->GetWeapons()->MayTakeFright(uiWho))
		{
			mpcWorld->GetWeapons()->TakeFright(uiWho, uiFrom, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's sent has on what their post is done in, even if they came to work in something else: an enforcer has no armour without it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStandOffs::DressForDuty(uint16 uiWho)
{
	SPerson*	psPerson;

	psPerson = mpcWorld->GetPerson(uiWho);
	if ((psPerson->uiPost != BEHAVIOUR_NONE) && (psPerson->uiDress != mpcWorld->GetWork()->Get(psPerson->uiPost)->uiDress))
	{
		mpcWorld->DressFor(uiWho, mpcWorld->GetWork()->Get(psPerson->uiPost)->uiDress);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest who's at work and hasn't been sent to anybody, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonStandOffs::FindEnforcer(SCase* psCase)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiNearest;
	uint16	uiFar;
	uint16	ui;

	uiFound = BEHAVIOUR_NONE;
	uiNearest = CALLED_FAR + 1;
	for (ui = 0; ui < mpcWorld->GetWork()->Num(); ui++)
	{
		psPost = mpcWorld->GetWork()->Get(ui);
		if ((psPost->uiDress != PDR_Enforcer) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psCase->uiWho) || !mpcWorld->GetWork()->IsWorking(psPost->uiWho) || (FindOf(psPost->uiWho) != NULL) || mpcWorld->GetCases()->IsOn(psPost->uiWho))
		{
			continue;
		}
		uiFar = mpcWorld->GetCases()->GetComing(psPost->uiWho, mpcWorld->GetPlace(psCase->uiWho));
		if (uiFar < uiNearest)
		{
			uiFound = psPost->uiWho;
			uiNearest = uiFar;
		}
	}
	return uiFound;
}

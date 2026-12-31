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
// What people have that can be used on somebody.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonTasks.h"
#include "PersonWorld.h"


#define BACKS_OFF			88		//Of 100 who've no weapon like it, how many go once somebody shows theirs,
#define BACKS_OFF_BOLD		60		//and of those with the nerve to stay.
#define BACKS_OFF_ARMED		45		//The same, of any who have one as bad.
#define SHOT_NEAR			2		//Cells: from so near nobody's missed much.
#define OTHERS_NEAR			3		//The same: how far from whoever's shot at others are hit.
#define UNKNOWN_SHOOTER		50		//Of 100 who see somebody they don't know with a gun that isn't on the register, how many can't say who it was.
#define FRIGHT_NEAR			12		//The same: everybody as near as that to a shot runs or gets down,
#define FRIGHT_FAR			40		//and out in the streets some do as far off as that.
#define FRIGHT_DOWN			45		//Of 100 who are near, how many get down.
#define FRIGHT_FAR_RUNS		30		//Of 100 who aren't, how many run.


//What one does to whoever it's used on.
struct SWeaponTerms
{
	uint8	uiBy;			//EHurtBy.
	uint8	uiFar;			//Cells, at most.
	uint8	uiHitsNear;		//Of 100,
	uint8	uiHitsFar;		//and from further off than SHOT_NEAR.
	uint8	uiKillsNear;	//Of 100 who are hit, how many die there and then,
	uint8	uiKillsFar;		//the same.
	uint8	uiOthers;		//How many more it may hit,
	uint8	uiHitsOther;	//and of 100 chances, how often it does.
	uint8	uiShots;		//How many marks it leaves.
};


static const SWeaponTerms gasWeapons[WE_End] =
{
	{ HB_Beaten,	1,	100,	0,	1,	0,	0,	0,	0 },
	{ HB_Beaten,	1,	75,		0,	2,	0,	0,	0,	0 },
	{ HB_Stabbed,	1,	70,		0,	4,	0,	0,	0,	0 },
	{ HB_Shot,		12,	75,		35,	8,	5,	1,	4,	1 },
	{ HB_Shot,		8,	90,		30,	24,	5,	1,	8,	2 },
	{ HB_Shot,		16,	90,		50,	14,	10,	3,	35,	5 },
	{ HB_Shot,		12,	70,		40,	6,	5,	0,	0,	1 },
	{ HB_Shot,		16,	85,		65,	11,	8,	0,	0,	4 },
};


//////////////////////////////////////////////////////////////////////////
//
// Which an item is, or WE_None.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetWeaponKind(uint32 uiItem)
{
	SThingTerms	sTerms;

	return ((mpItems->GetKind(uiItem) == PIT_Valuable) && GetThingTerms(mpItems->GetState(uiItem), &sTerms)) ? sTerms.uiWeapon : (uint8)WE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The worst that somebody has of their own, which is with them wherever they go, or ITEM_NONE.  A child never has one, whatever they were left.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindWeapon(uint16 uiWho)
{
	uint32	uiItem;
	uint32	uiBest;

	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || IsLockedUp(uiWho))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	for (uiItem = mpItems->GetFirstHeld(GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		if ((mpItems->GetOwner(uiItem) == uiWho) && (GetWeaponKind(uiItem) > ((uiBest != ITEM_NONE) ? GetWeaponKind(uiBest) : WE_None)))
		{
			uiBest = uiItem;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetWeapon(uint16 uiWho)
{
	uint32	uiItem;

	uiItem = FindWeapon(uiWho);
	return (uiItem != ITEM_NONE) ? GetWeaponKind(uiItem) : (uint8)WE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Medics, whoever sees to somebody who's hurt, and those at prayer or with somebody who has died: nobody lays a hand on them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLeftAlone(uint16 uiWho)
{
	uint8	uiDress;

	uiDress = GetPerson(uiWho)->uiDress;
	return (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || IsTaskSacred(mpSteps->Get(uiWho)->sWant.uiTask) || GetHurt()->IsHelping(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything of the kind can touch them at all.  Never anybody who isn't grown.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayBeAttacked(uint16 uiWho) { return (GetCreature(uiWho)->uiAge >= CAG_Grown) && (GetCreature(uiWho)->uiLife == CLF_Well) && !IsLeftAlone(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// One shows the other what they have.  True if that's enough.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Threaten(uint16 uiWho, uint16 uiOther)
{
	int32	iBacksOff;

	iBacksOff = HasNerve(uiOther) ? BACKS_OFF_BOLD : BACKS_OFF;
	iBacksOff = (GetWeapon(uiOther) >= GetWeapon(uiWho)) ? BACKS_OFF_ARMED : iBacksOff;
	return Random(0, 99) < iBacksOff;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever they have, on somebody by them.  False if it did nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::UseWeapon(uint16 uiWho, uint16 uiOn)
{
	uint8	uiWeapon;

	uiWeapon = GetCarried(uiWho);
	if (uiWeapon >= WE_Pistol)
	{
		return Shoot(uiWho, uiOn);
	}
	return (Random(0, 99) < gasWeapons[uiWeapon].uiHitsNear) && Wound(uiOn, uiWeapon, uiWho, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're of the police and at work, or sent somewhere for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOnDuty(uint16 uiWho)
{
	uint16	uiTask;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	return IsDressOfLaw(GetPerson(uiWho)->uiDress) && (IsWorking(uiWho) || IsArrestTask(uiTask) || (uiTask == PTA_KeepBack) || (uiTask == PTA_Enforce));
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd use: whatever the police give them, or else the worst of their own.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetCarried(uint16 uiWho)
{
	if (!IsOnDuty(uiWho))
	{
		return GetWeapon(uiWho);
	}
	return (uint8)((GetPerson(uiWho)->uiDress == PDR_Enforcer) ? WE_Enforcer : WE_Police);
}


//////////////////////////////////////////////////////////////////////////
//
// What anybody can see that they've in their hands, or WE_None: a robber's while they rob somebody, and whatever anybody else has drawn.  An
// enforcer never puts theirs away.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetInHand(uint16 uiWho)
{
	SCrime*	psCrime;
	uint16	uiTask;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	if (((uiTask == PTA_Avenge) && (mpSteps->Get(uiWho)->uiStep > 0)) || ((uiTask == PTA_Job) && (mpSteps->Get(uiWho)->uiStep > JOB_STEP_WAITS) && (mpSteps->Get(uiWho)->uiStep <= JOB_STEP_WAITS + 2)))
	{
		return GetWeapon(uiWho);
	}
	if (uiTask == PTA_Mug)
	{
		psCrime = FindCrimeBy(uiWho);
		return ((psCrime != NULL) && (psCrime->uiState == CRS_At)) ? GetWeapon(uiWho) : (uint8)WE_None;
	}
	if (IsOnDuty(uiWho) && (GetPerson(uiWho)->uiDress == PDR_Enforcer))
	{
		return WE_Enforcer;
	}
	return ((uiTask == PTA_Aim) || (uiTask == PTA_HoldOut) || (uiTask == PTA_KeepBack)) ? GetCarried(uiWho) : (uint8)WE_None;
}


//////////////////////////////////////////////////////////////////////////
//
// They stand there with it for a moment.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::TakeAim(uint16 uiWho, uint16 uiAt)
{
	SWant	sWant;

	if (GetCarried(uiWho) == WE_None)
	{
		return;
	}
	sWant.Init(PTA_Aim, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, uiAt);
	if (mpSteps->BreakIn(this, uiWho, &sWant))
	{
		mpSteps->Begin(this, uiWho, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever it is was robbing them, or their home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsDefending(uint16 uiWho, uint16 uiOn)
{
	SCrime*	psCrime;

	if ((FindJobOf(uiOn) != NULL) && (FindJobOf(uiOn)->uiState == JS_At) && (mpSteps->Get(uiOn)->sWant.uiTask == PTA_Job))
	{
		return true;
	}
	psCrime = FindCrimeBy(uiOn);
	if ((psCrime == NULL) || (psCrime->uiAgainst == BEHAVIOUR_NONE))
	{
		return false;
	}
	return (psCrime->uiAgainst == uiWho) || ((GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (GetPerson(psCrime->uiAgainst)->uiHousehold == GetPerson(uiWho)->uiHousehold));
}


//////////////////////////////////////////////////////////////////////////
//
// How many cells there are between them, and whether nothing solid's in the way.  A town has walls.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonWorld::GetShotFar(uint16 uiWho, uint16 uiAt) { return GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiAt)); }
bool CPersonWorld::IsShotClear(uint16, uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Once, or as much as an automatic does in a moment.  False if whoever it was meant for wasn't hit.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Shoot(uint16 uiWho, uint16 uiAt)
{
	const SWeaponTerms*	psTerms;
	uint8				uiWeapon;
	int32				iFar;
	bool				bHit;

	uiWeapon = GetCarried(uiWho);
	psTerms = &gasWeapons[uiWeapon];
	iFar = GetShotFar(uiWho, uiAt);
	if ((uiWeapon < WE_Pistol) || (iFar > psTerms->uiFar))
	{
		return false;
	}
	bHit = IsShotClear(uiWho, uiAt) && (Random(0, 99) < ((iFar <= SHOT_NEAR) ? psTerms->uiHitsNear : psTerms->uiHitsFar)) && Wound(uiAt, uiWeapon, uiWho, iFar);
	Fired(uiWho, uiAt, uiWeapon);
	HitOthers(uiWho, uiAt, uiWeapon, bHit);
	LeaveMarks(uiWho, uiAt, (uint8)(psTerms->uiShots - ((bHit && (psTerms->uiShots == 1)) ? 1 : 0)));
	HearShot(uiWho, uiAt);
	return bHit;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever else is where they shoot.  An automatic hits several, and any other gun somebody now and then when it misses.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HitOthers(uint16 uiWho, uint16 uiAt, uint8 uiWeapon, bool bHit)
{
	const SWeaponTerms*	psTerms;
	uint16				uiOther;
	uint8				uiLeft;

	psTerms = &gasWeapons[uiWeapon];
	uiLeft = (uint8)((bHit && (uiWeapon != WE_Automatic)) ? 0 : psTerms->uiOthers);
	for (uiOther = 0; (uiOther < NumWhos()) && (uiLeft > 0); uiOther++)
	{
		if ((uiOther == uiWho) || (uiOther == uiAt) || !MayBeAttacked(uiOther) || !IsNearby(uiAt, uiOther) || (GetShotFar(uiAt, uiOther) > OTHERS_NEAR) || (Random(0, 99) >= psTerms->uiHitsOther) || !IsShotClear(uiWho, uiOther))
		{
			continue;
		}
		if (Wound(uiOther, uiWeapon, uiWho, GetShotFar(uiWho, uiOther)))
		{
			uiLeft--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go down, or die there and then.  Everything that one person does to another's body comes through here, so that nothing of it ever
// touches a child, a medic or anybody at prayer.  False if it doesn't touch them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Wound(uint16 uiWho, uint8 uiWeapon, uint16 uiBy, int32 iFar)
{
	const SWeaponTerms*	psTerms;
	SHurt*				psHurt;
	bool				bDefence;

	psTerms = &gasWeapons[uiWeapon];
	bDefence = IsDefending(uiBy, uiWho);
	if (!MayBeAttacked(uiWho) || IsArmoured(uiWho, uiWeapon) || !GetHurt()->GoDown(uiWho, psTerms->uiBy))
	{
		return false;
	}
	if (!bDefence && !IsOnDuty(uiBy))
	{
		GetFeuds()->AddOwed(uiBy, uiWho);
	}
	psHurt = GetHurt()->Find(uiWho);
	if ((psHurt != NULL) && (psHurt->uiState == HS_Down) && (Random(0, 99) < ((iFar <= SHOT_NEAR) ? psTerms->uiKillsNear : psTerms->uiKillsFar)))
	{
		Die(psHurt);
	}
	if (!IsOnDuty(uiBy))
	{
		AddAttack(uiBy, uiWho, uiWeapon, bDefence);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the police are told, if anybody saw it.  Whoever was hurt can't go to them.  A gun that was bought is on the register, but whoever sees
// somebody they don't know with a smuggled one may have nothing to tell.  When it's a killing and nobody does, the police ask round.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddAttack(uint16 uiWho, uint16 uiOn, uint8 uiWeapon, bool bDefence)
{
	uint32	uiItem;
	uint16	uiWitness;
	uint8	uiKind;
	bool	bUnknown;

	uiKind = (uint8)(IsDead(uiOn) ? CK_Killing : CK_Wounding);
	uiKind = bDefence ? (uint8)CK_Defence : uiKind;
	TroubleAt(GetPlace(uiOn), uiKind);
	if (!IsDead(uiOn))
	{
		Resent(uiOn, uiWho, FIGHT_RESENTED, CTR_Fight);
	}
	uiWitness = FindWitness(uiWho, uiOn);
	uiItem = FindWeapon(uiWho);
	bUnknown = false;
	if ((uiWitness != BEHAVIOUR_NONE) && (uiWeapon >= WE_Pistol) && (uiItem != ITEM_NONE) && !IsRegistered(uiItem) && (mpTies->Find(uiWitness, uiWho) == NULL))
	{
		bUnknown = (Random(0, 99) < UNKNOWN_SHOOTER);
	}
	if (!bDefence && !bUnknown && (uiWitness != BEHAVIOUR_NONE))
	{
		Resent(uiWitness, uiWho, FIGHT_RESENTED, CTR_Fight);
	}
	if (!AddReport(uiWho, uiOn, uiKind, (uint16)(bUnknown ? BEHAVIOUR_NONE : uiWitness)) && (uiKind == CK_Killing))
	{
		GetInquiries()->Add(uiWho, uiOn, uiWitness);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That there was a shot, what's left on walls and windows, how far off somebody hears a shot, who could do anything about it, and whether that's somebody who has a
// child with them.  A town says.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Fired(uint16, uint16, uint8) {}
void CPersonWorld::LeaveMarks(uint16, uint16, uint8) {}
int32 CPersonWorld::GetHeardFar(uint16 uiWho, uint16 uiOther) { return GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiOther)); }
bool CPersonWorld::MayTakeFright(uint16) { return true; }
bool CPersonWorld::IsWithChild(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Everybody near runs or gets down, and so do some of those who hear it streets away.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HearShot(uint16 uiWho, uint16 uiAt)
{
	uint16	uiOther;
	uint8	uiDress;
	int32	iFar;
	bool	bNear;

	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		uiDress = GetPerson(uiOther)->uiDress;
		if ((uiOther == uiWho) || (uiOther == uiAt) || (GetCreature(uiOther)->uiLife != CLF_Well) || (GetCreature(uiOther)->uiAge == CAG_Baby) || IsDressOfLaw(uiDress))
		{
			continue;
		}
		bNear = GetShotFar(uiWho, uiOther) <= FRIGHT_NEAR;
		iFar = bNear ? 0 : GetHeardFar(uiWho, uiOther);
		if ((iFar > FRIGHT_FAR) || (!bNear && (Random(0, 99) >= FRIGHT_FAR_RUNS)) || IsLeftAlone(uiOther) || IsAsleep(uiOther) || IsLockedUp(uiOther) || IsInCare(uiOther) || GetFights()->IsFighting(uiOther) || !MayTakeFright(uiOther))
		{
			continue;
		}
		TakeFright(uiOther, uiWho, bNear);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever isn't grown, or has a child with them, gets down where they are, so that nobody loses anybody.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::TakeFright(uint16 uiWho, uint16 uiFrom, bool bNear)
{
	SWant	sWant;
	bool	bChild;

	bChild = (GetCreature(uiWho)->uiAge < CAG_Teen) || IsWithChild(uiWho);
	if (!bChild && (!bNear || (Random(0, 99) >= FRIGHT_DOWN)))
	{
		RunFrom(uiWho, uiFrom);
		return;
	}
	sWant.Init(PTA_GetDown, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, CN_Safety, BEHAVIOUR_NONE);
	if (bNear && mpSteps->BreakIn(this, uiWho, &sWant))
	{
		mpSteps->Begin(this, uiWho, &sWant);
	}
}

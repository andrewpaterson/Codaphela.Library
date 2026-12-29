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
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define DOWN_MOST			120		//Minutes that somebody who's badly hurt lives without help,
#define DOWN_STABBED		110		//the same for these,
#define DOWN_SHOT			95
#define DOWN_ALONE			10		//and how long until somebody's been told however far off a telephone is: with nobody near they get to one themselves.
#define KEPT_MOST			(8 * 60)	//How long somebody keeps them alive for, before they're over the worst of it.
#define KEPT_STILL			30		//How long they've left once whoever did that has gone.
#define HELP_FAR			180		//Minutes from which somebody's sent.
#define SEE_OFF_NEAR		3		//Minutes from each other that whoever leaves and an officer set out together.
#define HELPED_LEVEL		200		//Of every need, once they come out of a tank.
#define HEALED_UNWELL		1		//How many days they take it easy after that.
#define CARE_PRICE			240		//What it's to be paid for,
#define CARE_MOST			2000	//and no more once they owe so much.
#define CARE_PART			4		//They pay one part in so many of what they have, each week.
#define GONE_LEAST			2		//Days until somebody else may have their number,
#define GONE_MOST			6		//at least and at most.


static const char* const gaszHurtBy[HB_Num] =
{
	"an illness", "a fall", "a machine at work", "being run over", "old age", "leaving", "a beating", "being stabbed", "being shot",
};


//Minutes that somebody lives without help, by what it was.
static const uint16 gauiDownMost[HB_Num] = { DOWN_MOST, DOWN_MOST, DOWN_MOST, DOWN_MOST, DOWN_MOST, DOWN_MOST, DOWN_MOST, DOWN_STABBED, DOWN_SHOT };


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetHurtBy(uint8 uiBy) { return gaszHurtBy[uiBy]; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonWorld::NumHurts(void) const { return masHurts.NumElements(); }
SHurt* CPersonWorld::GetHurt(size uiHurt) { return masHurts.Get(uiHurt); }


//////////////////////////////////////////////////////////////////////////
//
// NULL for nearly everybody.
//
//////////////////////////////////////////////////////////////////////////
SHurt* CPersonWorld::FindHurt(uint16 uiWho)
{
	size	ui;

	if (GetCreature(uiWho)->uiLife == CLF_Well)
	{
		return NULL;
	}
	for (ui = 0; ui < masHurts.NumElements(); ui++)
	{
		if (masHurts.Get(ui)->uiWho == uiWho)
		{
			return masHurts.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How seldom somebody's badly hurt, one day in so many, for a world where people are.  0 for never.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::GetHurtOneIn(uint16) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// How seldom somebody that old dies of it, the same.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::GetOldAgeOneIn(uint16) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// What it would be, where they are and at what they're doing.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetHurtCause(uint16 uiWho)
{
	if ((GetCreature(uiWho)->uiUnwell != 0) || IsAsleep(uiWho))
	{
		return HB_Illness;
	}
	return (uint8)((IsWorking(uiWho) && (mpSteps->Get(uiWho)->sWant.uiTask == PTA_Work)) ? HB_Machine : HB_Fall);
}


//////////////////////////////////////////////////////////////////////////
//
// Not while they're where nobody could come to them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::CanGoDown(uint16 uiWho) { return !IsLockedUp(uiWho) && !IsInCare(uiWho) && !IsFighting(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Once a day each, at a minute of their own, so that it's whatever they happen to be doing then.  What chance it is comes from the day and
// not from the world's chances, which are the same whether anybody's hurt or not.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassDanger(uint16 uiWho)
{
	uint32	uiChance;
	uint32	uiOneIn;

	uiChance = HashMix32(muiSeed * 977 + (uint32)muiDay * 0x10000 + uiWho);
	if ((uiChance % MINUTES_IN_DAY != muiMinute) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return;
	}
	uiChance = HashMix32(uiChance);
	uiOneIn = (GetCreature(uiWho)->uiAge == CAG_Old) ? GetOldAgeOneIn(uiWho) : 0;
	if ((uiOneIn != 0) && (uiChance % uiOneIn == 0))
	{
		GoDown(uiWho, HB_Age);
		return;
	}
	uiOneIn = GetHurtOneIn(uiWho);
	if ((uiOneIn != 0) && (HashMix32(uiChance) % uiOneIn == 0))
	{
		GoDown(uiWho, GetHurtCause(uiWho));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddHurt(uint16 uiWho, uint8 uiState, uint8 uiBy, uint16 uiMinutes)
{
	SHurt	sHurt;

	memset(&sHurt, 0, sizeof(SHurt));
	sHurt.uiWho = uiWho;
	sHurt.uiUntil = (uint16)(muiNow + uiMinutes);
	sHurt.uiHelper = BEHAVIOUR_NONE;
	sHurt.uiCaller = BEHAVIOUR_NONE;
	sHurt.uiState = uiState;
	sHurt.uiBy = uiBy;
	masHurts.Add(&sHurt);
}


//////////////////////////////////////////////////////////////////////////
//
// They're badly hurt, and lie where they are.  Whoever's old and asleep doesn't wake up.  False if they can't be now.  Never a baby, who's in
// somebody's hands.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::GoDown(uint16 uiWho, uint8 uiBy)
{
	bool	bAsleep;

	if ((GetCreature(uiWho)->uiLife != CLF_Well) || (GetCreature(uiWho)->uiAge == CAG_Baby) || !CanGoDown(uiWho))
	{
		return false;
	}
	bAsleep = IsAsleep(uiWho);
	AddHurt(uiWho, HS_Down, uiBy, gauiDownMost[uiBy]);
	GetCreature(uiWho)->uiLife = CLF_Hurt;
	DropAll(uiWho);
	if (bAsleep && (uiBy == HB_Age))
	{
		Die(masHurts.Get(masHurts.NumElements() - 1));
		return true;
	}
	KeepTo(uiWho, PTA_LieHurt);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They stop what they're at, there and then.  A baby in their arms is put down where it's looked after.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::DropAll(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	if ((psStep != NULL) && ((psStep->uiFlags & TS_HOLDS) != 0) && (GetThem(uiWho) != BEHAVIOUR_NONE))
	{
		SetPlace(GetThem(uiWho), GetCreature(GetThem(uiWho))->sHome);
	}
	mpSteps->Drop(this, uiWho);
	Stopped(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that shows them on their way.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Stopped(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Whoever can't do anything else is at that, unless they're being carried.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::KeepTo(uint16 uiWho, uint16 uiTask)
{
	SWant	sWant;
	uint16	uiNow;

	uiNow = mpSteps->Get(uiWho)->sWant.uiTask;
	if ((uiNow == uiTask) || (uiNow == PTA_BeCarried))
	{
		return;
	}
	mpSteps->Drop(this, uiWho);
	sWant.Init(uiTask, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Hurt, BEHAVIOUR_NONE);
	Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's sent to somebody who's hurt or who has died, or runs to a telephone for them, sees to that before anything else.  False if they're
// none of those.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindAid(uint16 uiWho, SWant* psWant)
{
	SHurt*	psHurt;
	size	ui;

	for (ui = 0; ui < masHurts.NumElements(); ui++)
	{
		psHurt = masHurts.Get(ui);
		if ((psHurt->uiHelper == uiWho) && (psHurt->uiState <= HS_Kept))
		{
			psWant->Init(PTA_GiveAid, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Aid, psHurt->uiWho);
			return true;
		}
		if ((psHurt->uiHelper == uiWho) && (psHurt->uiState == HS_Dead))
		{
			psWant->Init(PTA_StandBy, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Dead, psHurt->uiWho);
			return true;
		}
		if ((psHurt->uiHelper == uiWho) && (psHurt->uiState == HS_Leaving))
		{
			psWant->Init(PTA_SeeOff, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Aid, psHurt->uiWho);
			return true;
		}
		if ((psHurt->uiCaller == uiWho) && (psHurt->uiState == HS_Down) && ((psHurt->uiFlags & HURT_CALLED) == 0))
		{
			psWant->Init(PTA_CallAmbulance, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Help, psHurt->uiWho);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They start on it now, if they aren't at it already.  False if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::SendTo(uint16 uiWho, SHurt* psHurt)
{
	SWant	sWant;

	sWant.Init();
	if ((GetCreature(uiWho)->uiLife != CLF_Well) || !FindAid(uiWho, &sWant) || (sWant.sReason.uiWho != psHurt->uiWho))
	{
		return false;
	}
	if ((mpSteps->Get(uiWho)->sWant.uiTask == sWant.uiTask) && (GetThem(uiWho) == psHurt->uiWho))
	{
		return true;
	}
	DropAll(uiWho);
	return Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's sent for one of these already.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsHelping(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masHurts.NumElements(); ui++)
	{
		if ((masHurts.Get(ui)->uiHelper == uiWho) && (masHurts.Get(ui)->uiState <= HS_Leaving))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Who sees that they're down and could run for help: whoever's at home with them, awake.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindOneNear(uint16 uiWho)
{
	uint16	uiOther;

	if ((GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !IsHome(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	for (uiOther = GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpHouseholds->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && MayHelp(uiOther) && IsHome(uiOther))
		{
			return uiOther;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're old enough, awake and up to it.  A town has some where they can't stop.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayHelp(uint16 uiWho)
{
	return (GetCreature(uiWho)->uiLife == CLF_Well) && (GetCreature(uiWho)->uiAge >= CAG_Child) && !IsAsleep(uiWho) && !IsLockedUp(uiWho) && !IsInCare(uiWho) && !IsFighting(uiWho) && !IsHelping(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest runs to a telephone.  After a while they've got to one by themselves, or somebody else has heard of it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::CallFor(SHurt* psHurt)
{
	if (psHurt->uiCaller == BEHAVIOUR_NONE)
	{
		psHurt->uiCaller = FindOneNear(psHurt->uiWho);
	}
	if ((psHurt->uiCaller != BEHAVIOUR_NONE) && !SendTo(psHurt->uiCaller, psHurt))
	{
		psHurt->uiCaller = BEHAVIOUR_NONE;
	}
	if ((uint16)(muiNow - psHurt->uiUntil + gauiDownMost[psHurt->uiBy]) >= DOWN_ALONE)
	{
		psHurt->uiFlags |= HURT_CALLED;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's known that somebody's down.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::CallHelp(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masHurts.NumElements(); ui++)
	{
		if (masHurts.Get(ui)->uiCaller == uiWho)
		{
			masHurts.Get(ui)->uiFlags |= HURT_CALLED;
			masHurts.Get(ui)->uiCaller = BEHAVIOUR_NONE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In how many minutes somebody who's sent is there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetRunThere(uint16 uiWho, SPlace sTo) { return GetDistance(uiWho, GetPlace(uiWho), sTo); }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever has it goes to those who are badly hurt, wherever they are in their hours.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsMedicsPost(uint16 uiPost) { return (GetPost(uiPost)->uiTask == PTA_StandReady) && (GetPost(uiPost)->uiDress != PDR_Enforcer); }


//////////////////////////////////////////////////////////////////////////
//
// The soonest there of those who are at work and have been sent to nobody: one of the police, who all know enough to keep somebody alive, or
// for whoever's still alive a street medic too.  A medic goes from wherever they are in their hours, a meal or a toilet too.  BEHAVIOUR_NONE if
// there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindHelper(SHurt* psHurt, bool bMedic)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiSoonest;
	uint16	uiFar;
	uint16	ui;
	bool	bReady;

	uiFound = BEHAVIOUR_NONE;
	uiSoonest = HELP_FAR + 1;
	for (ui = 0; ui < NumPosts(); ui++)
	{
		psPost = GetPost(ui);
		bReady = IsMedicsPost(ui);
		if (!(bReady ? bMedic : (psPost->uiDress == PDR_Police)) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psHurt->uiWho) || !(bReady ? IsDue(psPost->uiWho, 0) : IsWorking(psPost->uiWho)) || !MayHelp(psPost->uiWho) || IsOnCase(psPost->uiWho))
		{
			continue;
		}
		uiFar = GetRunThere(psPost->uiWho, GetPlace(psHurt->uiWho));
		if (uiFar < uiSoonest)
		{
			uiFound = psPost->uiWho;
			uiSoonest = uiFar;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been sent goes on with it, or somebody else is to be.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::KeepHelper(SHurt* psHurt)
{
	if ((psHurt->uiHelper != BEHAVIOUR_NONE) && !SendTo(psHurt->uiHelper, psHurt))
	{
		psHurt->uiHelper = BEHAVIOUR_NONE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The soonest there, if nobody's been sent yet.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SendHelper(SHurt* psHurt, bool bMedic)
{
	if (psHurt->uiHelper == BEHAVIOUR_NONE)
	{
		psHurt->uiHelper = FindHelper(psHurt, bMedic);
		KeepHelper(psHurt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's with them does what there is to do: they've been kept alive from then on, or are covered.  False if they aren't there any more.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoAid(uint16 uiWho, const STaskStep* psStep)
{
	SHurt*	psHurt;

	psHurt = (GetThem(uiWho) != BEHAVIOUR_NONE) ? FindHurt(GetThem(uiWho)) : NULL;
	if ((psHurt == NULL) || (psHurt->uiHelper != uiWho))
	{
		return false;
	}
	if (psStep->uiAct == PAC_Cover)
	{
		psHurt->uiFlags |= (psHurt->uiState == HS_Dead) ? HURT_COVERED : 0;
		return psHurt->uiState == HS_Dead;
	}
	if (psHurt->uiState != HS_Down)
	{
		return psHurt->uiState == HS_Kept;
	}
	psHurt->uiState = HS_Kept;
	psHurt->uiUntil = (uint16)(muiNow + KEPT_MOST);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's down has been seen to, so that who's with them can go, or they can get up.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsSeenTo(uint16 uiWho, uint16 uiTask)
{
	SHurt*	psHurt;

	psHurt = (uiWho != BEHAVIOUR_NONE) ? FindHurt(uiWho) : NULL;
	if (psHurt == NULL)
	{
		return true;
	}
	return ((uiTask == PTA_StandBy) || (uiTask == PTA_BeDead) || (uiTask == PTA_Mourn)) ? ((psHurt->uiState != HS_Dead) || (mpSteps->Get(uiWho)->sWant.uiTask == PTA_BeCarried)) : (psHurt->uiState > HS_Kept);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has something to fetch them with.  They're then PTA_BeCarried, and PTA_BeHealed once they're where that's done.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FetchHurt(SHurt*) {}


//////////////////////////////////////////////////////////////////////////
//
// They're up again, if weak.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GetUp(uint16 uiWho, uint8 uiUnwell)
{
	SHurt*	psHurt;
	uint8	ui;

	psHurt = FindHurt(uiWho);
	if (psHurt == NULL)
	{
		return;
	}
	masHurts.RemoveAt((size)(psHurt - masHurts.GetData()));
	GetCreature(uiWho)->uiLife = CLF_Well;
	GetCreature(uiWho)->uiUnwell = uiUnwell;
	for (ui = 0; ui < CN_Num; ui++)
	{
		GetCreature(uiWho)->auiLevels[ui] = (GetCreature(uiWho)->auiLevels[ui] < HELPED_LEVEL) ? (uint8)HELPED_LEVEL : GetCreature(uiWho)->auiLevels[ui];
	}
	if (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		GoForGood(uiWho);		//Nobody was left at home while they lay there.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a tank, as good as new.  What it cost is owed, by their household.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Heal(uint16 uiWho)
{
	SHousehold*	psHousehold;

	if (GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		psHousehold = GetHouseholdOf(uiWho);
		psHousehold->uiCareOwed = (uint16)((psHousehold->uiCareOwed > CARE_MOST) ? psHousehold->uiCareOwed : psHousehold->uiCareOwed + CARE_PRICE);
	}
	GetUp(uiWho, HEALED_UNWELL);
}


//////////////////////////////////////////////////////////////////////////
//
// So much of it each week as they can spare.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PayCare(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPaid;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iPaid = psHousehold->iMoney / CARE_PART;
	iPaid = (iPaid > (int32)psHousehold->uiCareOwed) ? (int32)psHousehold->uiCareOwed : iPaid;
	if ((iPaid > 0) && mpHouseholds->Spend(uiHousehold, iPaid))
	{
		psHousehold->uiCareOwed = (uint16)(psHousehold->uiCareOwed - iPaid);
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Care);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who lies there.  Whoever's been sent and has given up, for whatever reason, is sent again or somebody else is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassDown(SHurt* psHurt)
{
	if (IsMinutePast(muiNow, psHurt->uiUntil))
	{
		if (psHurt->uiState == HS_Kept)
		{
			mpSteps->Drop(this, psHurt->uiWho);
			GetUp(psHurt->uiWho, WARD_UNWELL);
			return;
		}
		Die(psHurt);
		return;
	}
	KeepTo(psHurt->uiWho, PTA_LieHurt);
	if ((psHurt->uiFlags & HURT_CALLED) == 0)
	{
		CallFor(psHurt);
	}
	KeepHelper(psHurt);
	if ((psHurt->uiState == HS_Kept) && ((psHurt->uiHelper == BEHAVIOUR_NONE) || (mpSteps->Get(psHurt->uiHelper)->uiStep == 0)))
	{
		psHurt->uiState = HS_Down;
		psHurt->uiUntil = (uint16)(muiNow + KEPT_STILL);
	}
	if ((psHurt->uiFlags & HURT_CALLED) == 0)
	{
		return;
	}
	SendHelper(psHurt, true);
	FetchHurt(psHurt);
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who's died and is still there.  One of the police sees to it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassBody(SHurt* psHurt)
{
	if (IsMinutePast(muiNow, psHurt->uiUntil))
	{
		TakeAway(psHurt->uiWho);
		return;
	}
	KeepTo(psHurt->uiWho, PTA_BeDead);
	KeepHelper(psHurt);
	SendHelper(psHurt, false);
	FetchHurt(psHurt);
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who's leaving the city for good.  An officer comes for them, and sees them onto the train.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassLeaving(SHurt* psHurt)
{
	if (IsMinutePast(muiNow, psHurt->uiUntil))
	{
		TakeAway(psHurt->uiWho);
		return;
	}
	KeepTo(psHurt->uiWho, PTA_LeaveTown);
	KeepHelper(psHurt);
	if (mpSteps->Get(psHurt->uiWho)->uiStep == 0)
	{
		SendHelper(psHurt, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's to see them off is beside them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsSeenOff(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = FindHurt(uiWho);
	return (psHurt == NULL) || ((psHurt->uiHelper != BEHAVIOUR_NONE) && (mpSteps->Get(psHurt->uiHelper)->uiStep != 0) && (GetDistance(uiWho, GetPlace(uiWho), GetPlace(psHurt->uiHelper)) <= SEE_OFF_NEAR));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Whoever's on a stretcher or in a tank isn't in danger.  From a stretcher that's put down anywhere else they've a while again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassHurts(void)
{
	SHurt*	psHurt;
	uint16	uiTask;
	size	ui;

	for (ui = masHurts.NumElements(); ui > 0; ui--)
	{
		psHurt = masHurts.Get(ui - 1);
		uiTask = mpSteps->Get(psHurt->uiWho)->sWant.uiTask;
		if ((psHurt->uiState <= HS_Healing) && ((uiTask == PTA_BeCarried) || (uiTask == PTA_BeHealed)))
		{
			psHurt->uiState = (uint8)((uiTask == PTA_BeCarried) ? HS_Carried : HS_Healing);
			psHurt->uiHelper = BEHAVIOUR_NONE;
			continue;
		}
		if ((psHurt->uiState == HS_Dead) && (uiTask == PTA_BeCarried))
		{
			psHurt->uiHelper = BEHAVIOUR_NONE;		//There's nothing left for an officer to do.
			continue;
		}
		if ((psHurt->uiState == HS_Carried) || (psHurt->uiState == HS_Healing))
		{
			psHurt->uiState = HS_Down;
			psHurt->uiUntil = (uint16)(muiNow + DOWN_MOST);
		}
		if (psHurt->uiState <= HS_Kept)
		{
			PassDown(psHurt);
		}
		else if (psHurt->uiState == HS_Dead)
		{
			PassBody(psHurt);
		}
		else if (psHurt->uiState == HS_Leaving)
		{
			PassLeaving(psHurt);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has that number until somebody new comes to live here.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::TakeAway(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = FindHurt(uiWho);
	if (psHurt == NULL)
	{
		return;
	}
	mpSteps->Drop(this, uiWho);
	Stopped(uiWho);
	GetCreature(uiWho)->uiLife = CLF_Gone;
	psHurt->uiState = HS_Gone;
	psHurt->uiHelper = BEHAVIOUR_NONE;
	psHurt->uiUntil = (uint16)(muiDay + Random(GONE_LEAST, GONE_MOST));
	HasGone(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to put away of whoever isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HasGone(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nobody who has that number.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsGone(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Gone; }
bool CPersonWorld::IsDead(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Dead; }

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
void CPersonHurt::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masHurts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::Kill(void)
{
	masHurts.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::Write(CFileWriter* pcFile) { return masHurts.Write(pcFile); }
bool CPersonHurt::Read(CFileReader* pcFile) { return masHurts.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonHurt::Num(void) const { return masHurts.NumElements(); }
SHurt* CPersonHurt::Get(size uiHurt) { return masHurts.Get(uiHurt); }


//////////////////////////////////////////////////////////////////////////
//
// NULL for nearly everybody.
//
//////////////////////////////////////////////////////////////////////////
SHurt* CPersonHurt::Find(uint16 uiWho)
{
	size	ui;

	if (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well)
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
uint32 CPersonHurt::GetOneIn(uint16) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// How seldom somebody that old dies of it, the same.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonHurt::GetOldAgeOneIn(uint16) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// What it would be, where they are and at what they're doing.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonHurt::GetCause(uint16 uiWho)
{
	if ((mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || mpcWorld->IsAsleep(uiWho))
	{
		return HB_Illness;
	}
	return (uint8)((mpcWorld->GetWork()->IsWorking(uiWho) && (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_Work)) ? HB_Machine : HB_Fall);
}


//////////////////////////////////////////////////////////////////////////
//
// Not while they're where nobody could come to them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::CanGoDown(uint16 uiWho) { return !mpcWorld->GetCases()->IsLockedUp(uiWho) && !mpcWorld->GetCases()->IsInCare(uiWho) && !mpcWorld->GetFights()->IsFighting(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// Once a day each, at a minute of their own, so that it's whatever they happen to be doing then.  What chance it is comes from the day and
// not from the world's chances, which are the same whether anybody's hurt or not.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::PassDanger(uint16 uiWho)
{
	uint32	uiChance;
	uint32	uiOneIn;

	uiChance = HashMix32(mpcWorld->GetSeed() * 977 + (uint32)mpcWorld->GetDay() * 0x10000 + uiWho);
	if ((uiChance % MINUTES_IN_DAY != mpcWorld->GetMinuteOfDay()) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE))
	{
		return;
	}
	uiChance = HashMix32(uiChance);
	uiOneIn = (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Old) ? GetOldAgeOneIn(uiWho) : 0;
	if ((uiOneIn != 0) && (uiChance % uiOneIn == 0))
	{
		GoDown(uiWho, HB_Age);
		return;
	}
	uiOneIn = GetOneIn(uiWho);
	if ((uiOneIn != 0) && (HashMix32(uiChance) % uiOneIn == 0))
	{
		GoDown(uiWho, GetCause(uiWho));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::Add(uint16 uiWho, uint8 uiState, uint8 uiBy, uint16 uiMinutes)
{
	SHurt	sHurt;

	memset(&sHurt, 0, sizeof(SHurt));
	sHurt.uiWho = uiWho;
	sHurt.uiUntil = (uint16)(mpcWorld->GetNow() + uiMinutes);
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
bool CPersonHurt::GoDown(uint16 uiWho, uint8 uiBy)
{
	bool	bAsleep;

	if ((mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well) || (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Baby) || !CanGoDown(uiWho))
	{
		return false;
	}
	bAsleep = mpcWorld->IsAsleep(uiWho);
	Add(uiWho, HS_Down, uiBy, gauiDownMost[uiBy]);
	mpcWorld->GetCreature(uiWho)->uiLife = CLF_Hurt;
	mpcWorld->DropAll(uiWho);
	if (bAsleep && (uiBy == HB_Age))
	{
		mpcWorld->GetEstate()->Die(masHurts.Get(masHurts.NumElements() - 1));
		return true;
	}
	mpcWorld->KeepTo(uiWho, PTA_LieHurt);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's sent to somebody who's hurt or who has died, or runs to a telephone for them, sees to that before anything else.  False if they're
// none of those.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::FindAid(uint16 uiWho, SWant* psWant)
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
bool CPersonHurt::SendTo(uint16 uiWho, SHurt* psHurt)
{
	SWant	sWant;

	sWant.Init();
	if ((mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well) || !FindAid(uiWho, &sWant) || (sWant.sReason.uiWho != psHurt->uiWho))
	{
		return false;
	}
	if ((mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == sWant.uiTask) && (mpcWorld->GetThem(uiWho) == psHurt->uiWho))
	{
		return true;
	}
	mpcWorld->DropAll(uiWho);
	return mpcWorld->Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's sent for one of these already.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::IsHelping(uint16 uiWho)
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
uint16 CPersonHurt::FindOneNear(uint16 uiWho)
{
	uint16	uiOther;

	if ((mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !mpcWorld->IsHome(uiWho))
	{
		return BEHAVIOUR_NONE;
	}
	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		if ((uiOther != uiWho) && MayHelp(uiOther) && mpcWorld->IsHome(uiOther))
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
bool CPersonHurt::MayHelp(uint16 uiWho)
{
	return (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well) && (mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Child) && !mpcWorld->IsAsleep(uiWho) && !mpcWorld->GetCases()->IsLockedUp(uiWho) && !mpcWorld->GetCases()->IsInCare(uiWho) && !mpcWorld->GetFights()->IsFighting(uiWho) && !IsHelping(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest runs to a telephone.  After a while they've got to one by themselves, or somebody else has heard of it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::CallFor(SHurt* psHurt)
{
	if (psHurt->uiCaller == BEHAVIOUR_NONE)
	{
		psHurt->uiCaller = FindOneNear(psHurt->uiWho);
	}
	if ((psHurt->uiCaller != BEHAVIOUR_NONE) && !SendTo(psHurt->uiCaller, psHurt))
	{
		psHurt->uiCaller = BEHAVIOUR_NONE;
	}
	if ((uint16)(mpcWorld->GetNow() - psHurt->uiUntil + gauiDownMost[psHurt->uiBy]) >= DOWN_ALONE)
	{
		psHurt->uiFlags |= HURT_CALLED;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's known that somebody's down.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::CallHelp(uint16 uiWho)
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
// Whether whoever has it goes to those who are badly hurt, wherever they are in their hours.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::IsMedicsPost(uint16 uiPost) { return (mpcWorld->GetWork()->Get(uiPost)->uiTask == PTA_StandReady) && (mpcWorld->GetWork()->Get(uiPost)->uiDress != PDR_Enforcer); }


//////////////////////////////////////////////////////////////////////////
//
// The soonest there of those who are at work and have been sent to nobody: one of the police, who all know enough to keep somebody alive, or
// for whoever's still alive a street medic too.  A medic goes from wherever they are in their hours, a meal or a toilet too.  BEHAVIOUR_NONE if
// there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonHurt::FindHelper(SHurt* psHurt, bool bMedic)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiSoonest;
	uint16	uiFar;
	uint16	ui;
	bool	bReady;

	uiFound = BEHAVIOUR_NONE;
	uiSoonest = HELP_FAR + 1;
	for (ui = 0; ui < mpcWorld->GetWork()->Num(); ui++)
	{
		psPost = mpcWorld->GetWork()->Get(ui);
		bReady = IsMedicsPost(ui);
		if (!(bReady ? bMedic : (psPost->uiDress == PDR_Police)) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psHurt->uiWho) || !(bReady ? mpcWorld->GetWork()->IsDue(psPost->uiWho, 0) : mpcWorld->GetWork()->IsWorking(psPost->uiWho)) || !MayHelp(psPost->uiWho) || mpcWorld->GetCases()->IsOn(psPost->uiWho))
		{
			continue;
		}
		uiFar = mpcWorld->GetRunThere(psPost->uiWho, mpcWorld->GetPlace(psHurt->uiWho));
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
void CPersonHurt::KeepHelper(SHurt* psHurt)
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
void CPersonHurt::SendHelper(SHurt* psHurt, bool bMedic)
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
bool CPersonHurt::DoAid(uint16 uiWho, const STaskStep* psStep)
{
	SHurt*	psHurt;

	psHurt = (mpcWorld->GetThem(uiWho) != BEHAVIOUR_NONE) ? Find(mpcWorld->GetThem(uiWho)) : NULL;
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
	psHurt->uiUntil = (uint16)(mpcWorld->GetNow() + KEPT_MOST);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's down has been seen to, so that who's with them can go, or they can get up.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::IsSeenTo(uint16 uiWho, uint16 uiTask)
{
	SHurt*	psHurt;

	psHurt = (uiWho != BEHAVIOUR_NONE) ? Find(uiWho) : NULL;
	if (psHurt == NULL)
	{
		return true;
	}
	return ((uiTask == PTA_StandBy) || (uiTask == PTA_BeDead) || (uiTask == PTA_Mourn)) ? ((psHurt->uiState != HS_Dead) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_BeCarried)) : (psHurt->uiState > HS_Kept);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has something to fetch them with.  They're then PTA_BeCarried, and PTA_BeHealed once they're where that's done.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::Fetch(SHurt*) {}


//////////////////////////////////////////////////////////////////////////
//
// They're up again, if weak.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::GetUp(uint16 uiWho, uint8 uiUnwell)
{
	SHurt*	psHurt;
	uint8	ui;

	psHurt = Find(uiWho);
	if (psHurt == NULL)
	{
		return;
	}
	masHurts.RemoveAt((size)(psHurt - masHurts.GetData()));
	mpcWorld->GetFeuds()->OweNothingFor(uiWho);
	mpcWorld->GetCreature(uiWho)->uiLife = CLF_Well;
	mpcWorld->GetCreature(uiWho)->uiUnwell = uiUnwell;
	for (ui = 0; ui < CN_Num; ui++)
	{
		mpcWorld->GetCreature(uiWho)->auiLevels[ui] = (mpcWorld->GetCreature(uiWho)->auiLevels[ui] < HELPED_LEVEL) ? (uint8)HELPED_LEVEL : mpcWorld->GetCreature(uiWho)->auiLevels[ui];
	}
	if (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		mpcWorld->GetEstate()->GoForGood(uiWho);		//Nobody was left at home while they lay there.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a tank, as good as new.  What it cost is owed, by their household.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::Heal(uint16 uiWho)
{
	SHousehold*	psHousehold;

	if (mpcWorld->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		psHousehold = mpcWorld->GetHouseholdOf(uiWho);
		psHousehold->uiCareOwed = (uint16)((psHousehold->uiCareOwed > CARE_MOST) ? psHousehold->uiCareOwed : psHousehold->uiCareOwed + CARE_PRICE);
	}
	GetUp(uiWho, HEALED_UNWELL);
}


//////////////////////////////////////////////////////////////////////////
//
// So much of it each week as they can spare.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::PayCare(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPaid;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	iPaid = psHousehold->iMoney / CARE_PART;
	iPaid = (iPaid > (int32)psHousehold->uiCareOwed) ? (int32)psHousehold->uiCareOwed : iPaid;
	if ((iPaid > 0) && mpcWorld->GetHouseholds()->Spend(uiHousehold, iPaid))
	{
		psHousehold->uiCareOwed = (uint16)(psHousehold->uiCareOwed - iPaid);
		mpcWorld->MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Care);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who lies there.  Whoever's been sent and has given up, for whatever reason, is sent again or somebody else is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::PassDown(SHurt* psHurt)
{
	if (IsMinutePast(mpcWorld->GetNow(), psHurt->uiUntil))
	{
		if (psHurt->uiState == HS_Kept)
		{
			mpcWorld->GetSteps()->Drop(mpcWorld, psHurt->uiWho);
			GetUp(psHurt->uiWho, WARD_UNWELL);
			return;
		}
		mpcWorld->GetEstate()->Die(psHurt);
		return;
	}
	mpcWorld->KeepTo(psHurt->uiWho, PTA_LieHurt);
	if ((psHurt->uiFlags & HURT_CALLED) == 0)
	{
		CallFor(psHurt);
	}
	KeepHelper(psHurt);
	if ((psHurt->uiState == HS_Kept) && ((psHurt->uiHelper == BEHAVIOUR_NONE) || (mpcWorld->GetSteps()->Get(psHurt->uiHelper)->uiStep == 0)))
	{
		psHurt->uiState = HS_Down;
		psHurt->uiUntil = (uint16)(mpcWorld->GetNow() + KEPT_STILL);
	}
	if ((psHurt->uiFlags & HURT_CALLED) == 0)
	{
		return;
	}
	SendHelper(psHurt, true);
	Fetch(psHurt);
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who's died and is still there.  One of the police sees to it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::PassBody(SHurt* psHurt)
{
	if (IsMinutePast(mpcWorld->GetNow(), psHurt->uiUntil))
	{
		TakeAway(psHurt->uiWho);
		return;
	}
	mpcWorld->KeepTo(psHurt->uiWho, PTA_BeDead);
	KeepHelper(psHurt);
	SendHelper(psHurt, false);
	Fetch(psHurt);
}


//////////////////////////////////////////////////////////////////////////
//
// A minute of somebody who's leaving the city for good.  An officer comes for them, and sees them onto the train.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::PassLeaving(SHurt* psHurt)
{
	if (IsMinutePast(mpcWorld->GetNow(), psHurt->uiUntil))
	{
		TakeAway(psHurt->uiWho);
		return;
	}
	mpcWorld->KeepTo(psHurt->uiWho, PTA_LeaveTown);
	KeepHelper(psHurt);
	if (mpcWorld->GetSteps()->Get(psHurt->uiWho)->uiStep == 0)
	{
		SendHelper(psHurt, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's to see them off is beside them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHurt::IsSeenOff(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = Find(uiWho);
	return (psHurt == NULL) || ((psHurt->uiHelper != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(psHurt->uiHelper)->uiStep != 0) && (mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(psHurt->uiHelper)) <= SEE_OFF_NEAR));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  Whoever's on a stretcher or in a tank isn't in danger.  From a stretcher that's put down anywhere else they've a while again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::Pass(void)
{
	SHurt*	psHurt;
	uint16	uiTask;
	size	ui;

	for (ui = masHurts.NumElements(); ui > 0; ui--)
	{
		psHurt = masHurts.Get(ui - 1);
		uiTask = mpcWorld->GetSteps()->Get(psHurt->uiWho)->sWant.uiTask;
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
			psHurt->uiUntil = (uint16)(mpcWorld->GetNow() + DOWN_MOST);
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
void CPersonHurt::TakeAway(uint16 uiWho)
{
	SHurt*	psHurt;

	psHurt = Find(uiWho);
	if (psHurt == NULL)
	{
		return;
	}
	mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);
	mpcWorld->Stopped(uiWho);
	mpcWorld->GetCreature(uiWho)->uiLife = CLF_Gone;
	psHurt->uiState = HS_Gone;
	psHurt->uiHelper = BEHAVIOUR_NONE;
	psHurt->uiUntil = (uint16)(mpcWorld->GetDay() + mpcWorld->Random(GONE_LEAST, GONE_MOST));
	mpcWorld->GetEstate()->HasGone(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The numbers of those who've died or left, once they've been gone for some days.  How many there are, of no more than uiMost.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonHurt::FindFreed(uint16* puiFreed, uint8 uiMost)
{
	SHurt*	psHurt;
	size	ui;
	uint8	uiFreed;

	uiFreed = 0;
	for (ui = 0; (ui < masHurts.NumElements()) && (uiFreed < uiMost); ui++)
	{
		psHurt = masHurts.Get(ui);
		if ((psHurt->uiState == HS_Gone) && ((int16)(mpcWorld->GetDay() - psHurt->uiUntil) >= 0))
		{
			puiFreed[uiFreed] = psHurt->uiWho;
			uiFreed++;
		}
	}
	return uiFreed;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else has their number from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHurt::BeNew(uint16 uiWho)
{
	size	ui;

	for (ui = masHurts.NumElements(); ui > 0; ui--)
	{
		if (masHurts.Get(ui - 1)->uiWho == uiWho)
		{
			masHurts.RemoveAt(ui - 1);
		}
	}
}

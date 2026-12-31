//////////////////////////////////////////////////////////////////////////
//
// ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
// 
// Copyright (c) 2026 Andrew Paterson
// 
// This file is part of The Codaphela Project: Codaphela ProceduralLib
// 
// Codaphela ProceduralLib is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// Codaphela ProceduralLib is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.
// 
// ** ------------------------------------------------------------------------
//
//////////////////////////////////////////////////////////////////////////
#include "PersonWorld.h"


#define FIGHT_ONE_IN		11		//Of the times that the hot-tempered think with somebody by them whom they don't like.
#define FIGHT_CALM_ONE_IN	100		//The same, for others and somebody they can't abide.
#define FIGHT_DISLIKED		-20		//What the hot-tempered have to think of them, at most.
#define FIGHT_RESTS			4		//Days after one fight, or after they saw one, that they leave it at that.
#define GO_FOR_MOST			8		//Minutes that somebody goes after whom they mean to fight for.
#define GOT_THEM_FAR		1		//The same: how near is near enough.
#define FIGHT_RUNS			65		//Of 100, how often whoever comes off worse runs, when nobody parts them.
#define HURT_MOST			4		//Days.
#define DRAWS_AFTER			2		//Minutes until whoever has a weapon may show it,
#define DRAWS				35		//and of 100, how often they do each minute from then on.
#define PART_AFTER			1		//Minutes until anybody comes to part them,
#define PART_BEFORE			1		//and how long before a fight could be over they get hold of them.
#define PART_FRIEND_FAR		3		//from so far if they're a friend of one of the two,
#define PART_OFFICER_FAR	8		//or so far if they're an officer.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masFights.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::Kill(void)
{
	masFights.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::Write(CFileWriter* pcFile) { return masFights.Write(pcFile); }
bool CPersonFights::Read(CFileReader* pcFile) { return masFights.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonFights::Num(void) const { return masFights.NumElements(); }
SFight* CPersonFights::Get(size uiFight) { return masFights.Get(uiFight); }
bool CPersonFights::IsFighting(uint16 uiWho) { return FindOf(uiWho) != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// The one that they're in, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFight* CPersonFights::FindOf(uint16 uiWho)
{
	SFight*	psFight;
	size	ui;

	for (ui = 0; ui < masFights.NumElements(); ui++)
	{
		psFight = masFights.Get(ui);
		if ((psFight->uiWho == uiWho) || (psFight->uiOther == uiWho))
		{
			return psFight;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The hot-tempered may go for somebody they don't like, and now and then others don't get
// away from somebody they can't abide.  Twice as many do when they've been drinking.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::FindWant(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	int16			iOneIn;
	uint8			ui;
	bool			bHot;

	bHot = (GetScaleSide(mpcWorld->GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second) || mpcWorld->GetGrief()->IsAngryAtIt(uiWho);
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpcWorld->GetTies()->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling > (bHot ? FIGHT_DISLIKED : TIE_AVOIDED)) || !mpcWorld->IsNearby(uiWho, psTie->uiWho) || mpcWorld->IsHome(psTie->uiWho) || !mpcWorld->MayFight(psTie->uiWho) ||
			((psTie->uiReason == CTR_Fight) && ((uint8)(mpcWorld->GetDay() - psTie->uiMet) < FIGHT_RESTS)))
		{
			continue;
		}
		iOneIn = bHot ? FIGHT_ONE_IN : FIGHT_CALM_ONE_IN;
		iOneIn = ((mpcWorld->GetPerson(uiWho)->uiHabits & HABIT_DRANK) != 0) ? (int16)(iOneIn >> 1) : iOneIn;
		if ((mpcWorld->Random(1, iOneIn) == 1) && (mpcWorld->GetCases()->FindOf(uiWho, CS_Sent) == NULL) && mpcWorld->MayFight(uiWho))
		{
			sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Fight, psTie->uiWho);
			KeepStronger(psWant, &sWant);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One goes for another there and then.  False if they've something on their mind that's
// stronger, or it couldn't come to a fight.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::Start(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;

	if (!mpcWorld->MayFight(uiWho) || !mpcWorld->MayFight(uiOther) || (mpcWorld->GetCases()->FindOf(uiWho, CS_Sent) != NULL))
	{
		return false;
	}
	sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Fight, uiOther);
	return mpcWorld->GetSteps()->BreakIn(mpcWorld, uiWho, &sWant) && mpcWorld->GetSteps()->Begin(mpcWorld, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// They go on after them as they move, for a while, and are at them as soon as they're
// near enough.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::GoFor(uint16 uiWho, uint16 uiThem)
{
	SDoing*	psDoing;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	if ((psDoing->uiStep != 0) || (uiThem == BEHAVIOUR_NONE) || ((uint16)(mpcWorld->GetNow() - psDoing->uiBegan) > GO_FOR_MOST))
	{
		return;
	}
	if ((mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(uiThem)) <= GOT_THEM_FAR) && Begin(uiWho, uiThem))
	{
		psDoing->sPlace = mpcWorld->GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);	//Whoever's seen gets there by themselves.
		mpcWorld->GetSteps()->Arrive(uiWho);
		return;
	}
	mpcWorld->GetSteps()->Aim(mpcWorld, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// False if one of them can't, or not yet.  Whoever has no nerve for it is out of it as
// soon as they get the chance.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::Begin(uint16 uiWho, uint16 uiOther)
{
	SFight	sFight;

	if (!mpcWorld->MayFight(uiWho) || !mpcWorld->MayFight(uiOther) || !FightBack(uiOther, uiWho))
	{
		return false;
	}
	sFight.uiWho = uiWho;
	sFight.uiOther = uiOther;
	sFight.uiParts = BEHAVIOUR_NONE;
	sFight.uiBegan = mpcWorld->GetNow();
	sFight.uiDrew = BEHAVIOUR_NONE;
	sFight.uiUntil = (uint16)(mpcWorld->GetNow() + (mpcWorld->HasNerve(uiOther) ? mpcWorld->Random(FIGHT_LEAST + 1, FIGHT_MOST) : mpcWorld->Random(FIGHT_LEAST, FIGHT_LEAST + 2)));
	masFights.Add(&sFight);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they've first to put down what they're at.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::FightBack(uint16 uiWho, uint16 uiAgainst)
{
	SWant	sWant;

	sWant.Init(PTA_FightBack, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Fight, uiAgainst);
	return mpcWorld->GetSteps()->BreakIn(mpcWorld, uiWho, &sWant) && mpcWorld->GetSteps()->Begin(mpcWorld, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::Pass(void)
{
	SFight	sFight;
	size	ui;
	uint8	uiEnd;

	for (ui = masFights.NumElements(); ui > 0; ui--)
	{
		uiEnd = PassFight(masFights.Get(ui - 1));
		if (uiEnd != FE_GoesOn)
		{
			sFight = *masFights.Get(ui - 1);
			masFights.RemoveAt(ui - 1, false);
			Settle(&sFight, uiEnd);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's come of it, an EFightEnd.  It ends when somebody pulls them apart, or when they've had
// enough: one of them runs, or they're both spent.  It's over as well if the police take
// one of them, or once either shows a weapon.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonFights::PassFight(SFight* psFight)
{
	uint16	uiMinutes;

	uiMinutes = (uint16)(mpcWorld->GetNow() - psFight->uiBegan);
	if ((mpcWorld->GetSteps()->Get(psFight->uiWho)->sWant.uiTask != PTA_Fight) || (mpcWorld->GetSteps()->Get(psFight->uiOther)->sWant.uiTask != PTA_FightBack))
	{
		return FE_Broken;
	}
	if ((uiMinutes >= FIGHT_LEAST) && IsParted(psFight))
	{
		return FE_Parted;
	}
	if ((uiMinutes >= DRAWS_AFTER) && !IsParted(psFight) && DrawIn(psFight))
	{
		return (uint8)(mpcWorld->GetWeapons()->Threaten(psFight->uiDrew, GetOtherIn(psFight, psFight->uiDrew)) ? FE_BackedOff : FE_Used);
	}
	if (IsMinutePast(mpcWorld->GetNow(), psFight->uiUntil))
	{
		return FE_Spent;
	}
	CallParter(psFight);
	return FE_GoesOn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of the two has the worse weapon may show it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::DrawIn(SFight* psFight)
{
	uint8	uiFirst;
	uint8	uiSecond;

	uiFirst = mpcWorld->GetWeapons()->Get(psFight->uiWho);
	uiSecond = mpcWorld->GetWeapons()->Get(psFight->uiOther);
	if (((uiFirst == WE_None) && (uiSecond == WE_None)) || (mpcWorld->Random(0, 99) >= DRAWS))
	{
		return false;
	}
	psFight->uiDrew = (uiFirst >= uiSecond) ? psFight->uiWho : psFight->uiOther;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonFights::GetOtherIn(SFight* psFight, uint16 uiWho) { return (uiWho == psFight->uiWho) ? psFight->uiOther : psFight->uiWho; }


//////////////////////////////////////////////////////////////////////////
//
// What comes of one that's over, once neither's in it any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::Settle(SFight* psFight, uint8 uiEnd)
{
	uint16	uiWorse;

	if (uiEnd == FE_Broken)
	{
		return;
	}
	if ((uiEnd == FE_BackedOff) || (uiEnd == FE_Used))
	{
		uiWorse = GetOtherIn(psFight, psFight->uiDrew);
		Win(psFight->uiDrew, uiWorse);
		mpcWorld->Resent(psFight->uiWho, psFight->uiOther, FIGHT_RESENTED, CTR_Fight);
		if ((uiEnd == FE_BackedOff) || !mpcWorld->GetWeapons()->Use(psFight->uiDrew, uiWorse))
		{
			mpcWorld->GetCases()->Add(psFight->uiDrew, uiWorse, (uint8)((mpcWorld->GetWeapons()->Get(psFight->uiDrew) >= WE_Pistol) ? CK_Gun : CK_Fight), true);
			mpcWorld->RunFrom(uiWorse, psFight->uiDrew);
		}
		mpcWorld->GetWeapons()->TakeAim(psFight->uiDrew, uiWorse);
		return;
	}
	uiWorse = HurtOne(psFight->uiWho, psFight->uiOther);
	if (uiEnd == FE_Parted)
	{
		return;
	}
	Win(GetOtherIn(psFight, uiWorse), uiWorse);
	if (mpcWorld->Random(0, 99) < mpcWorld->GetWeapons()->GetBeatenOf())
	{
		mpcWorld->GetWeapons()->Wound(uiWorse, WE_None, GetOtherIn(psFight, uiWorse), 0);
	}
	else if (mpcWorld->Random(0, 99) < FIGHT_RUNS)
	{
		mpcWorld->RunFrom(uiWorse, GetOtherIn(psFight, uiWorse));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's their gangs' as well, if they're of two that are against each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::Win(uint16 uiWho, uint16 uiWorse)
{
	if (mpcWorld->GetFeuds()->IsRivals(mpcWorld->GetGangs()->GetOf(uiWho), mpcWorld->GetGangs()->GetOf(uiWorse)))
	{
		mpcWorld->GetFeuds()->Won(mpcWorld->GetGangs()->GetOf(uiWho), mpcWorld->GetGangs()->GetOf(uiWorse));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody has hold of them.  Until they've been at it for a while they won't be
// held.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFights::IsParted(SFight* psFight)
{
	return (psFight->uiParts != BEHAVIOUR_NONE) && ((uint16)(mpcWorld->GetNow() - psFight->uiBegan) >= FIGHT_LEAST - PART_BEFORE) && (mpcWorld->GetSteps()->Get(psFight->uiParts)->sWant.uiTask == PTA_Part) && (mpcWorld->GetSteps()->Get(psFight->uiParts)->uiStep == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody comes to pull them apart, if anybody near would and nobody has.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFights::CallParter(SFight* psFight)
{
	SWant	sWant;
	uint16	uiParter;

	if ((psFight->uiParts != BEHAVIOUR_NONE) || ((uint16)(mpcWorld->GetNow() - psFight->uiBegan) < PART_AFTER))
	{
		return;
	}
	uiParter = FindParter(psFight->uiWho, psFight->uiOther);
	if (uiParter == BEHAVIOUR_NONE)
	{
		return;
	}
	sWant.Init(PTA_Part, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Fight, psFight->uiWho);
	if (mpcWorld->GetSteps()->BreakIn(mpcWorld, uiParter, &sWant) && mpcWorld->GetSteps()->Begin(mpcWorld, uiParter, &sWant))
	{
		psFight->uiParts = uiParter;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An officer at work, or else a friend of one of the two who isn't timid.
// BEHAVIOUR_NONE if there's neither near.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonFights::FindParter(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;
	uint16			auiWhos[2];
	uint16			uiBy;
	uint16			ui;
	uint8			uiTie;

	auiWhos[0] = uiWho;
	auiWhos[1] = uiOther;
	for (ui = 0; ui < mpcWorld->GetWork()->Num(); ui++)
	{
		uiBy = mpcWorld->GetWork()->Get(ui)->uiWho;
		if ((mpcWorld->GetWork()->Get(ui)->uiDress != PDR_Police) || (uiBy == BEHAVIOUR_NONE) || !mpcWorld->GetWork()->IsWorking(uiBy) || !mpcWorld->MayFight(uiBy) || IsArrestTask(mpcWorld->GetSteps()->Get(uiBy)->sWant.uiTask))
		{
			continue;
		}
		if (mpcWorld->GetDistance(uiBy, mpcWorld->GetPlace(uiBy), mpcWorld->GetPlace(uiWho)) <= PART_OFFICER_FAR)
		{
			return uiBy;
		}
	}
	for (ui = 0; ui < 2; ui++)
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpcWorld->GetTies()->Get(auiWhos[ui], uiTie);
			uiBy = psTie->uiWho;
			if ((uiBy == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || !mpcWorld->MayFight(uiBy) || mpcWorld->IsHome(uiBy) || (GetScaleSide(mpcWorld->GetCreature(uiBy)->uiScales, CSC_Bold) == SS_Second))
			{
				continue;
			}
			if (mpcWorld->GetDistance(uiBy, mpcWorld->GetPlace(uiBy), mpcWorld->GetPlace(uiWho)) <= PART_FRIEND_FAR)
			{
				return uiBy;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Who comes off worse, and may be ill from it.  Whoever began it does as often as not,
// but not against somebody who has no nerve for it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonFights::HurtOne(uint16 uiWho, uint16 uiOther)
{
	SCreature*	psHurt;
	uint16		uiWorse;
	uint8		uiDays;

	uiWorse = (!mpcWorld->HasNerve(uiOther) || (mpcWorld->Random(0, 1) == 1)) ? uiOther : uiWho;
	psHurt = mpcWorld->GetCreature(uiWorse);
	uiDays = (uint8)mpcWorld->Random(0, HURT_MOST);
	psHurt->uiUnwell = (psHurt->uiUnwell > uiDays) ? psHurt->uiUnwell : uiDays;
	mpcWorld->Resent(uiWho, uiOther, FIGHT_RESENTED, CTR_Fight);
	mpcWorld->GetCases()->Add(uiWho, uiOther, CK_Fight, true);
	return uiWorse;
}

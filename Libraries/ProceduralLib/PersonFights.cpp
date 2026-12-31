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
size CPersonWorld::NumFights(void) const { return masFights.NumElements(); }
SFight* CPersonWorld::GetFight(size uiFight) { return masFights.Get(uiFight); }
bool CPersonWorld::IsFighting(uint16 uiWho) { return FindFightOf(uiWho) != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// The one that they're in, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFight* CPersonWorld::FindFightOf(uint16 uiWho)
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
// Whether it could come to a fight with them, as they are now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayFight(uint16 uiWho)
{
	return (GetCreature(uiWho)->uiAge == CAG_Grown) && (GetCreature(uiWho)->uiLife == CLF_Well) && !IsLeftAlone(uiWho) && !IsAsleep(uiWho) && !IsLockedUp(uiWho) && !IsFighting(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The hot-tempered may go for somebody they don't like, and now and then others don't get
// away from somebody they can't abide.  Twice as many do when they've been drinking.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindFight(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	int16			iOneIn;
	uint8			ui;
	bool			bHot;

	bHot = (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second) || IsAngryAtIt(uiWho);
	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling > (bHot ? FIGHT_DISLIKED : TIE_AVOIDED)) || !IsNearby(uiWho, psTie->uiWho) || IsHome(psTie->uiWho) || !MayFight(psTie->uiWho) ||
			((psTie->uiReason == CTR_Fight) && ((uint8)(muiDay - psTie->uiMet) < FIGHT_RESTS)))
		{
			continue;
		}
		iOneIn = bHot ? FIGHT_ONE_IN : FIGHT_CALM_ONE_IN;
		iOneIn = ((GetPerson(uiWho)->uiHabits & HABIT_DRANK) != 0) ? (int16)(iOneIn >> 1) : iOneIn;
		if ((Random(1, iOneIn) == 1) && (FindCaseOf(uiWho, CS_Sent) == NULL) && MayFight(uiWho))
		{
			sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, psTie->uiWho);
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
bool CPersonWorld::StartFight(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;

	if (!MayFight(uiWho) || !MayFight(uiOther) || (FindCaseOf(uiWho, CS_Sent) != NULL))
	{
		return false;
	}
	sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, uiOther);
	return mpSteps->BreakIn(this, uiWho, &sWant) && mpSteps->Begin(this, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// They go on after them as they move, for a while, and are at them as soon as they're
// near enough.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::GoFor(uint16 uiWho, uint16 uiThem)
{
	SDoing*	psDoing;

	psDoing = mpSteps->Get(uiWho);
	if ((psDoing->uiStep != 0) || (uiThem == BEHAVIOUR_NONE) || ((uint16)(muiNow - psDoing->uiBegan) > GO_FOR_MOST))
	{
		return;
	}
	if ((GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiThem)) <= GOT_THEM_FAR) && BeginFight(uiWho, uiThem))
	{
		psDoing->sPlace = GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);	//Whoever's seen gets there by themselves.
		mpSteps->Arrive(uiWho);
		return;
	}
	mpSteps->Aim(this, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// False if one of them can't, or not yet.  Whoever has no nerve for it is out of it as
// soon as they get the chance.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BeginFight(uint16 uiWho, uint16 uiOther)
{
	SFight	sFight;

	if (!MayFight(uiWho) || !MayFight(uiOther) || !FightBack(uiOther, uiWho))
	{
		return false;
	}
	sFight.uiWho = uiWho;
	sFight.uiOther = uiOther;
	sFight.uiParts = BEHAVIOUR_NONE;
	sFight.uiBegan = muiNow;
	sFight.uiDrew = BEHAVIOUR_NONE;
	sFight.uiUntil = (uint16)(muiNow + (HasNerve(uiOther) ? Random(FIGHT_LEAST + 1, FIGHT_MOST) : Random(FIGHT_LEAST, FIGHT_LEAST + 2)));
	masFights.Add(&sFight);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they've first to put down what they're at.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FightBack(uint16 uiWho, uint16 uiAgainst)
{
	SWant	sWant;

	sWant.Init(PTA_FightBack, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, uiAgainst);
	return mpSteps->BreakIn(this, uiWho, &sWant) && mpSteps->Begin(this, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd stand up to somebody who goes for them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasNerve(uint16 uiWho)
{
	return (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) || (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassFights(void)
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
			SettleFight(&sFight, uiEnd);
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
uint8 CPersonWorld::PassFight(SFight* psFight)
{
	uint16	uiMinutes;

	uiMinutes = (uint16)(muiNow - psFight->uiBegan);
	if ((mpSteps->Get(psFight->uiWho)->sWant.uiTask != PTA_Fight) || (mpSteps->Get(psFight->uiOther)->sWant.uiTask != PTA_FightBack))
	{
		return FE_Broken;
	}
	if ((uiMinutes >= FIGHT_LEAST) && IsParted(psFight))
	{
		return FE_Parted;
	}
	if ((uiMinutes >= DRAWS_AFTER) && !IsParted(psFight) && DrawIn(psFight))
	{
		return (uint8)(Threaten(psFight->uiDrew, GetOtherIn(psFight, psFight->uiDrew)) ? FE_BackedOff : FE_Used);
	}
	if (IsMinutePast(muiNow, psFight->uiUntil))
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
bool CPersonWorld::DrawIn(SFight* psFight)
{
	uint8	uiFirst;
	uint8	uiSecond;

	uiFirst = GetWeapon(psFight->uiWho);
	uiSecond = GetWeapon(psFight->uiOther);
	if (((uiFirst == WE_None) && (uiSecond == WE_None)) || (Random(0, 99) >= DRAWS))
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
uint16 CPersonWorld::GetOtherIn(SFight* psFight, uint16 uiWho) { return (uiWho == psFight->uiWho) ? psFight->uiOther : psFight->uiWho; }


//////////////////////////////////////////////////////////////////////////
//
// Of 100 who come off worse, and aren't parted, how many don't get up, for a world where people are badly hurt.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::GetBeatenOf(void) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// What comes of one that's over, once neither's in it any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SettleFight(SFight* psFight, uint8 uiEnd)
{
	uint16	uiWorse;

	if (uiEnd == FE_Broken)
	{
		return;
	}
	if ((uiEnd == FE_BackedOff) || (uiEnd == FE_Used))
	{
		uiWorse = GetOtherIn(psFight, psFight->uiDrew);
		WinFight(psFight->uiDrew, uiWorse);
		Resent(psFight->uiWho, psFight->uiOther, FIGHT_RESENTED, CTR_Fight);
		if ((uiEnd == FE_BackedOff) || !UseWeapon(psFight->uiDrew, uiWorse))
		{
			AddCase(psFight->uiDrew, uiWorse, (uint8)((GetWeapon(psFight->uiDrew) >= WE_Pistol) ? CK_Gun : CK_Fight), true);
			RunFrom(uiWorse, psFight->uiDrew);
		}
		TakeAim(psFight->uiDrew, uiWorse);
		return;
	}
	uiWorse = HurtOne(psFight->uiWho, psFight->uiOther);
	if (uiEnd == FE_Parted)
	{
		return;
	}
	WinFight(GetOtherIn(psFight, uiWorse), uiWorse);
	if (Random(0, 99) < GetBeatenOf())
	{
		Wound(uiWorse, WE_None, GetOtherIn(psFight, uiWorse), 0);
	}
	else if (Random(0, 99) < FIGHT_RUNS)
	{
		RunFrom(uiWorse, GetOtherIn(psFight, uiWorse));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's their gangs' as well, if they're of two that are against each other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WinFight(uint16 uiWho, uint16 uiWorse)
{
	if (IsRivals(GetGangOf(uiWho), GetGangOf(uiWorse)))
	{
		GangWon(GetGangOf(uiWho), GetGangOf(uiWorse));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody has hold of them.  Until they've been at it for a while they won't be
// held.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsParted(SFight* psFight)
{
	return (psFight->uiParts != BEHAVIOUR_NONE) && ((uint16)(muiNow - psFight->uiBegan) >= FIGHT_LEAST - PART_BEFORE) && (mpSteps->Get(psFight->uiParts)->sWant.uiTask == PTA_Part) && (mpSteps->Get(psFight->uiParts)->uiStep == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody comes to pull them apart, if anybody near would and nobody has.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::CallParter(SFight* psFight)
{
	SWant	sWant;
	uint16	uiParter;

	if ((psFight->uiParts != BEHAVIOUR_NONE) || ((uint16)(muiNow - psFight->uiBegan) < PART_AFTER))
	{
		return;
	}
	uiParter = FindParter(psFight->uiWho, psFight->uiOther);
	if (uiParter == BEHAVIOUR_NONE)
	{
		return;
	}
	sWant.Init(PTA_Part, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, psFight->uiWho);
	if (mpSteps->BreakIn(this, uiParter, &sWant) && mpSteps->Begin(this, uiParter, &sWant))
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
uint16 CPersonWorld::FindParter(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;
	uint16			auiWhos[2];
	uint16			uiBy;
	uint16			ui;
	uint8			uiTie;

	auiWhos[0] = uiWho;
	auiWhos[1] = uiOther;
	for (ui = 0; ui < NumPosts(); ui++)
	{
		uiBy = GetPost(ui)->uiWho;
		if ((GetPost(ui)->uiDress != PDR_Police) || (uiBy == BEHAVIOUR_NONE) || !IsWorking(uiBy) || !MayFight(uiBy) || IsArrestTask(mpSteps->Get(uiBy)->sWant.uiTask))
		{
			continue;
		}
		if (GetDistance(uiBy, GetPlace(uiBy), GetPlace(uiWho)) <= PART_OFFICER_FAR)
		{
			return uiBy;
		}
	}
	for (ui = 0; ui < 2; ui++)
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTie = mpTies->Get(auiWhos[ui], uiTie);
			uiBy = psTie->uiWho;
			if ((uiBy == BEHAVIOUR_NONE) || (psTie->iFeeling < TIE_LIKED) || !MayFight(uiBy) || IsHome(uiBy) || (GetScaleSide(GetCreature(uiBy)->uiScales, CSC_Bold) == SS_Second))
			{
				continue;
			}
			if (GetDistance(uiBy, GetPlace(uiBy), GetPlace(uiWho)) <= PART_FRIEND_FAR)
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
uint16 CPersonWorld::HurtOne(uint16 uiWho, uint16 uiOther)
{
	SCreature*	psHurt;
	uint16		uiWorse;
	uint8		uiDays;

	uiWorse = (!HasNerve(uiOther) || (Random(0, 1) == 1)) ? uiOther : uiWho;
	psHurt = GetCreature(uiWorse);
	uiDays = (uint8)Random(0, HURT_MOST);
	psHurt->uiUnwell = (psHurt->uiUnwell > uiDays) ? psHurt->uiUnwell : uiDays;
	Resent(uiWho, uiOther, FIGHT_RESENTED, CTR_Fight);
	AddCase(uiWho, uiOther, CK_Fight, true);
	return uiWorse;
}


//////////////////////////////////////////////////////////////////////////
//
// They've had enough.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::RunFrom(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;

	sWant.Init(CTA_Leave, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, CN_Safety, uiOther);
	if (mpSteps->BreakIn(this, uiWho, &sWant))
	{
		mpSteps->Begin(this, uiWho, &sWant);
	}
}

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


#define STEAL_STRENGTH		170
#define TELL_STRENGTH		175
#define FIGHT_STRENGTH		220
#define POLICE_STRENGTH		255		//Enough over the last to break in on it.
#define STEAL_ONE_IN		4000		//Of the times that one who's crooked and out thinks of what to do.
#define STEAL_POOR_ONE_IN	60		//The same, if there's nothing left at home.
#define STEAL_LEAST			15
#define STEAL_MOST			60
#define NOTICED_CHANCE		55		//Of 100, by whom it was taken from.
#define FIGHT_ONE_IN		12		//Of the times that they think with somebody by them whom they can't abide.
#define FIGHT_CALM_ONE_IN	200		//The same, for those who aren't hot-tempered.
#define HURT_MOST			4		//Days.
#define STEAL_RESENTED		-70
#define FIGHT_RESENTED		-30
#define SEEN_RESENTED		-15
#define POOR				12
#define SEEN_MOST			30		//Minutes in which whoever saw it tells the police, or lets it be,
#define SEND_MOST			60		//that the police look for one of their own to send,
#define CHASE_MOST			240		//and that they're after somebody for.
#define OFFICER_FAR			120		//Minutes.
#define FLEE_FAR			8
#define CATCH_FAR			1
#define FLEE_AT_ONCE		3		//All but one time in one more than this.
#define HELD_LEAST			(4 * 60)
#define HELD_MOST			(10 * 60)
#define FINE				40		//For somebody there's no cell for.
#define BEHELD_ON_WAY		1		//The step of PTA_BeHeld that's the way to the cell.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::NumCases(void) { return (uint8)masCases.NumElements(); }
SCase* CPersonWorld::GetCase(uint8 uiCase) { return masCases.Get(uiCase); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody's done that has got as far as that, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCase* CPersonWorld::FindCaseOf(uint16 uiWho, uint8 uiState)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == uiState))
		{
			return psCase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// In a cell, and not on the way there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLockedUp(uint16 uiWho)
{
	return (mpSteps->Get(uiWho)->sWant.uiTask == PTA_BeHeld) && (mpSteps->Get(uiWho)->uiStep > BEHELD_ON_WAY);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been caught does nothing but what they're told, an officer who's sent goes
// after whom they're sent for, and one who sees an officer coming runs, though not always
// at once.  False if the police have nothing to do with them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindPolice(uint16 uiWho, SWant* psWant)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == CS_Caught))
		{
			psWant->Init(PTA_BeHeld, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psCase->uiOfficer);
			return true;
		}
		if ((psCase->uiOfficer == uiWho) && ((psCase->uiState == CS_Sent) || IsArrestTask(mpSteps->Get(uiWho)->sWant.uiTask)))
		{
			psWant->Init((uint16)(IsIdle(uiWho) ? PTA_ArrestIdly : PTA_Arrest), POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Wanted, psCase->uiWho);
			return true;
		}
		if ((psCase->uiWho == uiWho) && IsComingFor(psCase) && (Random(0, FLEE_AT_ONCE) != 0))
		{
			psWant->Init(CTA_Leave, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, CN_Safety, psCase->uiOfficer);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever it's about can see an officer coming for them, and could run.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsComingFor(SCase* psCase)
{
	return (psCase->uiState == CS_Sent) && IsArrestTask(mpSteps->Get(psCase->uiOfficer)->sWant.uiTask) && !IsAsleep(psCase->uiWho) && !IsHome(psCase->uiWho) &&
		(GetDistance(psCase->uiWho, GetPlace(psCase->uiWho), GetPlace(psCase->uiOfficer)) <= FLEE_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// The few who wouldn't run for anything.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsIdle(uint16 uiWho)
{
	return (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Lively) == SS_Second) && (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Driven) == SS_Second);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the police are the next thing on somebody's mind, and they aren't seeing to it
// yet: they don't wait until they'd think again.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsCalled(uint16 uiWho)
{
	SCase*	psCase;
	uint16	uiTask;
	uint8	ui;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if (((psCase->uiOfficer == uiWho) && (psCase->uiState == CS_Sent) && !IsArrestTask(uiTask)) ||
			((psCase->uiWho == uiWho) && (psCase->uiState == CS_Caught) && (uiTask != PTA_BeHeld)) ||
			((psCase->uiWho == uiWho) && (uiTask != CTA_Leave) && IsComingFor(psCase)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who's after somebody goes on after them as they move, and has them as soon
// as they're by them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Chase(uint16 uiWho)
{
	SDoing*	psDoing;
	uint16	uiThem;

	psDoing = mpSteps->Get(uiWho);
	uiThem = psDoing->sWant.sReason.uiWho;
	if (!IsArrestTask(psDoing->sWant.uiTask) || (psDoing->uiStep != 0) || (uiThem == BEHAVIOUR_NONE) || (FindCaseOf(uiThem, CS_Sent) == NULL))
	{
		return;
	}
	if ((GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiThem)) <= CATCH_FAR) && Catch(uiWho, uiThem))
	{
		mpSteps->Arrive(uiWho);
		return;
	}
	mpSteps->Aim(this, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What a grown person does that they could be taken up for, or tells of when they've
// seen it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindTrouble(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		if ((GetCase(ui)->uiTells == uiWho) && (GetCase(ui)->uiState == CS_Seen))
		{
			sWant.Init(PTA_TellPolice, TELL_STRENGTH, ITEM_NONE, BL_Duty, PDU_Tell, GetCase(ui)->uiWho);
			KeepStronger(psWant, &sWant);
		}
	}
	if ((GetCreature(uiWho)->uiAge != CAG_Grown) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiUnwell != 0) || IsAsleep(uiWho) || IsHome(uiWho))
	{
		return;
	}
	FindFight(uiWho, psWant);
	FindTheft(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// One who's crooked takes a chance now and then, and more often with nothing left at
// home.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindTheft(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint16	uiFrom;
	int16	iOneIn;

	if ((GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest) != SS_Second) || IsWorking(uiWho))
	{
		return;
	}
	iOneIn = (GetHouseholdOf(uiWho)->iMoney < POOR) ? STEAL_POOR_ONE_IN : STEAL_ONE_IN;
	if (Random(1, iOneIn) != 1)
	{
		return;
	}
	uiFrom = FindVictim(uiWho);
	if (uiFrom != BEHAVIOUR_NONE)
	{
		sWant.Init(PTA_Steal, STEAL_STRENGTH, ITEM_NONE, BL_Duty, PDU_Chance, uiFrom);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The hot-tempered don't always get away from somebody they can't abide.  Twice as many
// don't when they've been drinking.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindFight(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	int16			iOneIn;
	uint8			ui;

	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = mpTies->Get(uiWho, ui);
		if ((psTie->uiWho == BEHAVIOUR_NONE) || (psTie->iFeeling > TIE_AVOIDED) || !IsNearby(uiWho, psTie->uiWho) || (GetCreature(psTie->uiWho)->uiAge != CAG_Grown) || IsAsleep(psTie->uiWho) || IsHome(psTie->uiWho))
		{
			continue;
		}
		iOneIn = (GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm) == SS_Second) ? FIGHT_ONE_IN : FIGHT_CALM_ONE_IN;
		iOneIn = ((GetPerson(uiWho)->uiHabits & HABIT_DRANK) != 0) ? (int16)(iOneIn >> 1) : iOneIn;
		if ((Random(1, iOneIn) == 1) && (FindCaseOf(uiWho, CS_Sent) == NULL))
		{
			sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, psTie->uiWho);
			KeepStronger(psWant, &sWant);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One goes for another there and then.  False if they've something on their mind that's stronger, or either isn't grown.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::StartFight(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;

	if ((GetCreature(uiWho)->uiAge != CAG_Grown) || (GetCreature(uiOther)->uiAge != CAG_Grown) || (FindCaseOf(uiWho, CS_Sent) != NULL))
	{
		return false;
	}
	sWant.Init(PTA_Fight, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Chance, uiOther);
	return mpSteps->BreakIn(this, uiWho, &sWant) && mpSteps->Begin(this, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoTrouble(uint16 uiWho, const STaskStep* psStep)
{
	uint16	uiThem;

	uiThem = GetThem(uiWho);
	if (psStep->uiAct == PAC_Tell)
	{
		Tell(uiWho);
		return true;
	}
	if ((psStep->uiAct == PAC_Catch) && (uiThem != BEHAVIOUR_NONE) && (FindCaseOf(uiThem, CS_Caught) != NULL))
	{
		return true;  //On the way.
	}
	if ((uiThem == BEHAVIOUR_NONE) || !IsNearby(uiWho, uiThem))
	{
		return false;  //They've gone.
	}
	switch (psStep->uiAct)
	{
	case PAC_Steal:
		return Steal(uiWho, uiThem);
	case PAC_Hit:
		return Hit(uiWho, uiThem);
	case PAC_Fought:
		HurtOne(uiWho, uiThem);
		return true;
	case PAC_Catch:
		return Catch(uiWho, uiThem);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They think that much less of somebody, whom they may not have known before.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Resent(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason)
{
	if (mpTies->Find(uiWho, uiOther) == NULL)
	{
		mpTies->Add(uiWho, uiOther, PTI_Neighbour, iBy, uiReason, muiDay);
	}
	else
	{
		mpTies->Change(uiWho, uiOther, iBy, uiReason, muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they've on them.  Whoever's robbed doesn't always notice.  False if there was
// nothing to take.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Steal(uint16 uiWho, uint16 uiFrom)
{
	uint16	uiMoney;
	int32	iTheirs;

	if (GetPerson(uiFrom)->uiHousehold == BEHAVIOUR_NONE)
	{
		return false;
	}
	iTheirs = GetHouseholdOf(uiFrom)->iMoney;
	uiMoney = (uint16)Random(STEAL_LEAST, STEAL_MOST);
	uiMoney = (iTheirs < (int32)uiMoney) ? (uint16)((iTheirs > 0) ? iTheirs : 0) : uiMoney;
	if ((uiMoney == 0) || !mpHouseholds->Spend(GetPerson(uiFrom)->uiHousehold, uiMoney))
	{
		return false;
	}
	mpHouseholds->Earn(GetPerson(uiWho)->uiHousehold, uiMoney);
	AddCase(uiWho, uiFrom, CK_Theft, Random(0, 99) < NOTICED_CHANCE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hit hits back if they're bold or hot-tempered, and gets away if they aren't.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Hit(uint16 uiWho, uint16 uiOther)
{
	SWant	sWant;
	bool	bStays;

	if (GetCreature(uiOther)->uiAge != CAG_Grown)
	{
		return false;
	}
	bStays = (GetScaleSide(GetCreature(uiOther)->uiScales, CSC_Bold) == SS_First) || (GetScaleSide(GetCreature(uiOther)->uiScales, CSC_Calm) == SS_Second);
	sWant.Init(bStays ? (uint16)PTA_FightBack : (uint16)CTA_Leave, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, (uint8)(bStays ? (uint8)PDU_Chance : (uint8)CN_Safety), uiWho);
	if ((mpSteps->Get(uiOther)->sWant.uiTask != PTA_Fight) && mpSteps->BreakIn(this, uiOther, &sWant))
	{
		mpSteps->Begin(this, uiOther, &sWant);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever began it comes off worse as often as not.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HurtOne(uint16 uiWho, uint16 uiOther)
{
	SCreature*	psHurt;
	uint8		uiDays;

	psHurt = GetCreature((Random(0, 1) == 0) ? uiWho : uiOther);
	uiDays = (uint8)Random(0, HURT_MOST);
	psHurt->uiUnwell = (psHurt->uiUnwell > uiDays) ? psHurt->uiUnwell : uiDays;
	Resent(uiWho, uiOther, FIGHT_RESENTED, CTR_Fight);
	AddCase(uiWho, uiOther, CK_Fight, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever it was done to thinks the worse of them if they noticed, and whoever else saw
// it a little.  One of the two tells the police, unless they're crooked themselves or
// fond of who did it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddCase(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, bool bNoticed)
{
	SCase	sCase;
	uint16	uiWitness;

	TroubleAt(GetPlace(uiWho), uiKind);
	uiWitness = FindWitness(uiWho, uiAgainst);
	if (bNoticed)
	{
		Resent(uiAgainst, uiWho, (int8)((uiKind == CK_Theft) ? STEAL_RESENTED : FIGHT_RESENTED), (uint8)((uiKind == CK_Theft) ? (uint8)PTR_Stole : (uint8)CTR_Fight));
	}
	if (uiWitness != BEHAVIOUR_NONE)
	{
		Resent(uiWitness, uiWho, SEEN_RESENTED, (uint8)((uiKind == CK_Theft) ? (uint8)PTR_Stole : (uint8)CTR_Fight));
	}

	sCase.uiWho = uiWho;
	sCase.uiAgainst = uiAgainst;
	sCase.uiTells = (uint16)((bNoticed && (GetScaleSide(GetPerson(uiAgainst)->uiScales, PSC_Honest) != SS_Second)) ? uiAgainst : uiWitness);
	sCase.uiOfficer = BEHAVIOUR_NONE;
	sCase.sPlace = GetPlace(uiWho);
	sCase.uiUntil = (uint16)(muiNow + SEEN_MOST);
	sCase.uiKind = uiKind;
	sCase.uiState = CS_Seen;
	if ((sCase.uiTells == BEHAVIOUR_NONE) || (NumCases() >= CASES_MOST) || (mpTies->GetFeeling(sCase.uiTells, uiWho) >= TIE_LIKED))
	{
		return;
	}
	if ((sCase.uiTells == uiAgainst) || (GetScaleSide(GetPerson(sCase.uiTells)->uiScales, PSC_Honest) != SS_Second))
	{
		masCases.Add(&sCase);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A theft or a fight, by its ECaseKind, that places may be known for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::TroubleAt(SPlace sPlace, uint8 uiKind)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The police know of what they saw.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Tell(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiTells == uiWho) && (psCase->uiState == CS_Seen))
		{
			psCase->uiState = CS_Told;
			psCase->uiUntil = (uint16)(muiNow + SEND_MOST);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the police who's at work and isn't after somebody already, or
// BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindOfficer(SCase* psCase)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiNearest;
	uint16	uiFar;
	uint16	ui;
	uint8	uiCase;
	bool	bBusy;

	uiFound = BEHAVIOUR_NONE;
	uiNearest = OFFICER_FAR + 1;
	for (ui = 0; ui < NumPosts(); ui++)
	{
		psPost = GetPost(ui);
		if ((psPost->uiDress != PDR_Police) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psCase->uiWho) || !IsWorking(psPost->uiWho))
		{
			continue;
		}
		bBusy = false;
		for (uiCase = 0; uiCase < NumCases(); uiCase++)
		{
			bBusy = bBusy || ((GetCase(uiCase)->uiOfficer == psPost->uiWho) && (GetCase(uiCase)->uiState != CS_Caught));
		}
		uiFar = GetDistance(psPost->uiWho, GetPlace(psPost->uiWho), GetPlace(psCase->uiWho));
		if (!bBusy && (uiFar < uiNearest))
		{
			uiFound = psPost->uiWho;
			uiNearest = uiFar;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Into a cell for some hours, or fined on the spot if there's none.  The day's work isn't
// counted against the officer.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Catch(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;

	psCase = FindCaseOf(uiWho, CS_Sent);
	if (psCase == NULL)
	{
		return false;
	}
	GetPerson(uiOfficer)->uiAtPost = muiNow;
	if (!FindCell(uiWho, &psCase->sPlace))
	{
		mpHouseholds->Spend(GetPerson(uiWho)->uiHousehold, FINE);
		masCases.RemoveAt((size)(psCase - masCases.Get(0)));
		return false;
	}
	psCase->uiState = CS_Caught;
	psCase->uiUntil = (uint16)(muiNow + GetDistance(uiWho, GetPlace(uiWho), psCase->sPlace) + Random(HELD_LEAST, HELD_MOST));
	Decide(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute: somebody's sent for what the police have been told of, and what's gone on
// too long is over.  Whoever's in a cell is let go.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassCases(void)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); )
	{
		psCase = GetCase(ui);
		if (IsMinutePast(muiNow, psCase->uiUntil))
		{
			masCases.RemoveAt(ui);
			continue;
		}
		if (psCase->uiState == CS_Told)
		{
			psCase->uiOfficer = FindOfficer(psCase);
			if (psCase->uiOfficer != BEHAVIOUR_NONE)
			{
				psCase->uiState = CS_Sent;
				psCase->uiUntil = (uint16)(muiNow + CHASE_MOST);
			}
		}
		ui++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody near who isn't one of theirs, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindVictim(uint16 uiWho)
{
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else who's near enough to have seen what one did to another, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindWitness(uint16 uiWho, uint16 uiAgainst)
{
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's to be held, by the town.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindCell(uint16 uiWho, SPlace* psDest)
{
	return false;
}

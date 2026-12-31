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
#define STEAL_ONE_IN		4000		//Of the times that one who's crooked and out thinks of what to do.
#define STEAL_POOR_ONE_IN	60		//The same, if there's nothing left at home.
#define STEAL_LEAST			15
#define STEAL_MOST			60
#define NOTICED_CHANCE		55		//Of 100, by whom it was taken from.
#define STEAL_RESENTED		-70
#define SEEN_RESENTED		-15
#define POOR				12
#define SEEN_MOST			60		//Minutes in which whoever saw it gets to a telephone and tells the police, or lets it be,
#define SEND_MOST			60		//that the police look for one of their own to send,
#define SEND_MOST_VIOLENT	1440	//or after whoever nearly killed somebody or did, or had a gun out,
#define CHASE_MOST			240		//and that they're after somebody for.
#define OFFICER_FAR			120		//Minutes.
#define OFFICER_FAR_VIOLENT	360
#define FLEE_FAR			8
#define CATCH_FAR			1
#define FLEE_AT_ONCE		3		//All but one time in one more than this.
#define FINE				40		//For somebody who isn't held,
#define FINE_DEFENCE		120		//and for whoever shot a robber.
#define FETCH_EACH			5			//Minutes between looking for somebody to bring those who wait to the prison,
#define FETCH_SETS_OUT		20			//that whoever it is has to set out,
#define FETCH_MOST			600			//and that all of it may take.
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
// In a cell or in prison, and not on the way there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLockedUp(uint16 uiWho)
{
	return IsInPrison(uiWho) || ((mpSteps->Get(uiWho)->sWant.uiTask == PTA_BeHeld) && (mpSteps->Get(uiWho)->uiStep > BEHELD_ON_WAY));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been caught, or is in prison, does nothing but what they're told, an officer who's sent goes
// after whom they're sent for, and one who sees an officer coming runs, though not always
// at once.  False if the police have nothing to do with them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindPolice(uint16 uiWho, SWant* psWant)
{
	SPrisoner*	psPrisoner;
	SCase*		psCase;
	uint8		ui;

	psPrisoner = FindPrisoner(uiWho);
	if (psPrisoner != NULL)
	{
		psWant->Init(GetPrisonTask(psPrisoner), POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psPrisoner->uiVisitor);
		return true;
	}
	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == CS_Caught))
		{
			psWant->Init(PTA_BeHeld, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psCase->uiOfficer);
			return true;
		}
		if (FindStand(psCase, uiWho, psWant))
		{
			return true;
		}
		if ((psCase->uiOfficer == uiWho) && ((psCase->uiState == CS_Sent) || ((psCase->uiState == CS_Caught) && (psCase->uiMove == CM_Fetched)) || IsArrestTask(mpSteps->Get(uiWho)->sWant.uiTask)))
		{
			psWant->Init((uint16)((IsIdle(uiWho) || (GetPerson(uiWho)->uiDress == PDR_Enforcer)) ? PTA_ArrestIdly : PTA_Arrest), POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Wanted, psCase->uiWho);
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
	return (psCase->uiState == CS_Sent) && (psCase->uiStand == SO_None) && !IsHeavyWeapon(GetWeapon(psCase->uiWho)) && IsArrestTask(mpSteps->Get(psCase->uiOfficer)->sWant.uiTask) && !IsAsleep(psCase->uiWho) && !IsHome(psCase->uiWho) &&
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
	SWant	sWant;
	uint16	uiTask;
	uint8	ui;

	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if (FindStand(psCase, uiWho, &sWant))
		{
			return sWant.uiTask != uiTask;
		}
		if (((psCase->uiOfficer == uiWho) && ((psCase->uiState == CS_Sent) || ((psCase->uiState == CS_Caught) && (psCase->uiMove == CM_Fetched))) && !IsArrestTask(uiTask)) ||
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
// as they're by them.  So does whoever goes for somebody to fight them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Chase(uint16 uiWho)
{
	SDoing*	psDoing;
	uint16	uiThem;

	psDoing = mpSteps->Get(uiWho);
	uiThem = psDoing->sWant.sReason.uiWho;
	if (psDoing->sWant.uiTask == PTA_Fight)
	{
		GoFor(uiWho, uiThem);
		return;
	}
	if ((psDoing->sWant.uiTask == PTA_Mug) || (psDoing->sWant.uiTask == PTA_Avenge))
	{
		Stalk(uiWho);
		return;
	}
	if (psDoing->sWant.uiTask == PTA_RunAfter)
	{
		RunAfter(uiWho);
		return;
	}
	if (!IsArrestTask(psDoing->sWant.uiTask) || (psDoing->uiStep != 0) || (uiThem == BEHAVIOUR_NONE) || (FindCaseOf(uiThem, CS_Sent) == NULL))
	{
		return;
	}
	if ((GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiThem)) <= CATCH_FAR) && Catch(uiWho, uiThem))
	{
		psDoing->sPlace = GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);	//Whoever's seen gets there by themselves.
		mpSteps->Arrive(uiWho);
		return;
	}
	FireRubber(uiWho, uiThem);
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
	if (psStep->uiAct == PAC_Ask)
	{
		return Ask(uiWho);
	}
	if ((psStep->uiAct == PAC_Catch) && (uiThem != BEHAVIOUR_NONE) && (FindCaseOf(uiThem, CS_Caught) != NULL))
	{
		return (FindCaseOf(uiThem, CS_Caught)->uiMove != CM_Fetched) || BeginMove(FindCaseOf(uiThem, CS_Caught));		//They may be on the way already.
	}
	if ((psStep->uiAct == PAC_Hit) && IsFighting(uiWho))
	{
		return true;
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
		return BeginFight(uiWho, uiThem);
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
// Some of the cash they've on them.  Whoever's robbed doesn't always notice.  False if there was
// nothing to take.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Steal(uint16 uiWho, uint16 uiFrom)
{
	uint16	uiMoney;

	if (GetPerson(uiFrom)->uiHousehold == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiMoney = mpHouseholds->Rob(GetPerson(uiFrom)->uiHousehold, uiFrom, (uint16)Random(STEAL_LEAST, STEAL_MOST));
	if (uiMoney == 0)
	{
		return false;
	}
	EarnCash(uiWho, uiMoney, MW_Person);
	AddCase(uiWho, uiFrom, CK_Theft, Random(0, 99) < NOTICED_CHANCE);
	return true;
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
	uint16	uiWitness;

	if ((uiKind == CK_Fight) && HasCaseAgainst(uiAgainst, uiWho))
	{
		return;		//They only stood up to whoever robbed them.
	}
	TroubleAt(GetPlace(uiWho), uiKind);
	uiWitness = FindWitness(uiWho, uiAgainst);
	if (bNoticed)
	{
		Resent(uiAgainst, uiWho, (int8)((uiKind != CK_Fight) ? STEAL_RESENTED : FIGHT_RESENTED), (uint8)((uiKind != CK_Fight) ? (uint8)PTR_Stole : (uint8)CTR_Fight));
	}
	if (uiWitness != BEHAVIOUR_NONE)
	{
		Resent(uiWitness, uiWho, SEEN_RESENTED, (uint8)((uiKind != CK_Fight) ? (uint8)PTR_Stole : (uint8)CTR_Fight));
	}
	AddReport(uiWho, uiAgainst, uiKind, (uint16)((bNoticed && (GetScaleSide(GetPerson(uiAgainst)->uiScales, PSC_Honest) != SS_Second)) ? uiAgainst : uiWitness));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::MakeCase(SCase* psDest, uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells)
{
	memset(psDest, 0, sizeof(SCase));
	psDest->uiWho = uiWho;
	psDest->uiAgainst = uiAgainst;
	psDest->uiTells = uiTells;
	psDest->uiOfficer = BEHAVIOUR_NONE;
	psDest->sPlace = GetPlace(uiWho);
	psDest->uiUntil = (uint16)(muiNow + SEEN_MOST);
	psDest->uiKind = uiKind;
	psDest->uiState = CS_Seen;
	psDest->uiMove = CM_None;
	psDest->uiEnforcer = BEHAVIOUR_NONE;
	psDest->uiStand = SO_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever knows of it means to tell the police, unless they're crooked or fond of who did it, or too frightened of the gang they're in.  False if nobody
// will.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::AddReport(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells)
{
	SCase	sCase;

	if ((uiTells == BEHAVIOUR_NONE) || (NumCases() >= CASES_MOST) || (mpTies->GetFeeling(uiTells, uiWho) >= TIE_LIKED))
	{
		return false;
	}
	if ((uiTells != uiAgainst) && ((GetScaleSide(GetPerson(uiTells)->uiScales, PSC_Honest) == SS_Second) || IsKeptQuiet(uiTells, uiWho)))
	{
		return false;
	}
	MakeCase(&sCase, uiWho, uiAgainst, uiKind, uiTells);
	masCases.Add(&sCase);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that the police know of already.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddTold(uint16 uiWho, uint16 uiAgainst, uint8 uiKind)
{
	SCase	sCase;

	if (NumCases() >= CASES_MOST)
	{
		return;
	}
	MakeCase(&sCase, uiWho, uiAgainst, uiKind, BEHAVIOUR_NONE);
	sCase.uiState = CS_Told;
	sCase.uiUntil = (uint16)(muiNow + SEND_MOST_VIOLENT);
	masCases.Add(&sCase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::DropCase(SCase* psCase) { masCases.RemoveAt((size)(psCase - masCases.Get(0))); }


//////////////////////////////////////////////////////////////////////////
//
// What was only a wounding until now is a killing.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::DiedOfIt(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiAgainst == uiWho) && (psCase->uiKind == CK_Wounding) && (psCase->uiState < CS_Caught))
		{
			psCase->uiKind = CK_Killing;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the police know, or are about to, of something that one has just done to the other.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::HasCaseAgainst(uint16 uiWho, uint16 uiAgainst)
{
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		if ((GetCase(ui)->uiWho == uiWho) && (GetCase(ui)->uiAgainst == uiAgainst) && (GetCase(ui)->uiKind != CK_Fight))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What was done there, by its ECaseKind, that places may be known for.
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
			psCase->uiUntil = (uint16)(muiNow + (IsViolentCase(psCase) ? SEND_MOST_VIOLENT : SEND_MOST));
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

	uiFound = BEHAVIOUR_NONE;
	uiNearest = (uint16)((IsViolentCase(psCase) ? OFFICER_FAR_VIOLENT : OFFICER_FAR) + 1);
	for (ui = 0; ui < NumPosts(); ui++)
	{
		psPost = GetPost(ui);
		if ((psPost->uiDress != PDR_Police) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psCase->uiWho) || !IsWorking(psPost->uiWho))
		{
			continue;
		}
		uiFar = GetComing(psPost->uiWho, GetPlace(psCase->uiWho));
		if (!IsOnCase(psPost->uiWho) && !GetHurt()->IsHelping(psPost->uiWho) && (uiFar < uiNearest))
		{
			uiFound = psPost->uiWho;
			uiNearest = uiFar;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're after somebody, and don't have them yet.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsOnCase(uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		if ((GetCase(ui)->uiOfficer == uiWho) && (GetCase(ui)->uiState != CS_Caught))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're so ill that they wait for an ambulance, or are in it or in a ward, or are badly hurt.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsInCare(uint16 uiWho)
{
	uint16	uiTask;

	if (GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return true;
	}
	uiTask = mpSteps->Get(uiWho)->sWant.uiTask;
	return IsAwaitingAmbulanceTask(uiTask) || (uiTask == PTA_BeCarried) || (uiTask == PTA_LieInWard);
}


//////////////////////////////////////////////////////////////////////////
//
// Into a cell for some hours or to prison for some days, or fined on the spot if there's nowhere, if it's no more than that, or if they're
// that ill.  What they've stolen and still have is found.  The day's work isn't counted against the officer.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::Catch(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;

	if ((FindCaseOf(uiWho, CS_Sent) != NULL) && LooksAway(uiOfficer, uiWho))
	{
		GetPerson(uiOfficer)->uiAtPost = muiNow;
		psCase = FindCaseOf(uiWho, CS_Sent);
		EndStand(psCase);
		DropCase(psCase);
		return false;
	}
	if ((FindCaseOf(uiWho, CS_Sent) == NULL) || !MayBeCaught(uiWho) || Resists(uiOfficer, uiWho))
	{
		return false;
	}
	psCase = FindCaseOf(uiWho, CS_Sent);
	if (psCase == NULL)
	{
		return false;
	}
	EndStand(psCase);
	GetPerson(uiOfficer)->uiAtPost = muiNow;
	GiveBackStolen(uiWho, false);
	TakeWeapons(uiWho, psCase->uiKind);
	if (!Sentence(psCase))
	{
		PayFor(uiWho, (uint16)((psCase->uiKind == CK_Defence) ? FINE_DEFENCE : FINE), MW_City);
		masCases.RemoveAt((size)(psCase - masCases.Get(0)));
		return false;
	}
	psCase->uiState = CS_Caught;
	Decide(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Not while a town has them where nobody can get hold of them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::MayBeCaught(uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Once a minute: somebody's sent for what the police have been told of, and what's gone on
// too long is over.  Whoever's in a cell is let go, or stays if it's a prison's.  Anything else that somebody who's been caught did is seen to along with that, and
// nobody's sent for them again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassCases(void)
{
	SCase*	psCase;
	SCase	sCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); )
	{
		psCase = GetCase(ui);
		if (IsWaitedFor(psCase))
		{
			ui++;
			continue;
		}
		if ((psCase->uiState == CS_Sent) && (GetCreature(psCase->uiOfficer)->uiLife != CLF_Well))
		{
			HandBack(psCase);
		}
		if (IsMinutePast(muiNow, psCase->uiUntil))
		{
			masCases.RemoveAt(ui);
			continue;
		}
		if ((psCase->uiState == CS_Caught) && (psCase->uiMove != CM_None) && IsLockedUp(psCase->uiWho))
		{
			PassMove(psCase);
		}
		else if ((psCase->uiState == CS_Caught) && (psCase->uiDays != 0) && (psCase->uiMove == CM_None) && IsLockedUp(psCase->uiWho))
		{
			sCase = *psCase;
			masCases.RemoveAt(ui);
			GoInside(&sCase);
			continue;
		}
		if (((psCase->uiState == CS_Told) || (psCase->uiState == CS_Sent)) && ((FindCaseOf(psCase->uiWho, CS_Caught) != NULL) || IsInPrison(psCase->uiWho)))
		{
			AddRecord(psCase->uiWho, psCase->uiKind);
			masCases.RemoveAt(ui);
			continue;
		}
		if ((psCase->uiState == CS_Told) && !IsLaidLow(psCase) && IsLawKept(psCase->sPlace, psCase->uiKind))
		{
			psCase->uiOfficer = FindOfficer(psCase);
			if (psCase->uiOfficer != BEHAVIOUR_NONE)
			{
				DressForDuty(psCase->uiOfficer);
				psCase->uiState = CS_Sent;
				psCase->uiUntil = (psCase->uiStand == SO_None) ? (uint16)(muiNow + CHASE_MOST) : psCase->uiUntil;
			}
		}
		ui++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever was sent can't go on with it, so it's for somebody else of the police.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HandBack(SCase* psCase)
{
	psCase->uiOfficer = BEHAVIOUR_NONE;
	psCase->uiState = CS_Told;
	if (psCase->uiStand == SO_None)
	{
		psCase->uiUntil = (uint16)(muiNow + (IsViolentCase(psCase) ? SEND_MOST_VIOLENT : SEND_MOST));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an officer could bring somebody all the way there, by the town, and who with a car could fetch them from a cell to take them.
// BEHAVIOUR_NONE if nobody can now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::CanBringThere(uint16, SPlace) { return true; }
uint16 CPersonWorld::FindFetcher(SPlace) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody in a cell who's to go to prison.  Another officer's looked for if the one who should doesn't come.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassMove(SCase* psCase)
{
	uint16	uiOfficer;

	if (psCase->uiMove == CM_Fetched)
	{
		psCase->uiWaited = (uint8)(IsArrestTask(mpSteps->Get(psCase->uiOfficer)->sWant.uiTask) ? 0 : psCase->uiWaited + 1);
		if (psCase->uiWaited >= FETCH_SETS_OUT)
		{
			psCase->uiMove = CM_Waits;
			psCase->uiOfficer = BEHAVIOUR_NONE;
		}
		return;
	}
	uiOfficer = ((muiMinute % FETCH_EACH) == 0) ? FindFetcher(GetPlace(psCase->uiWho)) : (uint16)BEHAVIOUR_NONE;
	if (uiOfficer == BEHAVIOUR_NONE)
	{
		return;
	}
	psCase->uiOfficer = uiOfficer;
	psCase->uiMove = CM_Fetched;
	psCase->uiWaited = 0;
	psCase->uiUntil = (uint16)(muiNow + FETCH_MOST);
	Decide(uiOfficer);
}


//////////////////////////////////////////////////////////////////////////
//
// They're out of the cell and go with whoever has come for them.  False if the prison's full by now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BeginMove(SCase* psCase)
{
	SWant	sWant;

	if (!FindCell(psCase->uiWho, &psCase->sPlace, true))
	{
		psCase->uiMove = CM_Waits;
		psCase->uiOfficer = BEHAVIOUR_NONE;
		return false;
	}
	psCase->uiMove = CM_None;
	psCase->uiUntil = (uint16)(muiNow + FETCH_MOST);
	mpSteps->Drop(this, psCase->uiWho);
	sWant.Init(PTA_BeHeld, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psCase->uiOfficer);
	Begin(psCase->uiWho, &sWant);
	return true;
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
// How long an officer would take to somewhere: minutes at a walk, or as many as they'd be
// worth by whatever else the town has for them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetComing(uint16 uiOfficer, SPlace sTo) { return GetDistance(uiOfficer, GetPlace(uiOfficer), sTo); }


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's to be held, in a cell or in prison, by the town.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindCell(uint16 uiWho, SPlace* psDest, bool bPrison)
{
	return false;
}

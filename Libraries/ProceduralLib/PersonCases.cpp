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


#define TELL_STRENGTH		175
#define STEAL_RESENTED		-70
#define SEEN_RESENTED		-15
#define SEEN_MOST			60		//Minutes in which whoever saw it gets to a telephone and tells the police, or lets it be,
#define SEND_MOST			60		//that the police look for one of their own to send,
#define SEND_MOST_VIOLENT	1440	//or after whoever nearly killed somebody or did, or had a gun out,
#define CHASE_MOST			240		//and that they're after somebody for.
#define OFFICER_FAR			120		//Minutes.
#define OFFICER_FAR_VIOLENT	360
#define UNSEEN_FOUND		5		//Of 100 that nobody saw, how often the police find out who it was all the same.
#define FLEE_FAR			8
#define CATCH_FAR			1
#define FLEE_AT_ONCE		3		//All but one time in one more than this.
#define FETCH_EACH			5			//Minutes between looking for somebody to bring those who wait to the prison,
#define FETCH_SETS_OUT		20			//that whoever it is has to set out,
#define FETCH_MOST			600			//and that all of it may take.
#define BEHELD_ON_WAY		1		//The step of PTA_BeHeld that's the way to the cell.


//////////////////////////////////////////////////////////////////////////
//
// The reason that whoever it was done to, or who saw it, would give.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetWhyResented(uint8 uiKind)
{
	switch (uiKind)
	{
	case CK_Fight:
	case CK_Wounding:
	case CK_Killing:
	case CK_Gun:
	case CK_Defence:		return CTR_Fight;
	case CK_Protection:		return PTR_Threatened;
	default:				return PTR_Stole;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masCases.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Kill(void)
{
	masCases.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::Write(CFileWriter* pcFile) { return masCases.Write(pcFile); }
bool CPersonCases::Read(CFileReader* pcFile) { return masCases.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCases::Num(void) { return (uint8)masCases.NumElements(); }
SCase* CPersonCases::Get(uint8 uiCase) { return masCases.Get(uiCase); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody's done that has got as far as that, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCase* CPersonCases::FindOf(uint16 uiWho, uint8 uiState)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		psCase = Get(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == uiState))
		{
			return psCase;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What an officer or an enforcer has been sent for somebody over.  Others may have been too, for something else that they've done.  If it's only
// others it's what the first of those was.
//
//////////////////////////////////////////////////////////////////////////
SCase* CPersonCases::FindFor(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		psCase = Get(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == CS_Sent) && ((psCase->uiOfficer == uiOfficer) || (psCase->uiEnforcer == uiOfficer)))
		{
			return psCase;
		}
	}
	return FindOf(uiWho, CS_Sent);
}


//////////////////////////////////////////////////////////////////////////
//
// In a cell or in prison, and not on the way there.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::IsLockedUp(uint16 uiWho)
{
	return mpcWorld->GetPrison()->IsIn(uiWho) || ((mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_BeHeld) && (mpcWorld->GetSteps()->Get(uiWho)->uiStep > BEHELD_ON_WAY));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's been caught, or is in prison, does nothing but what they're told, an officer who's sent goes
// after whom they're sent for, and one who sees an officer coming runs, though not always
// at once.  False if the police have nothing to do with them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::FindPolice(uint16 uiWho, SWant* psWant)
{
	SPrisoner*	psPrisoner;
	SCase*		psCase;
	uint8		ui;

	psPrisoner = mpcWorld->GetPrison()->Find(uiWho);
	if (psPrisoner != NULL)
	{
		psWant->Init(mpcWorld->GetPrison()->GetTask(psPrisoner), POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psPrisoner->uiVisitor);
		return true;
	}
	for (ui = 0; ui < Num(); ui++)
	{
		psCase = Get(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState == CS_Caught))
		{
			psWant->Init(PTA_BeHeld, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psCase->uiOfficer);
			return true;
		}
		if (mpcWorld->GetStandOffs()->Find(psCase, uiWho, psWant))
		{
			return true;
		}
		if ((psCase->uiOfficer == uiWho) && ((psCase->uiState == CS_Sent) || ((psCase->uiState == CS_Caught) && (psCase->uiMove == CM_Fetched)) || IsArrestTask(mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask)))
		{
			psWant->Init((uint16)((IsIdle(uiWho) || (mpcWorld->GetPerson(uiWho)->uiDress == PDR_Enforcer)) ? PTA_ArrestIdly : PTA_Arrest), POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Wanted, psCase->uiWho);
			return true;
		}
		if ((psCase->uiWho == uiWho) && IsComingFor(psCase) && (mpcWorld->Random(0, FLEE_AT_ONCE) != 0))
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
bool CPersonCases::IsComingFor(SCase* psCase)
{
	return (psCase->uiState == CS_Sent) && (psCase->uiStand == SO_None) && !IsHeavyWeapon(mpcWorld->GetWeapons()->Get(psCase->uiWho)) && IsArrestTask(mpcWorld->GetSteps()->Get(psCase->uiOfficer)->sWant.uiTask) && !mpcWorld->IsAsleep(psCase->uiWho) && !mpcWorld->IsHome(psCase->uiWho) &&
		(mpcWorld->GetDistance(psCase->uiWho, mpcWorld->GetPlace(psCase->uiWho), mpcWorld->GetPlace(psCase->uiOfficer)) <= FLEE_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// The few who wouldn't run for anything.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::IsIdle(uint16 uiWho)
{
	return (GetScaleSide(mpcWorld->GetCreature(uiWho)->uiScales, CSC_Lively) == SS_Second) && (GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Driven) == SS_Second);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the police are the next thing on somebody's mind, and they aren't seeing to it
// yet: they don't wait until they'd think again.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::IsCalled(uint16 uiWho)
{
	SCase*	psCase;
	SWant	sWant;
	uint16	uiTask;
	uint8	ui;

	uiTask = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask;
	for (ui = 0; ui < Num(); ui++)
	{
		psCase = Get(ui);
		if (mpcWorld->GetStandOffs()->Find(psCase, uiWho, &sWant))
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
void CPersonCases::Chase(uint16 uiWho)
{
	SDoing*	psDoing;
	uint16	uiThem;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	uiThem = psDoing->sWant.sReason.uiWho;
	if (psDoing->sWant.uiTask == PTA_Fight)
	{
		mpcWorld->GetFights()->GoFor(uiWho, uiThem);
		return;
	}
	if ((psDoing->sWant.uiTask == PTA_Mug) || (psDoing->sWant.uiTask == PTA_PickPocket) || (psDoing->sWant.uiTask == PTA_Avenge))
	{
		mpcWorld->GetCrimes()->Stalk(uiWho);
		return;
	}
	if (psDoing->sWant.uiTask == PTA_RunAfter)
	{
		mpcWorld->GetStealing()->RunAfter(uiWho);
		return;
	}
	if (!IsArrestTask(psDoing->sWant.uiTask) || (psDoing->uiStep != 0) || (uiThem == BEHAVIOUR_NONE) || (FindOf(uiThem, CS_Sent) == NULL))
	{
		return;
	}
	if ((mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(uiThem)) <= CATCH_FAR) && Catch(uiWho, uiThem))
	{
		psDoing->sPlace = mpcWorld->GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);	//Whoever's seen gets there by themselves.
		mpcWorld->GetSteps()->Arrive(uiWho);
		return;
	}
	mpcWorld->GetStandOffs()->FireRubber(uiWho, uiThem);
	mpcWorld->GetSteps()->Aim(mpcWorld, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What a grown person does that they could be taken up for, or tells of when they've
// seen it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::FindWant(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		if ((Get(ui)->uiTells == uiWho) && (Get(ui)->uiState == CS_Seen))
		{
			sWant.Init(PTA_TellPolice, TELL_STRENGTH, ITEM_NONE, BL_Duty, PDU_Tell, (Get(ui)->uiUnseen != 0) ? (uint16)BEHAVIOUR_NONE : Get(ui)->uiWho);
			KeepStronger(psWant, &sWant);
		}
	}
	if ((mpcWorld->GetCreature(uiWho)->uiAge != CAG_Grown) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || mpcWorld->IsAsleep(uiWho) || mpcWorld->IsHome(uiWho))
	{
		return;
	}
	mpcWorld->GetFights()->FindWant(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::Do(uint16 uiWho, const STaskStep* psStep)
{
	uint16	uiThem;

	uiThem = mpcWorld->GetThem(uiWho);
	if (psStep->uiAct == PAC_Tell)
	{
		Tell(uiWho);
		return true;
	}
	if (psStep->uiAct == PAC_Ask)
	{
		return mpcWorld->GetInquiries()->Ask(uiWho);
	}
	if ((psStep->uiAct == PAC_Catch) && (uiThem != BEHAVIOUR_NONE) && (FindOf(uiThem, CS_Caught) != NULL))
	{
		return (FindOf(uiThem, CS_Caught)->uiMove != CM_Fetched) || BeginMove(FindOf(uiThem, CS_Caught));		//They may be on the way already.
	}
	if ((psStep->uiAct == PAC_Hit) && mpcWorld->GetFights()->IsFighting(uiWho))
	{
		return true;
	}
	if ((uiThem == BEHAVIOUR_NONE) || !mpcWorld->IsNearby(uiWho, uiThem))
	{
		return false;  //They've gone.
	}
	switch (psStep->uiAct)
	{
	case PAC_Hit:
		return mpcWorld->GetFights()->Begin(uiWho, uiThem);
	case PAC_Catch:
		return Catch(uiWho, uiThem);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever it was done to thinks the worse of them if they noticed, and whoever else saw
// it a little.  One of the two tells the police, unless they're crooked themselves or
// fond of who did it.  False if nobody will.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::Add(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, bool bNoticed)
{
	uint16	uiWitness;
	uint8	uiWhy;

	if ((uiKind == CK_Fight) && HasAgainst(uiAgainst, uiWho))
	{
		return false;		//They only stood up to whoever robbed them.
	}
	TroubleAt(mpcWorld->GetPlace(uiWho), uiKind);
	uiWhy = GetWhyResented(uiKind);
	uiWitness = FindWitness(uiWho, uiAgainst);
	if (bNoticed)
	{
		mpcWorld->Resent(uiAgainst, uiWho, (int8)((uiWhy == CTR_Fight) ? FIGHT_RESENTED : STEAL_RESENTED), uiWhy);
	}
	if (uiWitness != BEHAVIOUR_NONE)
	{
		mpcWorld->Resent(uiWitness, uiWho, SEEN_RESENTED, uiWhy);
	}
	return AddReport(uiWho, uiAgainst, uiKind, (uint16)((bNoticed && (GetScaleSide(mpcWorld->GetPerson(uiAgainst)->uiScales, PSC_Honest) != SS_Second)) ? uiAgainst : uiWitness));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Make(SCase* psDest, uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells)
{
	memset(psDest, 0, sizeof(SCase));
	psDest->uiWho = uiWho;
	psDest->uiAgainst = uiAgainst;
	psDest->uiTells = uiTells;
	psDest->uiOfficer = BEHAVIOUR_NONE;
	psDest->sPlace = mpcWorld->GetPlace(uiWho);
	psDest->uiUntil = (uint16)(mpcWorld->GetNow() + SEEN_MOST);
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
bool CPersonCases::AddReport(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells)
{
	SCase	sCase;

	if ((uiTells == BEHAVIOUR_NONE) || (Num() >= CASES_MOST) || (mpcWorld->GetTies()->GetFeeling(uiTells, uiWho) >= TIE_LIKED))
	{
		return false;
	}
	if ((uiTells != uiAgainst) && ((GetScaleSide(mpcWorld->GetPerson(uiTells)->uiScales, PSC_Honest) == SS_Second) || mpcWorld->GetInquiries()->IsKeptQuiet(uiTells, uiWho)))
	{
		return false;
	}
	Make(&sCase, uiWho, uiAgainst, uiKind, uiTells);
	masCases.Add(&sCase);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that the police know of already.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::AddTold(uint16 uiWho, uint16 uiAgainst, uint8 uiKind)
{
	SCase	sCase;

	if (Num() >= CASES_MOST)
	{
		return;
	}
	Make(&sCase, uiWho, uiAgainst, uiKind, BEHAVIOUR_NONE);
	sCase.uiState = CS_Told;
	sCase.uiUntil = (uint16)(mpcWorld->GetNow() + SEND_MOST_VIOLENT);
	masCases.Add(&sCase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Drop(SCase* psCase) { masCases.RemoveAt((size)(psCase - masCases.Get(0))); }


//////////////////////////////////////////////////////////////////////////
//
// What was only a wounding until now is a killing.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::DiedOfIt(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		psCase = Get(ui);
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
bool CPersonCases::HasAgainst(uint16 uiWho, uint16 uiAgainst)
{
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		if ((Get(ui)->uiWho == uiWho) && (Get(ui)->uiAgainst == uiAgainst) && (Get(ui)->uiKind != CK_Fight))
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
void CPersonCases::TroubleAt(SPlace sPlace, uint8 uiKind)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The police know of what they saw.  What nobody saw seldom leads to whoever did it, and that's the end of it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Tell(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = Num(); ui > 0; ui--)
	{
		psCase = Get((uint8)(ui - 1));
		if ((psCase->uiTells == uiWho) && (psCase->uiState == CS_Seen))
		{
			if ((psCase->uiUnseen != 0) && (mpcWorld->Random(0, 99) >= UNSEEN_FOUND))
			{
				Drop(psCase);
				continue;
			}
			psCase->uiState = CS_Told;
			psCase->uiUntil = (uint16)(mpcWorld->GetNow() + (mpcWorld->GetStandOffs()->IsViolent(psCase) ? SEND_MOST_VIOLENT : SEND_MOST));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the police who's at work and isn't after somebody already, or
// BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCases::FindOfficer(SCase* psCase)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiNearest;
	uint16	uiFar;
	uint16	ui;

	uiFound = BEHAVIOUR_NONE;
	uiNearest = (uint16)((mpcWorld->GetStandOffs()->IsViolent(psCase) ? OFFICER_FAR_VIOLENT : OFFICER_FAR) + 1);
	for (ui = 0; ui < mpcWorld->GetWork()->Num(); ui++)
	{
		psPost = mpcWorld->GetWork()->Get(ui);
		if ((psPost->uiDress != PDR_Police) || (psPost->uiWho == BEHAVIOUR_NONE) || (psPost->uiWho == psCase->uiWho) || !mpcWorld->GetWork()->IsWorking(psPost->uiWho))
		{
			continue;
		}
		uiFar = GetComing(psPost->uiWho, mpcWorld->GetPlace(psCase->uiWho));
		if (!IsOn(psPost->uiWho) && !mpcWorld->GetHurt()->IsHelping(psPost->uiWho) && (uiFar < uiNearest))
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
bool CPersonCases::IsOn(uint16 uiWho)
{
	uint8	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		if ((Get(ui)->uiOfficer == uiWho) && (Get(ui)->uiState != CS_Caught))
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
bool CPersonCases::IsInCare(uint16 uiWho)
{
	uint16	uiTask;

	if (mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well)
	{
		return true;
	}
	uiTask = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask;
	return IsAwaitingAmbulanceTask(uiTask) || (uiTask == PTA_BeCarried) || (uiTask == PTA_LieInWard);
}


//////////////////////////////////////////////////////////////////////////
//
// Into a cell for some hours or to prison for some days, or fined on the spot if there's nowhere, if it's no more than that, or if they're
// that ill.  What they've stolen and still have is found.  The day's work isn't counted against the officer.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::Catch(uint16 uiOfficer, uint16 uiWho)
{
	SCase*	psCase;

	if ((FindFor(uiOfficer, uiWho) != NULL) && LooksAway(uiOfficer, uiWho))
	{
		mpcWorld->GetPerson(uiOfficer)->uiAtPost = mpcWorld->GetNow();
		psCase = FindFor(uiOfficer, uiWho);
		mpcWorld->GetStandOffs()->End(psCase);
		Drop(psCase);
		return false;
	}
	if ((FindFor(uiOfficer, uiWho) == NULL) || !MayBeCaught(uiWho) || mpcWorld->GetStandOffs()->Resists(uiOfficer, uiWho))
	{
		return false;
	}
	psCase = FindFor(uiOfficer, uiWho);
	if (psCase == NULL)
	{
		return false;
	}
	mpcWorld->GetStandOffs()->End(psCase);
	mpcWorld->GetPerson(uiOfficer)->uiAtPost = mpcWorld->GetNow();
	mpcWorld->GetStealing()->GiveBack(uiWho, false);
	mpcWorld->GetStandOffs()->TakeWeapons(uiWho, psCase->uiKind);
	if (!mpcWorld->GetCrimes()->Sentence(psCase))
	{
		masCases.RemoveAt((size)(psCase - masCases.Get(0)));
		return false;
	}
	psCase->uiState = CS_Caught;
	mpcWorld->Decide(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Not while a town has them where nobody can get hold of them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::MayBeCaught(uint16) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Once a minute: somebody's sent for what the police have been told of, and what's gone on
// too long is over.  Whoever's in a cell is let go, or stays if it's a prison's.  Anything else that somebody who's been caught did is seen to along with that, and
// nobody's sent for them again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Pass(void)
{
	SCase*	psCase;
	SCase	sCase;
	uint8	ui;

	for (ui = 0; ui < Num(); )
	{
		psCase = Get(ui);
		if (mpcWorld->GetStandOffs()->IsWaitedFor(psCase))
		{
			ui++;
			continue;
		}
		if ((psCase->uiState == CS_Sent) && (mpcWorld->GetCreature(psCase->uiOfficer)->uiLife != CLF_Well))
		{
			HandBack(psCase);
		}
		if (IsMinutePast(mpcWorld->GetNow(), psCase->uiUntil))
		{
			masCases.RemoveAt(ui);
			continue;
		}
		if ((psCase->uiState == CS_Caught) && (psCase->uiMove != CM_None) && IsLockedUp(psCase->uiWho))
		{
			PassToPrison(psCase);
		}
		else if ((psCase->uiState == CS_Caught) && (psCase->uiDays != 0) && (psCase->uiMove == CM_None) && IsLockedUp(psCase->uiWho))
		{
			sCase = *psCase;
			masCases.RemoveAt(ui);
			mpcWorld->GetPrison()->GoInside(&sCase);
			continue;
		}
		if (((psCase->uiState == CS_Told) || (psCase->uiState == CS_Sent)) && ((FindOf(psCase->uiWho, CS_Caught) != NULL) || mpcWorld->GetPrison()->IsIn(psCase->uiWho)))
		{
			mpcWorld->GetCrimes()->AddRecord(psCase->uiWho, psCase->uiKind);
			masCases.RemoveAt(ui);
			continue;
		}
		if ((psCase->uiState == CS_Told) && !mpcWorld->GetStandOffs()->IsLaidLow(psCase) && IsLawKept(psCase->sPlace, psCase->uiKind))
		{
			psCase->uiOfficer = FindOfficer(psCase);
			if (psCase->uiOfficer != BEHAVIOUR_NONE)
			{
				mpcWorld->GetStandOffs()->DressForDuty(psCase->uiOfficer);
				psCase->uiState = CS_Sent;
				psCase->uiUntil = (psCase->uiStand == SO_None) ? (uint16)(mpcWorld->GetNow() + CHASE_MOST) : psCase->uiUntil;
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
void CPersonCases::HandBack(SCase* psCase)
{
	psCase->uiOfficer = BEHAVIOUR_NONE;
	psCase->uiState = CS_Told;
	if (psCase->uiStand == SO_None)
	{
		psCase->uiUntil = (uint16)(mpcWorld->GetNow() + (mpcWorld->GetStandOffs()->IsViolent(psCase) ? SEND_MOST_VIOLENT : SEND_MOST));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an officer could bring somebody all the way there, by the town, and who with a car could fetch them from a cell to take them.
// BEHAVIOUR_NONE if nobody can now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::CanBringThere(uint16, SPlace) { return true; }
uint16 CPersonCases::FindFetcher(SPlace) { return BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody in a cell who's to go to prison.  Another officer's looked for if the one who should doesn't come.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::PassToPrison(SCase* psCase)
{
	uint16	uiOfficer;

	if (psCase->uiMove == CM_Fetched)
	{
		psCase->uiWaited = (uint8)(IsArrestTask(mpcWorld->GetSteps()->Get(psCase->uiOfficer)->sWant.uiTask) ? 0 : psCase->uiWaited + 1);
		if (psCase->uiWaited >= FETCH_SETS_OUT)
		{
			psCase->uiMove = CM_Waits;
			psCase->uiOfficer = BEHAVIOUR_NONE;
		}
		return;
	}
	uiOfficer = ((mpcWorld->GetMinuteOfDay() % FETCH_EACH) == 0) ? FindFetcher(mpcWorld->GetPlace(psCase->uiWho)) : (uint16)BEHAVIOUR_NONE;
	if (uiOfficer == BEHAVIOUR_NONE)
	{
		return;
	}
	psCase->uiOfficer = uiOfficer;
	psCase->uiMove = CM_Fetched;
	psCase->uiWaited = 0;
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + FETCH_MOST);
	mpcWorld->Decide(uiOfficer);
}


//////////////////////////////////////////////////////////////////////////
//
// They're out of the cell and go with whoever has come for them.  False if the prison's full by now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::BeginMove(SCase* psCase)
{
	SWant	sWant;

	if (!FindCell(psCase->uiWho, &psCase->sPlace, true))
	{
		psCase->uiMove = CM_Waits;
		psCase->uiOfficer = BEHAVIOUR_NONE;
		return false;
	}
	psCase->uiMove = CM_None;
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + FETCH_MOST);
	mpcWorld->GetSteps()->Drop(mpcWorld, psCase->uiWho);
	sWant.Init(PTA_BeHeld, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Caught, psCase->uiOfficer);
	mpcWorld->Begin(psCase->uiWho, &sWant);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else who's near enough to have seen what one did to another, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCases::FindWitness(uint16 uiWho, uint16 uiAgainst)
{
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// How long an officer would take to somewhere: minutes at a walk, or as many as they'd be
// worth by whatever else the town has for them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonCases::GetComing(uint16 uiOfficer, SPlace sTo) { return mpcWorld->GetDistance(uiOfficer, mpcWorld->GetPlace(uiOfficer), sTo); }


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's to be held, in a cell or in prison, by the town.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::FindCell(uint16 uiWho, SPlace* psDest, bool bPrison)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// They mean to tell the police that it's gone, but don't know who had it.  Whoever's crooked themselves has nothing to do with the police.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::TellUnseen(uint16 uiBy, uint16 uiFrom)
{
	SCase	sCase;

	if ((Num() >= CASES_MOST) || (GetScaleSide(mpcWorld->GetPerson(uiFrom)->uiScales, PSC_Honest) == SS_Second))
	{
		return;
	}
	Make(&sCase, uiBy, uiFrom, CK_Theft, uiFrom);
	sCase.sPlace = mpcWorld->GetPlace(uiFrom);
	sCase.uiUnseen = 1;
	masCases.Add(&sCase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::IsLawKept(SPlace, uint8) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Whether an officer lets somebody go whom they've come for, by the town.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCases::LooksAway(uint16, uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// What they did is over, and so is what only they saw.  If they were the officer, another's looked for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::Forget(uint16 uiWho)
{
	SCase*	psCase;
	size	ui;

	for (ui = masCases.NumElements(); ui > 0; ui--)
	{
		psCase = masCases.Get(ui - 1);
		if ((psCase->uiWho == uiWho) || ((psCase->uiTells == uiWho) && (psCase->uiState == CS_Seen)))
		{
			masCases.RemoveAt(ui - 1);
			continue;
		}
		psCase->uiEnforcer = (psCase->uiEnforcer == uiWho) ? (uint16)BEHAVIOUR_NONE : psCase->uiEnforcer;
		psCase->uiAgainst = (psCase->uiAgainst == uiWho) ? (uint16)BEHAVIOUR_NONE : psCase->uiAgainst;
		if (psCase->uiOfficer == uiWho)
		{
			psCase->uiOfficer = BEHAVIOUR_NONE;
			psCase->uiState = (uint8)((psCase->uiState == CS_Sent) ? (uint8)CS_Told : psCase->uiState);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever saw it doesn't tell the police after all.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCases::ForgetSeen(uint16 uiTells, uint16 uiWho)
{
	SCase*	psCase;
	size	ui;

	for (ui = masCases.NumElements(); ui > 0; ui--)
	{
		psCase = masCases.Get(ui - 1);
		if ((psCase->uiWho == uiWho) && (psCase->uiTells == uiTells) && (psCase->uiState == CS_Seen))
		{
			masCases.RemoveAt(ui - 1);
		}
	}
}
void CPersonCases::Remove(SCase* psCase) { masCases.RemoveAt((size)(psCase - masCases.Get(0))); }

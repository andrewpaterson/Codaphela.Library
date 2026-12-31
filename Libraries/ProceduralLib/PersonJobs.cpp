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
// What several people of a gang do together: they meet by a door, each with their own part in it, go in at once, hold up whoever's there, take
// what they came for and get away.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonTasks.h"
#include "PersonWorld.h"


#define JOB_STRENGTH		230			//They don't think of their bed until it's done.
#define JOB_GATHERS			120			//Minutes from when they've made up their minds that the others wait for the last of them,
#define JOB_GOES_IN			40			//that it takes to be where they're going inside,
#define JOB_TAKES			7			//that they're there for,
#define JOB_AWAY			240			//and until they've all got away.
#define WATCH_STRENGTH		120
#define WATCH_FROM			(11 * 60)	//When one of them looks on.
#define WATCH_TO			(14 * 60)
#define WATCH_GOES_FROM		(10 * 60)	//When they'd set out for it once they've seen enough,
#define WATCH_GOES_TO		(13 * 60)
#define WATCH_LOOKS			10			//how many minutes apart they see whether there are enough of them,
#define WATCH_TRIES			5			//and how many days they put it off for if there aren't.
#define BANK_GATHERS		240			//Minutes that they wait for the last of them there.
#define JOB_LEAST			2			//As many as they need to go in.
#define JOB_DEFENDS			20			//Of 100 with the nerve for it and a weapon, how many use it.
#define JOB_KNOWN			35			//Of 100 of a crew, how many of them somebody can tell the police of.
#define JOB_GANG_PART		50			//Of 100 that they get, what goes to their gang.
#define HELD_CASH_MOST		3000
#define MOVES_ONE_IN		2			//Of those who live alone, how many would sooner live somewhere else afterwards.
#define HOME_LARGE			1			//How many things that need an arm each of them takes,
#define HOME_SMALL			2			//and how many small ones.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SJob::Init(uint8 uiSetKind)
{
	size	ui;

	sPlace.Init(0, 0);
	uiKind = uiSetKind;
	uiState = JS_Gathers;
	uiWhat = BEHAVIOUR_NONE;
	uiAgainst = BEHAVIOUR_NONE;
	uiCar = BEHAVIOUR_NONE;
	uiGang = GANG_NONE;
	uiUntil = 0;
	uiWhy = JW_Cash;
	uiHow = WI_None;
	uiDay = 0;
	uiTries = 0;
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		asHands[ui].uiWho = BEHAVIOUR_NONE;
		asHands[ui].uiPart = JP_Covers;
		asHands[ui].uiPad = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if there are as many as there can be.
//
//////////////////////////////////////////////////////////////////////////
bool SJob::Add(uint16 uiWho, uint8 uiPart)
{
	size	ui;

	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if (asHands[ui].uiWho == BEHAVIOUR_NONE)
		{
			asHands[ui].uiWho = uiWho;
			asHands[ui].uiPart = uiPart;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are left in it, and which of them somebody is, or NULL.
//
//////////////////////////////////////////////////////////////////////////
uint8 SJob::NumHands(void) const
{
	size	ui;
	uint8	uiHands;

	uiHands = 0;
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		uiHands = (uint8)(uiHands + ((asHands[ui].uiWho != BEHAVIOUR_NONE) ? 1 : 0));
	}
	return uiHands;
}
SJobHand* SJob::Find(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if (asHands[ui].uiWho == uiWho)
		{
			return &asHands[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever does a part, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 SJob::GetHand(uint8 uiPart) const
{
	size	ui;

	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if ((asHands[ui].uiWho != BEHAVIOUR_NONE) && (asHands[ui].uiPart == uiPart))
		{
			return asHands[ui].uiWho;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masJobs.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Kill(void)
{
	masJobs.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::Write(CFileWriter* pcFile) { return masJobs.Write(pcFile); }
bool CPersonJobs::Read(CFileReader* pcFile) { return masJobs.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonJobs::Num(void) const { return masJobs.NumElements(); }
SJob* CPersonJobs::Get(size uiJob) { return masJobs.Get(uiJob); }


//////////////////////////////////////////////////////////////////////////
//
// The one that somebody's in on, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SJob* CPersonJobs::FindOf(uint16 uiWho)
{
	size	ui;

	if (!mpcWorld->GetCrimes()->IsMarked(uiWho, CMK_Job))
	{
		return NULL;
	}
	for (ui = 0; ui < masJobs.NumElements(); ui++)
	{
		if (masJobs.Get(ui)->Find(uiWho) != NULL)
		{
			return masJobs.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What a gang would do and who'd be in on it, by the town.  False if there's nothing now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::Find(SJob*) { return false; }
bool CPersonJobs::FindJobCrew(SJob*) { return false; }
bool CPersonJobs::IsCarFor(SJob*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's still worth going in for, and how they do it, an EWayIn, by the town.  WI_None if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::IsOn(SJob* psJob)
{
	uint16	uiHousehold;

	uiHousehold = GetHeldHome(psJob);
	return (uiHousehold != BEHAVIOUR_NONE) && !mpcWorld->GetBurglaries()->IsEverybodyOut(uiHousehold);
}
uint8 CPersonJobs::OpenFor(SJob*) { return WI_Forced; }


//////////////////////////////////////////////////////////////////////////
//
// Whatever else a town has to do once they've gone in, or got what they came for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::GoesIn(SJob*) {}
void CPersonJobs::IsAway(SJob*) {}


//////////////////////////////////////////////////////////////////////////
//
// Whose home it's done to, or BEHAVIOUR_NONE if it isn't one, or nobody's by now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonJobs::GetHeldHome(SJob* psJob)
{
	uint16	uiHousehold;

	if ((psJob->uiKind != CRM_HomeRobbery) || (psJob->uiAgainst == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	uiHousehold = mpcWorld->GetPerson(psJob->uiAgainst)->uiHousehold;
	return ((uiHousehold != BEHAVIOUR_NONE) && (mpcWorld->GetHouseholds()->Get(uiHousehold)->uiDwelling == psJob->uiWhat)) ? uiHousehold : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody grown who's there and is made to stand still.  The young are left alone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest)
{
	uint16	uiHousehold;
	uint16	uiWho;

	uiHousehold = GetHeldHome(psJob);
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (MayBeHeldUp(uiWho) && mpcWorld->IsHome(uiWho))
		{
			pauiDest->Add(&uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::MayBeHeldUp(uint16 uiWho)
{
	return (mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Grown) && (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well) && !mpcWorld->GetCases()->IsLockedUp(uiWho) && !mpcWorld->GetFights()->IsFighting(uiWho) && (FindOf(uiWho) == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a crew knows of it from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Begin(SJob* psJob)
{
	psJob->uiUntil = (uint16)(mpcWorld->GetNow() + JOB_GATHERS);
	masJobs.Add(psJob);
	MarkCrew(psJob);
}
void CPersonJobs::MarkCrew(SJob* psJob)
{
	size	ui;

	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if (psJob->asHands[ui].uiWho != BEHAVIOUR_NONE)
		{
			mpcWorld->GetCrimes()->Mark(psJob->asHands[ui].uiWho, CMK_Job);
			mpcWorld->Decide(psJob->asHands[ui].uiWho);
		}
	}
}
bool CPersonJobs::Try(uint8 uiKind)
{
	SJob	sJob;

	sJob.Init(uiKind);
	if (!Find(&sJob) || (sJob.NumHands() < ((sJob.uiState == JS_Watched) ? 1 : JOB_LEAST)))
	{
		return false;
	}
	Begin(&sJob);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody does for it.  Once they're getting away they only go on with that.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::FindWant(uint16 uiWho, SWant* psWant)
{
	static const uint16	auiTasks[JP_Num] = { PTA_Job, PTA_Job, PTA_JobOutside, PTA_JobDrive };
	SJob*				psJob;
	SWant				sWant;

	psJob = FindOf(uiWho);
	if ((psJob == NULL) || (psJob->uiState >= JS_Away))
	{
		return;
	}
	if (psJob->uiState == JS_Watched)
	{
		if ((mpcWorld->GetMinuteOfDay() >= WATCH_FROM) && (mpcWorld->GetMinuteOfDay() < WATCH_TO) && mpcWorld->IsFreeToGo(uiWho))
		{
			sWant.Init(PTA_JobWatch, WATCH_STRENGTH, ITEM_NONE, BL_Duty, PDU_Crime, BEHAVIOUR_NONE);
			KeepStronger(psWant, &sWant);
		}
		return;
	}
	sWant.Init(auiTasks[psJob->Find(uiWho)->uiPart], JOB_STRENGTH, ITEM_NONE, BL_Duty, PDU_Crime, psJob->uiAgainst);
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've waited for long enough: outside until it begins or is over, inside until they have what they came for, and whoever's held up
// until they've gone.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::IsEnough(uint16 uiWho, uint16 uiTask)
{
	SJob*	psJob;

	if (uiTask == PTA_HeldUp)
	{
		psJob = (mpcWorld->GetThem(uiWho) != BEHAVIOUR_NONE) ? FindOf(mpcWorld->GetThem(uiWho)) : NULL;
		return (psJob == NULL) || (psJob->uiState != JS_At);
	}
	psJob = FindOf(uiWho);
	if ((psJob != NULL) && (psJob->uiState == JS_Away) && (psJob->uiCar != BEHAVIOUR_NONE))
	{
		if (uiTask == PTA_JobDrive)
		{
			return IsCrewByCar(psJob);
		}
		if ((uiTask == PTA_Job) && (mpcWorld->GetSteps()->Get(uiWho)->uiStep == JOB_STEP_BY_CAR))
		{
			return (psJob->GetHand(JP_Drives) == BEHAVIOUR_NONE) || (psJob->Find(uiWho) >= &psJob->asHands[JOB_CAR_HOLDS]) || IsCarFor(psJob);
		}
	}
	return (psJob == NULL) || (psJob->uiState > (((uiTask == PTA_Job) && (mpcWorld->GetSteps()->Get(uiWho)->uiStep <= JOB_STEP_WAITS)) ? JS_Gathers : JS_At));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether everybody who gets away in it is by the car, or won't be any more.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::IsCrewByCar(SJob* psJob)
{
	uint16	uiWho;
	size	ui;

	for (ui = 0; ui < JOB_CAR_HOLDS; ui++)
	{
		uiWho = psJob->asHands[ui].uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_Job) && (mpcWorld->GetSteps()->Get(uiWho)->uiStep < JOB_STEP_BY_CAR))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They've looked on for long enough, and there are enough of them today.  False once it's been put off too often.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::PassWatch(SJob* psJob)
{
	size	ui;

	if ((int16)(mpcWorld->GetDay() - psJob->uiDay) < 0)
	{
		return true;
	}
	if (mpcWorld->GetMinuteOfDay() >= WATCH_GOES_TO)
	{
		psJob->uiDay = (uint16)(mpcWorld->GetDay() + 1);
		psJob->uiTries++;
		return psJob->uiTries < WATCH_TRIES;
	}
	if ((mpcWorld->GetMinuteOfDay() < WATCH_GOES_FROM) || (mpcWorld->GetMinuteOfDay() % WATCH_LOOKS != 0))
	{
		return true;
	}
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if (psJob->asHands[ui].uiWho != BEHAVIOUR_NONE)
		{
			mpcWorld->GetCrimes()->Unmark(psJob->asHands[ui].uiWho, CMK_Job);		//They're asked with the others.
			psJob->asHands[ui].uiWho = BEHAVIOUR_NONE;
		}
	}
	if (FindJobCrew(psJob))
	{
		psJob->uiState = JS_Gathers;
		psJob->uiUntil = (uint16)(mpcWorld->GetNow() + BANK_GATHERS);
		MarkCrew(psJob);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hurt, caught, dead or gone isn't in on it any more.  The next of them leads if that was who did.  False if nobody can.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::KeepCrew(SJob* psJob)
{
	SJobHand*	psHand;
	size		ui;

	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		psHand = &psJob->asHands[ui];
		if ((psHand->uiWho != BEHAVIOUR_NONE) && ((mpcWorld->GetCreature(psHand->uiWho)->uiLife != CLF_Well) || (mpcWorld->GetCases()->FindOf(psHand->uiWho, CS_Caught) != NULL) || ((psJob->uiState > JS_Gathers) && !IsJobTask(mpcWorld->GetSteps()->Get(psHand->uiWho)->sWant.uiTask))))
		{
			psHand->uiWho = BEHAVIOUR_NONE;
		}
	}
	for (ui = 0; (ui < JOB_HANDS) && (psJob->GetHand(JP_Leads) == BEHAVIOUR_NONE); ui++)
	{
		psHand = &psJob->asHands[ui];
		psHand->uiPart = (uint8)(((psHand->uiWho != BEHAVIOUR_NONE) && (psHand->uiPart == JP_Covers)) ? (uint8)JP_Leads : psHand->uiPart);
	}
	return psJob->GetHand(JP_Leads) != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's where they wait for the others.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::IsReady(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	return IsJobTask(psDoing->sWant.uiTask) && (psDoing->uiStep >= ((psDoing->sWant.uiTask == PTA_JobDrive) ? JOB_STEP_DRIVEN : JOB_STEP_WAITS));
}


//////////////////////////////////////////////////////////////////////////
//
// They're all by the door, or as many as have come when they won't wait any longer.  They go in if it can be done, and otherwise go home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::GoInTogether(SJob* psJob)
{
	size	ui;
	uint8	uiReady;

	uiReady = 0;
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		uiReady = (uint8)(uiReady + (((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && IsReady(psJob->asHands[ui].uiWho)) ? 1 : 0));
	}
	if ((uiReady < psJob->NumHands()) && !IsMinutePast(mpcWorld->GetNow(), psJob->uiUntil))
	{
		return true;
	}
	if ((uiReady < JOB_LEAST) || !IsReady(psJob->GetHand(JP_Leads)) || !IsOn(psJob))
	{
		return false;
	}
	psJob->uiHow = OpenFor(psJob);
	if (psJob->uiHow == WI_None)
	{
		return false;
	}
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if ((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && !IsReady(psJob->asHands[ui].uiWho))
		{
			psJob->asHands[ui].uiWho = BEHAVIOUR_NONE;
		}
	}
	psJob->uiState = JS_GoesIn;
	psJob->uiUntil = (uint16)(mpcWorld->GetNow() + JOB_GOES_IN);
	GoesIn(psJob);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody with a weapon of their own and the nerve may use it, and whoever covers the others answers that.  Everybody else stands still.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::HoldEverybody(SJob* psJob)
{
	CArrayTemplate<uint16>	auiHeld;
	SWant					sWant;
	uint16					uiWho;
	uint16					uiLeads;
	uint16					uiCovers;
	size					ui;

	uiLeads = psJob->GetHand(JP_Leads);
	uiCovers = psJob->GetHand(JP_Covers);
	auiHeld.Init();
	FindHeldUp(psJob, &auiHeld);
	for (ui = 0; ui < auiHeld.NumElements(); ui++)
	{
		uiWho = *auiHeld.Get(ui);
		if (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_HeldUp)
		{
			continue;
		}
		if ((mpcWorld->GetWeapons()->Get(uiWho) != WE_None) && mpcWorld->HasNerve(uiWho) && !mpcWorld->IsAsleep(uiWho) && (mpcWorld->Random(0, 99) < JOB_DEFENDS))
		{
			mpcWorld->GetWeapons()->TakeAim(uiWho, uiLeads);
			mpcWorld->GetWeapons()->Use(uiWho, uiLeads);
			if (uiCovers != BEHAVIOUR_NONE)
			{
				mpcWorld->GetWeapons()->Use(uiCovers, uiWho);
			}
			continue;
		}
		sWant.Init(PTA_HeldUp, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Robbed, uiLeads);
		if (mpcWorld->IsAsleep(uiWho))
		{
			mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);
			mpcWorld->Begin(uiWho, &sWant);
		}
		else if (mpcWorld->GetSteps()->BreakIn(mpcWorld, uiWho, &sWant))
		{
			mpcWorld->GetSteps()->Begin(mpcWorld, uiWho, &sWant);
		}
	}
	auiHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The gang has its part, and those who did it have the rest between them, or all of it if they're of none.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Share(SJob* psJob, int32 iMoney)
{
	int32	iTheirs;
	int32	iEach;
	size	ui;

	if (iMoney <= 0)
	{
		return;
	}
	iTheirs = (psJob->uiGang != GANG_NONE) ? iMoney * (100 - JOB_GANG_PART) / 100 : iMoney;
	iEach = iTheirs / ((psJob->NumHands() > 0) ? psJob->NumHands() : 1);
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if ((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && (mpcWorld->GetPerson(psJob->asHands[ui].uiWho)->uiHousehold != BEHAVIOUR_NONE))
		{
			mpcWorld->EarnCash(psJob->asHands[ui].uiWho, (uint16)iEach, MW_Person);
			iMoney -= iEach;
		}
	}
	if (psJob->uiGang != GANG_NONE)
	{
		mpcWorld->GetGangs()->Get(psJob->uiGang)->iMoney += iMoney;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dearest of what's there and all the cash, and somebody's hurt if that's what they came for.  Those who live there sleep badly for weeks, and
// have the door made stronger if they can, or move if they live alone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::TakeFor(SJob* psJob)
{
	uint32	uiHolder;
	uint16	uiHousehold;
	uint16	uiDwelling;
	uint16	uiWho;
	size	ui;

	uiHousehold = GetHeldHome(psJob);
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	uiHolder = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings;
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if ((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && (psJob->asHands[ui].uiPart <= JP_Covers) && (uiHolder != ITEM_NONE))
		{
			mpcWorld->GetBurglaries()->TakeDearestOf(psJob->asHands[ui].uiWho, psJob->uiAgainst, BEHAVIOUR_NONE, uiHolder, TZ_Armful, HOME_LARGE);
			mpcWorld->GetBurglaries()->TakeDearestOf(psJob->asHands[ui].uiWho, psJob->uiAgainst, BEHAVIOUR_NONE, uiHolder, TZ_Pocket, HOME_SMALL);
		}
	}
	Share(psJob, mpcWorld->GetHouseholds()->RobHome(uiHousehold, HELD_CASH_MOST));
	mpcWorld->GetBelongings()->Changed(uiHousehold);
	mpcWorld->GetCases()->TroubleAt(psJob->sPlace, CK_HomeRobbery);
	for (uiWho = mpcWorld->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcWorld->GetHouseholds()->GetNext(uiWho))
	{
		if (mpcWorld->GetCreature(uiWho)->uiAge >= CAG_Grown)
		{
			mpcWorld->GetCrimes()->AddRobbed(uiWho, CRM_HomeRobbery);
		}
	}
	mpcWorld->GetBurglaries()->MakeSafe(psJob->uiWhat, WI_Forced);
	if ((mpcWorld->GetHouseholds()->Get(uiHousehold)->uiPeople == 1) && (mpcWorld->GetCouples()->FindMove(psJob->uiAgainst) == NULL) && (mpcWorld->Random(1, MOVES_ONE_IN) == 1))
	{
		uiDwelling = mpcWorld->GetCouples()->FindHomeForOne(psJob->uiAgainst);
		if (uiDwelling != BEHAVIOUR_NONE)
		{
			mpcWorld->GetCouples()->AddMove(psJob->uiAgainst, BEHAVIOUR_NONE, uiDwelling);
		}
	}
	if ((psJob->uiWhy == JW_Unpaid) && mpcWorld->GetWeapons()->MayBeAttacked(psJob->uiAgainst) && mpcWorld->IsHome(psJob->uiAgainst))
	{
		mpcWorld->GetHurt()->GoDown(psJob->uiAgainst, HB_Beaten);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They've what they came for.  Somebody who was held up can say who some of them were.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::GetAwayWithIt(SJob* psJob)
{
	CArrayTemplate<uint16>	auiHeld;
	uint16					uiTells;
	size					ui;

	auiHeld.Init();
	FindHeldUp(psJob, &auiHeld);
	uiTells = BEHAVIOUR_NONE;
	for (ui = 0; (ui < auiHeld.NumElements()) && (uiTells == BEHAVIOUR_NONE); ui++)
	{
		uiTells = (uint16)((*auiHeld.Get(ui) != psJob->uiAgainst) || (psJob->uiWhy != JW_Unpaid) ? *auiHeld.Get(ui) : (uint16)BEHAVIOUR_NONE);
	}
	auiHeld.Kill();
	TakeFor(psJob);
	psJob->uiState = JS_Away;
	psJob->uiUntil = (uint16)(mpcWorld->GetNow() + JOB_AWAY);
	for (ui = 0; ui < JOB_HANDS; ui++)
	{
		if ((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && (uiTells != BEHAVIOUR_NONE) && (psJob->uiKind != CRM_BankRobbery) && (mpcWorld->Random(0, 99) < JOB_KNOWN))
		{
			mpcWorld->GetCases()->AddReport(psJob->asHands[ui].uiWho, uiTells, CK_HomeRobbery, uiTells);
		}
	}
	IsAway(psJob);
}


//////////////////////////////////////////////////////////////////////////
//
// False once there's nothing more to it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::PassOne(SJob* psJob)
{
	size	ui;

	if (psJob->uiState == JS_Away)
	{
		for (ui = 0; ui < JOB_HANDS; ui++)
		{
			if ((psJob->asHands[ui].uiWho != BEHAVIOUR_NONE) && ((mpcWorld->GetCreature(psJob->asHands[ui].uiWho)->uiLife != CLF_Well) || !IsJobTask(mpcWorld->GetSteps()->Get(psJob->asHands[ui].uiWho)->sWant.uiTask)))
			{
				psJob->asHands[ui].uiWho = BEHAVIOUR_NONE;
			}
		}
		return (psJob->NumHands() > 0) && !IsMinutePast(mpcWorld->GetNow(), psJob->uiUntil);
	}
	if (psJob->uiState == JS_Watched)
	{
		return PassWatch(psJob);
	}
	if (!KeepCrew(psJob))
	{
		return false;
	}
	if (psJob->uiState == JS_Gathers)
	{
		return GoInTogether(psJob);
	}
	if (psJob->uiState == JS_GoesIn)
	{
		if (mpcWorld->GetSteps()->Get(psJob->GetHand(JP_Leads))->uiStep > JOB_STEP_WAITS + 1)
		{
			psJob->uiState = JS_At;
			psJob->uiUntil = (uint16)(mpcWorld->GetNow() + JOB_TAKES);
		}
		else if (IsMinutePast(mpcWorld->GetNow(), psJob->uiUntil))
		{
			return false;
		}
		else
		{
			return true;
		}
	}
	if (IsMinutePast(mpcWorld->GetNow(), psJob->uiUntil))
	{
		GetAwayWithIt(psJob);
		return true;
	}
	HoldEverybody(psJob);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Pass(void)
{
	size	ui;

	for (ui = masJobs.NumElements(); ui > 0; ui--)
	{
		if (!PassOne(masJobs.Get(ui - 1)))
		{
			masJobs.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody isn't in the town any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonJobs::Forget(uint16 uiWho)
{
	SJob*	psJob;
	size	ui;

	for (ui = 0; ui < masJobs.NumElements(); ui++)
	{
		psJob = masJobs.Get(ui);
		if (psJob->Find(uiWho) != NULL)
		{
			psJob->Find(uiWho)->uiWho = BEHAVIOUR_NONE;
		}
		psJob->uiAgainst = (psJob->uiAgainst == uiWho) ? (uint16)BEHAVIOUR_NONE : psJob->uiAgainst;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they were held up in their own home not long ago, and lie awake for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::SleepsBadly(uint16 uiWho) { return mpcWorld->GetCrimes()->IsMarked(uiWho, CMK_Awake); }


//////////////////////////////////////////////////////////////////////////
//
// Who'd do it, to whom and where, by the town.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonJobs::StartCar(uint16) { return false; }

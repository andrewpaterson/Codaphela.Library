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
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define DUTY_STRENGTH	150		//Of being at work, before what they're like.
#define BREAK_STRENGTH	255		//Of eating in the middle of their hours: they go back when they have.
#define BREAK_URGENCY	140
#define BREAK_FAR		15		//Minutes that they'd go for it.
#define TRAVEL_MOST		240		//Minutes they'd set off early by.
#define SPARE_MOST		25		//And what they'd add to that, the driven the most.
#define OUT_MOST		100		//Minutes that they'd leave work for something,
#define OUT_STARVING	170		//and for a meal however hungry they are: they go without sooner than lose their work.
#define TIME_SPARE		10		//Minutes that they'd be back or be off sooner by.
#define WAIT_MOST		90		//Minutes that they'd wait there for their hours to begin,
#define WAIT_NEAR		10		//if they're no further off than this.
#define WAIT_STRENGTH	90
#define NO_CHOICE		20		//Of a need: they see to it whatever time it is.
#define RISE_SOONER		40		//Minutes before they set off that they get up.
#define NIGHT_SOONER	360		//Minutes before they get up that they go to bed, if that's sooner than they would.
#define LATE_MOST		45		//Minutes after them that nothing's said about,
#define AWAY_MOST		200		//and that they can be away in the middle of them,
#define EARLY_LEFT		60		//or be gone before the end.
#define SLEEPS_IN		25		//Minutes that the idle are late by, one day in SLEEPS_IN_ONE.
#define SLEEPS_IN_ONE	6
#define BREAK_MINUTES	45
#define BREAK_LEVEL		195		//Of hunger: those who've had more than this work on.
#define ABSENT_DAYS		7
#define FORGET_DAYS		3		//That a mark's forgotten after.
#define HEAR_DAYS		4		//Without work, where there's nowhere to ask for it, before they hear of some.
#define POST_FAR		180		//Minutes from home.
#define WORK_STRENGTH	70		//Of looking for some.
#define DAY_BEGINS		(5 * 60)	//The hours that a post begins at for someone to sleep at night.
#define DAY_BEGUN		(12 * 60)
#define NIGHT_BEGINS	(24 * 60)
#define NIGHT_AFTER		120			//Minutes after work that the others' nights begin.
#define DRESS_MINUTES	4			//At the wardrobe.
#define NEARER_DAYS		5			//How often those who go far to work ask for a post that's nearer.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masPosts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Kill(void)
{
	masPosts.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::Write(CFileWriter* pcFile) { return masPosts.Write(pcFile); }
bool CPersonWork::Read(CFileReader* pcFile) { return masPosts.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Whose it is comes after, by Give.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::Add(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank)
{
	SPost*	psPost;

	psPost = masPosts.Add();
	psPost->sPlace = sPlace;
	psPost->sHours = *psHours;
	psPost->sHours.uiPad = 0;		//It's saved as it is in memory, and whoever made the hours needn't have set it.
	psPost->uiWho = BEHAVIOUR_NONE;
	psPost->uiWage = uiWage;
	psPost->uiWorkplace = POST_NO_WORKPLACE;
	psPost->uiDress = uiDress;
	psPost->uiRank = uiRank;
	psPost->uiTask = PTA_Work;
	psPost->uiMarks = POST_MARKS_NEW;
	return (uint16)(Num() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any they had, which is empty.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Give(uint16 uiWho, uint16 uiPost)
{
	if (mpcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
	{
		Get(mpcWorld->GetPerson(uiWho)->uiPost)->uiWho = BEHAVIOUR_NONE;
	}
	mpcWorld->GetPerson(uiWho)->uiPost = uiPost;
	mpcWorld->GetPerson(uiWho)->uiAtPost = mpcWorld->GetNow();
	if (uiPost != BEHAVIOUR_NONE)
	{
		Get(uiPost)->uiWho = uiWho;
		Get(uiPost)->uiMarks = POST_MARKS_NEW;
	}
	if (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Grown)
	{
		SetHoursFor(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who work at night sleep by day, and go back to the nights when they don't.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::SetHoursFor(uint16 uiWho)
{
	SCreature*	psCreature;
	SPost*		psPost;
	int16		iLater;

	psCreature = mpcWorld->GetCreature(uiWho);
	psPost = IsJob(uiWho) ? Get(mpcWorld->GetPerson(uiWho)->uiPost) : NULL;
	if ((psPost == NULL) || ((psPost->sHours.uiFrom >= DAY_BEGINS) && (psPost->sHours.uiFrom < DAY_BEGUN)))
	{
		if ((psCreature->iHours > NIGHT_OWL * 2) || (psCreature->iHours < -NIGHT_OWL * 2))
		{
			psCreature->iHours = 0;
		}
		return;
	}
	iLater = (int16)((int16)psPost->sHours.uiTo + NIGHT_AFTER - NIGHT_BEGINS);
	iLater = (int16)((iLater < -MINUTES_IN_DAY / 2) ? iLater + MINUTES_IN_DAY : iLater);
	psCreature->iHours = (int8)(iLater / 15);
}


//////////////////////////////////////////////////////////////////////////
//
// A place to work, and not at school.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsJob(uint16 uiWho)
{
	return (mpcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (Get(mpcWorld->GetPerson(uiWho)->uiPost)->uiWage != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they can't be put out of it, as whoever's place it is can't.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::Keeps(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// It's someone else's, if there's anyone there to have it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Lose(uint16 uiWho)
{
	uint16	uiPost;

	uiPost = mpcWorld->GetPerson(uiWho)->uiPost;
	if (uiPost != BEHAVIOUR_NONE)
	{
		Give(uiWho, BEHAVIOUR_NONE);
		Fill(uiPost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Forget(uint16 uiWho) { Lose(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// By one of the same workplace and the next rank there is below: the driven first, and among those the one who's been
// late the least.  Whoever delivers has work of another kind, and stays at it.  Theirs is filled in the same way, and the last one's left
// empty.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::Fill(uint16 uiPost)
{
	SPost*		psEmpty;
	SPost*		psPost;
	EScaleSide	eDriven;
	uint16		uiBest;
	uint16		uiScore;
	uint16		uiHighest;
	uint16		ui;

	while (uiPost != BEHAVIOUR_NONE)
	{
		psEmpty = Get(uiPost);
		if ((psEmpty->uiWorkplace == POST_NO_WORKPLACE) || (psEmpty->uiRank == 0))
		{
			return;
		}
		uiBest = BEHAVIOUR_NONE;
		uiHighest = 0;
		for (ui = 0; ui < Num(); ui++)
		{
			psPost = Get(ui);
			if ((psPost->uiWorkplace != psEmpty->uiWorkplace) || (psPost->uiRank >= psEmpty->uiRank) || (psPost->uiWage == 0) || (psPost->uiWho == BEHAVIOUR_NONE) || IsDriverTask(psPost->uiTask))
			{
				continue;
			}
			eDriven = GetScaleSide(mpcWorld->GetPerson(psPost->uiWho)->uiScales, PSC_Driven);
			uiScore = (uint16)(((uint16)psPost->uiRank << 5) + ((eDriven == SS_First) ? 16 : ((eDriven == SS_Second) ? 0 : 8)) + 7);
			uiScore = (uint16)(uiScore - ((psPost->uiMarks < POST_MARKS_MOST) ? psPost->uiMarks : 0));
			if (uiScore > uiHighest)
			{
				uiHighest = uiScore;
				uiBest = ui;
			}
		}
		if (uiBest != BEHAVIOUR_NONE)
		{
			Give(Get(uiBest)->uiWho, uiPost);
		}
		uiPost = uiBest;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they should be at their post in so many minutes, which is the same however often it's asked.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsDue(uint16 uiWho, uint16 uiMinutesSooner)
{
	uint16	uiDay;
	uint16	uiMinute;

	if (mpcWorld->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
	{
		return false;
	}
	uiDay = mpcWorld->GetDay();
	uiMinute = (uint16)(mpcWorld->GetMinuteOfDay() + uiMinutesSooner);
	if (uiMinute >= MINUTES_IN_DAY)
	{
		uiMinute = (uint16)(uiMinute - MINUTES_IN_DAY);
		uiDay++;
	}
	return IsDueAt(uiWho, uiDay, uiMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the hours of the post they have are then.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsDueAt(uint16 uiWho, uint16 uiDay, uint16 uiMinute)
{
	return FindInTimetable(&Get(mpcWorld->GetPerson(uiWho)->uiPost)->sHours, 1, uiDay, uiMinute, HashMix32(mpcWorld->GetSeed() + uiWho)) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they should have been, so many minutes ago.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::WasDue(uint16 uiWho, uint16 uiMinutesAgo)
{
	uint16	uiDay;
	uint16	uiMinute;

	uiDay = mpcWorld->GetDay();
	uiMinute = mpcWorld->GetMinuteOfDay();
	while (uiMinutesAgo > uiMinute)
	{
		if (uiDay == 0)
		{
			return false;
		}
		uiDay--;
		uiMinutesAgo = (uint16)(uiMinutesAgo - uiMinute);
		uiMinute = MINUTES_IN_DAY;
	}
	return IsDueAt(uiWho, uiDay, (uint16)(uiMinute - uiMinutesAgo));
}


//////////////////////////////////////////////////////////////////////////
//
// How long ago their post's hours began, and less than 0 if they haven't.  It's only for one who's due there or is
// about to be.
//
//////////////////////////////////////////////////////////////////////////
int16 CPersonWork::GetShiftMinute(uint16 uiWho)
{
	int16	iMinute;

	iMinute = (int16)((int16)mpcWorld->GetMinuteOfDay() - (int16)Get(mpcWorld->GetPerson(uiWho)->uiPost)->sHours.uiFrom);
	if (iMinute < -EARLY_MOST * 2)
	{
		iMinute = (int16)(iMinute + MINUTES_IN_DAY);
	}
	else if (iMinute >= MINUTES_IN_DAY - EARLY_MOST * 2)
	{
		iMinute = (int16)(iMinute - MINUTES_IN_DAY);
	}
	return iMinute;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's about the middle of their hours and they haven't eaten.  Not everyone goes at once.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsMealBreak(uint16 uiWho)
{
	SPost*	psPost;
	int16	iLong;
	int16	iInto;

	if ((mpcWorld->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiWho)->auiLevels[CN_Hunger] > BREAK_LEVEL) || !IsDue(uiWho, 0))
	{
		return false;
	}
	psPost = Get(mpcWorld->GetPerson(uiWho)->uiPost);
	iLong = (int16)((int16)psPost->sHours.uiTo - (int16)psPost->sHours.uiFrom);
	iLong = (int16)((iLong <= 0) ? iLong + MINUTES_IN_DAY : iLong);
	iInto = (int16)(GetShiftMinute(uiWho) - iLong / 2 + (int16)((uiWho & 3) * 20));
	return (iInto >= 0) && (iInto < BREAK_MINUTES);
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes they allow to get to their post from where they are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetWayToPost(uint16 uiWho)
{
	uint16	uiTravel;

	uiTravel = mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), Get(mpcWorld->GetPerson(uiWho)->uiPost)->sPlace);
	return (uiTravel > TRAVEL_MOST) ? (uint16)TRAVEL_MOST : uiTravel;
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes that go on getting dressed for it, if they aren't yet.  In a house that's shared their wardrobe can be some way off.
// A town may have more for them to do first.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetToBeReady(uint16 uiWho)
{
	SPerson*	psPerson;

	psPerson = mpcWorld->GetPerson(uiWho);
	if (!mpcWorld->IsHome(uiWho) || (psPerson->uiWardrobe == ITEM_NONE) || (psPerson->uiDress == Get(psPerson->uiPost)->uiDress))
	{
		return 0;
	}
	return (uint16)(mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetItems()->GetHolder(psPerson->uiWardrobe)->sPlace) + DRESS_MINUTES);
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes that they'd be there before their hours begin, if the way there took as long as they allow for.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetSpare(uint16 uiWho)
{
	EScaleSide	eDriven;

	eDriven = GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Driven);
	return (uint16)((eDriven == SS_First) ? SPARE_MOST : ((eDriven == SS_Second) ? 5 : 15));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be back at work soon enough, or could still be there in time for their hours, if they went and did that first.  They
// know how long the ways to their work are, so from there it's taken to be as far as the way back.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::HasTimeFor(uint16 uiWho, uint32 uiOffer)
{
	const STaskKind*	psTask;
	SOffer*				psOffer;
	SPlace				sPost;
	uint16				uiMinutes;
	uint16				uiThere;
	uint16				uiBack;
	int32				iTicks;
	uint8				ui;
	bool				bNoChoice;

	psOffer = mpcWorld->GetOffers()->Get(uiOffer);
	bNoChoice = (psOffer->uiNeed != NEED_NONE) && (psOffer->uiNeed != CN_Tiredness) && (mpcWorld->GetCreature(uiWho)->auiLevels[psOffer->uiNeed] < NO_CHOICE);
	if (!IsJob(uiWho) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiOffer == uiOffer) || (psOffer->uiNeed == NEED_NONE) || (bNoChoice && (psOffer->uiNeed != CN_Hunger)) ||
		(!IsDue(uiWho, 0) && !IsDue(uiWho, OUT_MOST) && !IsDue(uiWho, TRAVEL_MOST + OUT_MOST)))
	{
		return true;
	}
	if (psOffer->uiNeed == CN_Tiredness)
	{
		return !IsTimeToRise(uiWho);
	}
	psTask = mpcWorld->GetTask(psOffer->uiTask);
	iTicks = 0;
	for (ui = 0; ui < psTask->uiSteps; ui++)
	{
		iTicks += (psTask->asSteps[ui].uiAct == TA_Wait) ? GetStepTicks(&psTask->asSteps[ui]) / 2 : GetStepTicks(&psTask->asSteps[ui]);
		if ((psTask->asSteps[ui].uiFlags & TS_LAST) != 0)
		{
			break;
		}
	}
	sPost = Get(mpcWorld->GetPerson(uiWho)->uiPost)->sPlace;
	uiBack = mpcWorld->GetDistance(uiWho, psOffer->sPlace, sPost);
	uiThere = mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), psOffer->sPlace);
	uiMinutes = (uint16)(TIME_SPARE + iTicks / TICKS_IN_MINUTE + uiBack + ((IsAtPost(uiWho) && (uiBack > uiThere)) ? uiBack : uiThere));
	if (bNoChoice)
	{
		return IsDue(uiWho, 0) ? (uiMinutes <= OUT_STARVING) : ((uiMinutes <= LATE_MOST) || !IsDue(uiWho, (uint16)(uiMinutes - LATE_MOST)));
	}
	return IsDue(uiWho, 0) ? (uiMinutes <= OUT_MOST) : !IsDue(uiWho, uiMinutes);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've to be at their post before long, however little they've slept, or can't sleep.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsTimeToRise(uint16 uiWho)
{
	uint16	uiTravel;

	if (mpcWorld->GetGrief()->IsSleepless(uiWho))
	{
		return true;
	}
	if ((mpcWorld->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || !IsDue(uiWho, TRAVEL_MOST + SPARE_MOST + RISE_SOONER) || mpcWorld->GetGrief()->StaysHome(uiWho))
	{
		return false;
	}
	uiTravel = (uint16)(GetWayToPost(uiWho) + GetToBeReady(uiWho) + GetSpare(uiWho));
	return IsDue(uiWho, (uint16)(uiTravel + RISE_SOONER)) || IsDue(uiWho, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsEarlyNight(uint16 uiWho)
{
	if (!IsJob(uiWho) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || IsDue(uiWho, 0) || !IsDue(uiWho, TRAVEL_MOST + SPARE_MOST + RISE_SOONER + NIGHT_SOONER))
	{
		return false;
	}
	return IsDue(uiWho, (uint16)(GetWayToPost(uiWho) + GetToBeReady(uiWho) + GetSpare(uiWho) + RISE_SOONER + NIGHT_SOONER)) && !IsTimeToRise(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsAtPost(uint16 uiWho)
{
	return (mpcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && mpcWorld->GetPlace(uiWho).Is(Get(mpcWorld->GetPerson(uiWho)->uiPost)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've come in and are at what they do there, wherever that takes them, and not on their way to it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsWorking(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	return ((psDoing->sWant.uiTask == PTA_NapAtPost) && IsAtPost(uiWho)) || (IsWorkTask(psDoing->sWant.uiTask) && (psDoing->uiStep > 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has that post and is at work in it now.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetAtWork(uint16 uiPost)
{
	uint16	uiWho;

	uiWho = Get(uiPost)->uiWho;
	return ((uiWho != BEHAVIOUR_NONE) && IsWorking(uiWho)) ? uiWho : BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They've the day's wage from when they first come in.  It's counted against them if that was late, if they'd been away
// long, or if they'd left early the last time.  False if it's once too often, or there's nothing to do there now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::ClockOn(uint16 uiWho)
{
	SPerson*	psPerson;
	SPost*		psPost;
	uint16		uiAway;
	int16		iInto;
	bool		bBack;
	bool		bMark;

	psPerson = mpcWorld->GetPerson(uiWho);
	if (!IsJob(uiWho) || (!IsDue(uiWho, 0) && !IsDue(uiWho, EARLY_MOST)))
	{
		return false;
	}
	psPost = Get(psPerson->uiPost);
	uiAway = (uint16)(mpcWorld->GetNow() - psPerson->uiAtPost);
	iInto = GetShiftMinute(uiWho);
	bBack = (int32)uiAway <= (int32)iInto + EARLY_MOST;
	if (psPost->uiMarks == POST_MARKS_NEW)
	{
		psPost->uiMarks = 0;
		bBack = false;
		bMark = false;
	}
	else if (bBack)
	{
		bMark = (uiAway > AWAY_MOST) && !IsDriverTask(psPost->uiTask);
	}
	else
	{
		bMark = (iInto > LATE_MOST) || (WasDue(uiWho, uiAway) && (uiAway > EARLY_LEFT) && WasDue(uiWho, (uint16)(uiAway - EARLY_LEFT)));
	}
	psPerson->uiAtPost = mpcWorld->GetNow();
	psPost->uiMarks = (uint8)(psPost->uiMarks + ((bMark && (psPost->uiMarks < POST_MARKS_MOST)) ? 1 : 0));
	if ((psPost->uiMarks >= POST_MARKS_MOST) && !Keeps(uiWho))
	{
		Lose(uiWho);
		return false;
	}
	if (!bBack)
	{
		mpcWorld->EarnCash(uiWho, psPost->uiWage, MW_Employer);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a day, each in a minute of their own.  A mark's forgotten after some days, and a post is lost by those who are never
// there or live too far from it now, though not while they're out on a round for it.  A taxi's kept at home, so its driver never does.
// Those with none hear of some from somebody, if there's nowhere to ask.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::PassDay(uint16 uiWho)
{
	SPost*	psPost;
	bool	bFar;

	if (mpcWorld->GetCreature(uiWho)->uiUnwell != 0)
	{
		return;
	}
	if ((mpcWorld->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcWorld->GetGangs()->GetOf(uiWho) == GANG_NONE) && (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Grown) && ((uint16)(mpcWorld->GetNow() - mpcWorld->GetPerson(uiWho)->uiAtPost) > HEAR_DAYS * MINUTES_IN_DAY) && mpcWorld->HasHome(uiWho) && !IsOfficeNear(uiWho))
	{
		AskFor(uiWho);
		return;
	}
	if (!IsJob(uiWho))
	{
		return;
	}
	psPost = Get(mpcWorld->GetPerson(uiWho)->uiPost);
	if (((mpcWorld->GetDay() + uiWho) % FORGET_DAYS == 0) && (psPost->uiMarks > 0) && (psPost->uiMarks != POST_MARKS_NEW))
	{
		psPost->uiMarks--;
	}
	if (IsDriverTask(mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask))
	{
		return;
	}
	bFar = (psPost->uiTask != PTA_DriveTaxi) && (mpcWorld->GetCouples()->FindMove(uiWho) == NULL) && (GetWayToWork(uiWho, mpcWorld->GetPerson(uiWho)->uiPost) > POST_FAR + EARLY_MOST);
	if (!Keeps(uiWho) && (((uint16)(mpcWorld->GetNow() - mpcWorld->GetPerson(uiWho)->uiAtPost) > ABSENT_DAYS * MINUTES_IN_DAY) || bFar))
	{
		Lose(uiWho);
	}
	else if ((mpcWorld->GetDay() + uiWho) % NEARER_DAYS == 0)
	{
		LookNearer(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who go a long way to work change to a post that's not half as far, if there's one empty that pays about as well.  Whoever has
// risen where they are stays.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::LookNearer(uint16 uiWho)
{
	SPost*	psPost;
	uint16	uiNearer;
	uint16	uiFar;

	psPost = Get(mpcWorld->GetPerson(uiWho)->uiPost);
	if ((psPost->uiRank != 0) || Keeps(uiWho) || IsDriverTask(psPost->uiTask))
	{
		return;
	}
	uiFar = GetWayToWork(uiWho, mpcWorld->GetPerson(uiWho)->uiPost);
	if (uiFar <= FAR_FROM_WORK)
	{
		return;
	}
	uiNearer = Find(uiWho);
	if ((uiNearer != BEHAVIOUR_NONE) && (GetWayToWork(uiWho, uiNearer) <= uiFar / 2) && ((int32)Get(uiNearer)->uiWage * 4 >= (int32)psPost->uiWage * 3))
	{
		Give(uiWho, uiNearer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To be at their post, unless they're ill.  They set off in time to be there, the driven sooner and the idle later or
// sometimes much too late, and it's stronger with some than with others and on some days than on others.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::FindDuty(uint16 uiWho, SWant* psWant)
{
	SPost*		psPost;
	SWant		sWant;
	EScaleSide	eDriven;
	uint32		uiToday;
	uint16		uiTravel;
	uint8		uiStrength;
	bool		bSchool;

	if ((mpcWorld->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || mpcWorld->GetGrief()->StaysHome(uiWho))
	{
		return;
	}
	psPost = Get(mpcWorld->GetPerson(uiWho)->uiPost);
	bSchool = !IsJob(uiWho);
	eDriven = GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Driven);
	uiToday = HashMix32(mpcWorld->GetSeed() + uiWho + ((uint32)mpcWorld->GetDay() << 16));
	uiTravel = 0;
	if (!IsAtPost(uiWho))
	{
		uiTravel = (uint16)(GetWayToPost(uiWho) + GetToBeReady(uiWho) + GetSpare(uiWho));
		if (!bSchool && (eDriven == SS_Second) && ((uint16)(uiToday >> 8) % SLEEPS_IN_ONE == 0) && !IsWorking(uiWho))
		{
			uiTravel = (uiTravel > SLEEPS_IN) ? (uint16)(uiTravel - SLEEPS_IN) : (uint16)0;
		}
		if (IsDue(uiWho, 0) && !IsDue(uiWho, uiTravel))
		{
			return;  //It'd be over by the time they were there.
		}
	}
	if (!IsDue(uiWho, uiTravel))
	{
		if (!bSchool && IsDue(uiWho, WAIT_MOST) && (mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), psPost->sPlace) <= WAIT_NEAR))
		{
			sWant.Init(PTA_AwaitWork, WAIT_STRENGTH, ITEM_NONE, BL_Duty, PDU_Work, BEHAVIOUR_NONE);
			KeepStronger(psWant, &sWant);
		}
		return;
	}
	uiStrength = ScaleAmount((uint8)(bSchool ? SCHOOL_STRENGTH : DUTY_STRENGTH), eDriven, 40);
	uiStrength = (uint8)(uiStrength + ((uint8)uiToday & 31));
	sWant.Init(bSchool ? (uint16)PTA_Study : psPost->uiTask, uiStrength, ITEM_NONE, BL_Duty, (uint8)(bSchool ? PDU_School : PDU_Work), BEHAVIOUR_NONE);
	KeepStronger(psWant, &sWant);
	FindMeal(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of their hours, whatever there is to eat near by comes before the rest.  Where there's nothing they've brought it with them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::FindMeal(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	ui;

	if (!IsMealBreak(uiWho))
	{
		return;
	}
	for (ui = 0; ui < CN_Num; ui++)
	{
		auiUrgencies[ui] = (uint8)((ui == CN_Hunger) ? BREAK_URGENCY : 0);
	}
	if (mpcWorld->ChooseAround(uiWho, auiUrgencies, &sWant) && (mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetOffers()->Get(sWant.uiOffer)->sPlace) <= BREAK_FAR))
	{
		sWant.uiStrength = BREAK_STRENGTH;
		KeepStronger(psWant, &sWant);
	}
	else if (IsLunchBrought(uiWho))
	{
		sWant.Init(PTA_EatLunch, BREAK_STRENGTH, ITEM_NONE, BL_Need, CN_Hunger, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at work with a meal of their own that they're hungry enough for, which anybody has who could pay for it.  Whoever drives for
// their work eats at a stop.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsLunchBrought(uint16 uiWho)
{
	return (IsWorking(uiWho) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_EatLunch)) && !IsDriverTask(Get(mpcWorld->GetPerson(uiWho)->uiPost)->uiTask) && (mpcWorld->GetCreature(uiWho)->auiLevels[CN_Hunger] < LUNCH_HUNGRY) &&
		(mpcWorld->GetHouseholdOf(uiWho)->iMoney >= GetLunchPrice(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// It's from their own kitchen.  A town knows who has none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetLunchPrice(uint16) { return PRICE_OF_MEAL; }


//////////////////////////////////////////////////////////////////////////
//
// One with no work goes to ask for some, the driven the next day and the idle after some days.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWork::FindWant(uint16 uiWho, SWant* psWant)
{
	SWant		sWant;
	EScaleSide	eDriven;
	uint32		uiOffice;
	uint16		uiWait;

	if ((mpcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) || (mpcWorld->GetGangs()->GetOf(uiWho) != GANG_NONE) || (mpcWorld->GetCreature(uiWho)->uiAge != CAG_Grown) || (mpcWorld->GetCreature(uiWho)->uiUnwell != 0) || mpcWorld->IsNight(uiWho) || IsNeededAtHome(uiWho))
	{
		return;
	}
	eDriven = GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Driven);
	uiWait = (uint16)((eDriven == SS_First) ? 1 : ((eDriven == SS_Second) ? 5 : 2));
	if ((uint16)(mpcWorld->GetNow() - mpcWorld->GetPerson(uiWho)->uiAtPost) < (uint16)(uiWait * MINUTES_IN_DAY - MINUTES_IN_DAY / 2))
	{
		return;
	}
	if (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_FindWork)
	{
		uiOffice = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiOffer;
	}
	else
	{
		uiOffice = FindOffice(uiWho);
	}
	if (uiOffice != ITEM_NONE)
	{
		sWant.Init(PTA_FindWork, ScaleAmount(WORK_STRENGTH, eDriven, 80), uiOffice, BL_Duty, PDU_FindWork, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the others who are grown all work, so that there'd be nobody with a baby that has nowhere else to be.  Somebody on their
// own has to work whether or not.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsNeededAtHome(uint16 uiWho)
{
	uint16	uiThem;
	bool	bBaby;
	bool	bEarner;

	if (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE)
	{
		return false;
	}
	bBaby = false;
	bEarner = false;
	for (uiThem = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiThem != BEHAVIOUR_NONE; uiThem = mpcWorld->GetHouseholds()->GetNext(uiThem))
	{
		if ((mpcWorld->GetCreature(uiThem)->uiAge == CAG_Baby) && (mpcWorld->GetPerson(uiThem)->uiPost == BEHAVIOUR_NONE))
		{
			bBaby = true;
		}
		else if ((uiThem != uiWho) && (mpcWorld->GetCreature(uiThem)->uiAge >= CAG_Grown))
		{
			if (mpcWorld->GetPerson(uiThem)->uiPost == BEHAVIOUR_NONE)
			{
				return false;
			}
			bEarner = true;
		}
	}
	return bBaby && bEarner;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody who has a baby goes on rounds, as they'd be out for too long.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::MayTake(uint16 uiWho, uint16 uiPost) { return !IsDriverTask(Get(uiPost)->uiTask) || !mpcWorld->HasBaby(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
// The offer of a place in a queue for work, or ITEM_NONE where there's nowhere to ask, or it's shut.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWork::FindOffice(uint16 uiWho)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's somewhere to ask for work that they could go to from home, on a day when it's open.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::IsOfficeNear(uint16 uiWho) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// They've what there is, or go away and come back another day.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWork::AskFor(uint16 uiWho)
{
	uint16	uiPost;

	mpcWorld->GetPerson(uiWho)->uiAtPost = mpcWorld->GetNow();
	uiPost = Find(uiWho);
	if (uiPost != BEHAVIOUR_NONE)
	{
		Give(uiWho, uiPost);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The minutes from their home to a post, theirs or one that they might take, whatever time it is now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::GetWayToWork(uint16 uiWho, uint16 uiPost) { return mpcWorld->GetDistance(uiWho, mpcWorld->GetCreature(uiWho)->sHome, Get(uiPost)->sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Of the empty posts that they can get to from home, the nearest of the lowest rank.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWork::Find(uint16 uiWho)
{
	SPost*	psPost;
	uint16	uiFound;
	uint16	uiFar;
	uint16	uiNearest;
	uint16	ui;
	uint8	uiRank;

	uiFound = BEHAVIOUR_NONE;
	uiNearest = POST_FAR + 1;
	uiRank = 0xff;
	for (ui = 0; ui < Num(); ui++)
	{
		psPost = Get(ui);
		if ((psPost->uiWho != BEHAVIOUR_NONE) || (psPost->uiWage == 0) || (psPost->uiRank > uiRank) || !MayTake(uiWho, ui))
		{
			continue;
		}
		uiFar = GetWayToWork(uiWho, ui);
		if ((uiFar <= POST_FAR) && ((psPost->uiRank < uiRank) || (uiFar < uiNearest)))
		{
			uiFound = ui;
			uiNearest = uiFar;
			uiRank = psPost->uiRank;
		}
	}
	return uiFound;
}
SPost* CPersonWork::Get(uint16 uiPost) { return masPosts.Get(uiPost); }
uint16 CPersonWork::Num(void) { return (uint16)masPosts.NumElements(); }

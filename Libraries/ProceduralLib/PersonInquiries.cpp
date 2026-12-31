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
// Killings that nobody's told the police who did: a detective asks round for some days, and whoever saw it may say after all.
//
//////////////////////////////////////////////////////////////////////////
#include "PersonTasks.h"
#include "PersonWorld.h"


#define ASKS_FROM			(9 * 60)
#define ASKS_TO				(16 * 60)
#define ASKS_EACH			10			//Minutes between one look for a detective and the next.
#define ASKS_DAYS			6			//Until they let it lie.
#define SAYS_WITH_NERVE		25			//Of 100 who saw it, how many say so when they're asked,
#define SAYS				10			//those without the nerve for it,
#define SAYS_SOMEBODY		5			//and how often somebody else where it was turns out to know.
#define SILENT_WITH_NERVE	25			//Of 100 who see somebody of a gang do something, how many tell nobody of it,
#define SILENT				65			//and the same of those without the nerve.
#define ASKED_BY			150			//Minutes that a detective would walk.  They ask by telephone if it's farther.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonInquiries::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masInquiries.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonInquiries::Kill(void)
{
	masInquiries.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::Write(CFileWriter* pcFile) { return masInquiries.Write(pcFile); }
bool CPersonInquiries::Read(CFileReader* pcFile) { return masInquiries.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonInquiries::Num(void) const { return masInquiries.NumElements(); }
SInquiry* CPersonInquiries::Get(size uiInquiry) { return masInquiries.Get(uiInquiry); }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever saw it is too frightened of who did it to say.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::IsKeptQuiet(uint16 uiTells, uint16 uiWho)
{
	return (mpcWorld->GetGangs()->GetOf(uiWho) != GANG_NONE) && (uiTells != BEHAVIOUR_NONE) && (mpcWorld->Random(0, 99) < (mpcWorld->HasNerve(uiTells) ? SILENT_WITH_NERVE : SILENT));
}


//////////////////////////////////////////////////////////////////////////
//
// The police know that somebody was killed, but not who did it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonInquiries::Add(uint16 uiWho, uint16 uiAgainst, uint16 uiWitness)
{
	SInquiry	sInquiry;

	sInquiry.sPlace = mpcWorld->GetPlace(uiWho);
	sInquiry.uiWho = uiWho;
	sInquiry.uiAgainst = uiAgainst;
	sInquiry.uiWitness = uiWitness;
	sInquiry.uiDetective = BEHAVIOUR_NONE;
	sInquiry.uiDay = mpcWorld->GetDay();
	sInquiry.uiLast = (uint16)(mpcWorld->GetDay() - 1);
	masInquiries.Add(&sInquiry);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody isn't in the town any more.
//
//////////////////////////////////////////////////////////////////////////
void CPersonInquiries::Forget(uint16 uiWho)
{
	SInquiry*	psInquiry;
	size		ui;

	for (ui = masInquiries.NumElements(); ui > 0; ui--)
	{
		psInquiry = masInquiries.Get(ui - 1);
		if (psInquiry->uiWho == uiWho)
		{
			masInquiries.RemoveAt(ui - 1);
			continue;
		}
		psInquiry->uiAgainst = (psInquiry->uiAgainst == uiWho) ? (uint16)BEHAVIOUR_NONE : psInquiry->uiAgainst;
		psInquiry->uiWitness = (psInquiry->uiWitness == uiWho) ? (uint16)BEHAVIOUR_NONE : psInquiry->uiWitness;
		psInquiry->uiDetective = (psInquiry->uiDetective == uiWho) ? (uint16)BEHAVIOUR_NONE : psInquiry->uiDetective;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one that a detective's on, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SInquiry* CPersonInquiries::FindOf(uint16 uiDetective)
{
	size	ui;

	for (ui = 0; ui < masInquiries.NumElements(); ui++)
	{
		if (masInquiries.Get(ui)->uiDetective == uiDetective)
		{
			return masInquiries.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::MayBeAsked(uint16 uiWho)
{
	return (uiWho != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(uiWho)->uiLife == CLF_Well) && !mpcWorld->IsAsleep(uiWho) && !mpcWorld->GetCases()->IsLockedUp(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever saw it, or else where it was.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::FindToAsk(uint16 uiDetective, SPlace* psDest)
{
	SInquiry*	psInquiry;

	psInquiry = FindOf(uiDetective);
	if (psInquiry == NULL)
	{
		return false;
	}
	*psDest = MayBeAsked(psInquiry->uiWitness) ? mpcWorld->GetPlace(psInquiry->uiWitness) : psInquiry->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The police go after whoever did it from when somebody says who it was.  False if nobody does.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::Ask(uint16 uiDetective)
{
	SInquiry*	psInquiry;
	SInquiry	sInquiry;
	int32		iSays;

	psInquiry = FindOf(uiDetective);
	if (psInquiry == NULL)
	{
		return false;
	}
	psInquiry->uiDetective = BEHAVIOUR_NONE;
	iSays = MayBeAsked(psInquiry->uiWitness) ? (mpcWorld->HasNerve(psInquiry->uiWitness) ? SAYS_WITH_NERVE : SAYS) : SAYS_SOMEBODY;
	if ((mpcWorld->Random(0, 99) >= iSays) || (mpcWorld->GetCases()->Num() >= CASES_MOST))
	{
		return false;
	}
	sInquiry = *psInquiry;
	masInquiries.RemoveAt((size)(psInquiry - masInquiries.Get(0)));
	mpcWorld->GetCases()->AddTold(sInquiry.uiWho, sInquiry.uiAgainst, CK_Killing);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's no use asking any more: it's too long ago, or whoever did it is dead or caught for something else.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonInquiries::IsOver(SInquiry* psInquiry)
{
	return ((uint16)(mpcWorld->GetDay() - psInquiry->uiDay) >= ASKS_DAYS) || (mpcWorld->GetCreature(psInquiry->uiWho)->uiLife >= CLF_Dead) || mpcWorld->GetPrison()->IsIn(psInquiry->uiWho) || (mpcWorld->GetCases()->FindOf(psInquiry->uiWho, CS_Caught) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Each is asked about once a day, by one detective.
//
//////////////////////////////////////////////////////////////////////////
void CPersonInquiries::Pass(void)
{
	SInquiry*	psInquiry;
	SPlace		sPlace;
	SWant		sWant;
	uint16		uiDetective;
	size		ui;

	for (ui = masInquiries.NumElements(); ui > 0; ui--)
	{
		psInquiry = masInquiries.Get(ui - 1);
		if (IsOver(psInquiry))
		{
			masInquiries.RemoveAt(ui - 1);
			continue;
		}
		if ((psInquiry->uiDetective != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(psInquiry->uiDetective)->sWant.uiTask != PTA_AskRound))
		{
			Ask(psInquiry->uiDetective);		//They couldn't get there, and telephoned.
			continue;
		}
		if ((psInquiry->uiDetective != BEHAVIOUR_NONE) || (psInquiry->uiLast == mpcWorld->GetDay()) || (mpcWorld->GetMinuteOfDay() < ASKS_FROM) || (mpcWorld->GetMinuteOfDay() >= ASKS_TO) || (mpcWorld->GetMinuteOfDay() % ASKS_EACH != 0))
		{
			continue;
		}
		uiDetective = mpcWorld->FindDetective(MayBeAsked(psInquiry->uiWitness) ? mpcWorld->GetPlace(psInquiry->uiWitness) : psInquiry->sPlace);
		if (uiDetective == BEHAVIOUR_NONE)
		{
			continue;
		}
		psInquiry->uiLast = mpcWorld->GetDay();
		psInquiry->uiDetective = uiDetective;
		FindToAsk(uiDetective, &sPlace);
		if (mpcWorld->GetDistance(uiDetective, mpcWorld->GetPlace(uiDetective), sPlace) > ASKED_BY)
		{
			Ask(uiDetective);
			continue;
		}
		mpcWorld->GetSteps()->Drop(mpcWorld, uiDetective);
		sWant.Init(PTA_AskRound, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Work, BEHAVIOUR_NONE);
		mpcWorld->Begin(uiDetective, &sWant);
	}
}

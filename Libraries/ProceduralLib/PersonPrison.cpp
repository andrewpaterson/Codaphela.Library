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
// Prison: what those in it do all day, who comes to see them, and what becomes of their work, their home and their children meanwhile.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/IntegerHelper.h"
#include "PersonWorld.h"


#define LET_OUT				(10 * 60)		//When those who've served their time go, an hour of them,
#define PRISON_ROUND		(8 * 60)		//and when each day it's seen to who comes, and who has their children.
#define VISIT_FROM			(13 * 60 + 30)	//When the first visitors talk.  They set out in time for it.
#define VISIT_TO			(16 * 60 + 15)	//They're gone by then.
#define VISIT_LONG			55				//How long a booth's one visitor's.
#define VISIT_FETCHED		15				//How long before that whoever's visited is sent there.
#define VISIT_EACH			3				//Days, at least, from one visit to the next.
#define VISIT_FAR			(5 * 60)		//Minutes, by whatever way's quickest for them.  Nobody comes from any farther.
#define VISIT_STRENGTH		150
#define VISIT_FEELING		4				//How much closer it brings them.
#define SITTINGS			2				//Those in one eat, and are in the yard, while the others aren't.


//When something's done, by both sittings or by one of them.
struct SPrisonHours
{
	uint16	uiFrom;
	uint16	uiTo;
	uint16	uiTask;			//EPersonTask.
	uint8	uiSitting;		//SITTINGS for all of them.
};


//They're in their cell for the rest of it.
static const SPrisonHours	gasPrisonHours[] =
{
	{0,				6 * 60 + 30,	PTA_PrisonSleep,	SITTINGS},
	{7 * 60,		7 * 60 + 50,	PTA_PrisonEat,		0},
	{7 * 60 + 55,	8 * 60 + 45,	PTA_PrisonEat,		1},
	{9 * 60,		11 * 60 + 30,	PTA_PrisonYard,		0},
	{12 * 60,		12 * 60 + 50,	PTA_PrisonEat,		0},
	{12 * 60 + 55,	13 * 60 + 45,	PTA_PrisonEat,		1},
	{14 * 60,		16 * 60 + 30,	PTA_PrisonYard,		1},
	{17 * 60 + 15,	18 * 60 + 5,	PTA_PrisonEat,		0},
	{18 * 60 + 10,	19 * 60,		PTA_PrisonEat,		1},
	{21 * 60 + 30,	MINUTES_IN_DAY,	PTA_PrisonSleep,	SITTINGS},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	masPrisoners.Init();
	masLeftChildren.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::Kill(void)
{
	masLeftChildren.Kill();
	masPrisoners.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::Write(CFileWriter* pcFile) { return masPrisoners.Write(pcFile) && masLeftChildren.Write(pcFile); }
bool CPersonPrison::Read(CFileReader* pcFile) { return masPrisoners.Read(pcFile) && masLeftChildren.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Those in the prison, in no order.
//
//////////////////////////////////////////////////////////////////////////
size CPersonPrison::Num(void) const { return masPrisoners.NumElements(); }
SPrisoner* CPersonPrison::Get(size uiPrisoner) { return masPrisoners.Get(uiPrisoner); }
size CPersonPrison::NumLeftChildren(void) const { return masLeftChildren.NumElements(); }
SLeftChild* CPersonPrison::GetLeftChild(size uiChild) { return masLeftChildren.Get(uiChild); }
bool CPersonPrison::IsIn(uint16 uiWho) { return mpcWorld->GetCrimes()->IsMarked(uiWho, CMK_Prison); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if they aren't in it.
//
//////////////////////////////////////////////////////////////////////////
SPrisoner* CPersonPrison::Find(uint16 uiWho)
{
	size	ui;

	if (!IsIn(uiWho))
	{
		return NULL;
	}
	for (ui = 0; ui < masPrisoners.NumElements(); ui++)
	{
		if (masPrisoners.Get(ui)->uiWho == uiWho)
		{
			return masPrisoners.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whom somebody's to see there today, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SPrisoner* CPersonPrison::FindVisited(uint16 uiWho)
{
	size	ui;

	if (!mpcWorld->GetCrimes()->IsMarked(uiWho, CMK_Visits))
	{
		return NULL;
	}
	for (ui = 0; ui < masPrisoners.NumElements(); ui++)
	{
		if (masPrisoners.Get(ui)->uiVisitor == uiWho)
		{
			return masPrisoners.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've got to where the two of them talk.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::IsAtBooth(uint16 uiWho, uint16 uiTask) { return (uiWho != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == uiTask) && (mpcWorld->GetSteps()->Get(uiWho)->uiStep > 0); }


//////////////////////////////////////////////////////////////////////////
//
// What they're to do now: they've no say in it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonPrison::GetTask(SPrisoner* psPrisoner)
{
	const SPrisonHours*	psHours;
	size				ui;

	if ((psPrisoner->uiVisitor != BEHAVIOUR_NONE) && (mpcWorld->GetSteps()->Get(psPrisoner->uiVisitor)->sWant.uiTask == PTA_VisitPrison) &&
		(IsAtBooth(psPrisoner->uiVisitor, PTA_VisitPrison) || (mpcWorld->GetMinuteOfDay() + VISIT_FETCHED >= psPrisoner->uiVisitAt)))
	{
		return PTA_PrisonVisited;
	}
	for (ui = 0; ui < sizeof(gasPrisonHours) / sizeof(gasPrisonHours[0]); ui++)
	{
		psHours = &gasPrisonHours[ui];
		if ((mpcWorld->GetMinuteOfDay() >= psHours->uiFrom) && (mpcWorld->GetMinuteOfDay() < psHours->uiTo) && ((psHours->uiSitting == SITTINGS) || (psHours->uiSitting == psPrisoner->uiWho % SITTINGS)))
		{
			return psHours->uiTask;
		}
	}
	return PTA_InPrisonCell;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's in prison, or comes to see somebody there, has done with what they're at.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::IsEnough(uint16 uiWho)
{
	SPrisoner*	psPrisoner;
	uint16		uiTask;

	uiTask = mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask;
	if (uiTask == PTA_VisitPrison)
	{
		return (FindVisited(uiWho) == NULL) || IsAtBooth(mpcWorld->GetThem(uiWho), PTA_PrisonVisited);
	}
	psPrisoner = Find(uiWho);
	return (psPrisoner == NULL) || (GetTask(psPrisoner) != uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the children of somebody's home would have nobody grown there without them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::LeavesChildren(uint16 uiWho)
{
	uint16	uiOther;
	bool	bChildren;

	bChildren = false;
	for (uiOther = mpcWorld->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		if (mpcWorld->GetCreature(uiOther)->uiAge < CAG_Grown)
		{
			bChildren = true;
		}
		else if ((uiOther != uiWho) && !IsIn(uiOther))
		{
			return false;
		}
	}
	return bChildren;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's sent there who'd leave children with nobody to go to.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::MayGo(uint16 uiWho) { return (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !LeavesChildren(uiWho) || (mpcWorld->GetEstate()->FindClosest(mpcWorld->GetPerson(uiWho)->uiHousehold, uiWho) != BEHAVIOUR_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// They've come to the end of the way there.  Their work's somebody else's, and their children go to somebody.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::GoInside(SCase* psCase)
{
	SPrisoner	sPrisoner;

	sPrisoner.sBunk = psCase->sPlace;
	sPrisoner.uiWho = psCase->uiWho;
	sPrisoner.uiFrom = mpcWorld->GetDay();
	sPrisoner.uiOut = (uint16)(mpcWorld->GetDay() + psCase->uiDays);
	sPrisoner.uiVisitor = BEHAVIOUR_NONE;
	sPrisoner.uiVisited = mpcWorld->GetDay();
	sPrisoner.uiKind = psCase->uiKind;
	sPrisoner.uiBooth = 0;
	sPrisoner.uiVisitAt = 0;
	masPrisoners.Add(&sPrisoner);
	mpcWorld->GetCrimes()->Mark(sPrisoner.uiWho, CMK_Prison);
	mpcWorld->GetWork()->Lose(sPrisoner.uiWho);
	mpcWorld->DressFor(sPrisoner.uiWho, PDR_Prisoner);
	SendChildren(sPrisoner.uiWho);
	mpcWorld->Decide(sPrisoner.uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The children of whoever's in prison go to whoever they're closest to, all to the same one, and are family there.  The home that they left
// is still theirs to come back to.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::SendChildren(uint16 uiWho)
{
	SLeftChild	sLeft;
	uint16		uiGuardian;
	uint16		uiTo;
	uint16		uiChild;
	uint16		uiNext;

	if ((mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || !LeavesChildren(uiWho))
	{
		return;
	}
	uiGuardian = mpcWorld->GetEstate()->FindClosest(mpcWorld->GetPerson(uiWho)->uiHousehold, uiWho);
	if (uiGuardian == BEHAVIOUR_NONE)
	{
		return;
	}
	sLeft.uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	uiTo = mpcWorld->GetPerson(uiGuardian)->uiHousehold;
	for (uiChild = mpcWorld->GetHouseholds()->Get(sLeft.uiHousehold)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = uiNext)
	{
		uiNext = mpcWorld->GetHouseholds()->GetNext(uiChild);
		if (mpcWorld->GetCreature(uiChild)->uiAge < CAG_Grown)
		{
			sLeft.uiChild = uiChild;
			masLeftChildren.Add(&sLeft);
			TakeChildTo(uiChild, uiTo);
		}
	}
	mpcWorld->GetHomes()->AddFamily(uiGuardian);
	SettleBoth(sLeft.uiHousehold, uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// What they had in their pocket stays, with the rest of what the home has.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::TakeChildTo(uint16 uiChild, uint16 uiHousehold)
{
	mpcWorld->GetCouples()->ForgetMove(uiChild);
	mpcWorld->GetHouseholds()->SetPocket(uiChild, 0);
	mpcWorld->GetHomes()->Change(uiChild, uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// Children have gone from one to the other.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::SettleBoth(uint16 uiFrom, uint16 uiTo)
{
	mpcWorld->GetHouseholds()->FitCash(uiFrom);
	mpcWorld->Settle(uiFrom);
	mpcWorld->Settle(uiTo);
	mpcWorld->GetHomes()->BringBabies(uiTo);
	mpcWorld->LearnWays(uiFrom);
	mpcWorld->LearnWays(uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// They come back to whoever's out again, if there's still a bed there for each.  If not they stay where they are, for good.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::FetchChildren(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SLeftChild	sLeft;
	uint16		uiFrom;
	size		ui;
	int32		iBeds;

	psHousehold = mpcWorld->GetHouseholds()->Get(uiHousehold);
	iBeds = (psHousehold->uiDwelling != BEHAVIOUR_NONE) ? (int32)mpcWorld->GetHouseholds()->GetDwelling(psHousehold->uiDwelling)->uiBeds - psHousehold->uiPeople : -1;
	for (ui = 0; ui < masLeftChildren.NumElements(); ui++)
	{
		iBeds -= (masLeftChildren.Get(ui)->uiHousehold == uiHousehold) ? 1 : 0;
	}
	for (ui = masLeftChildren.NumElements(); ui > 0; ui--)
	{
		sLeft = *masLeftChildren.Get(ui - 1);
		if (sLeft.uiHousehold != uiHousehold)
		{
			continue;
		}
		masLeftChildren.RemoveAt(ui - 1);
		uiFrom = mpcWorld->GetPerson(sLeft.uiChild)->uiHousehold;
		if ((iBeds >= 0) && (uiFrom != BEHAVIOUR_NONE) && (mpcWorld->GetCreature(sLeft.uiChild)->uiAge < CAG_Grown))
		{
			TakeChildTo(sLeft.uiChild, uiHousehold);
			SettleBoth(uiFrom, uiHousehold);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They've served their time, and go home in what anybody wears.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::LetOut(size uiPrisoner)
{
	uint16	uiWho;

	uiWho = masPrisoners.Get(uiPrisoner)->uiWho;
	masPrisoners.RemoveAt(uiPrisoner);
	mpcWorld->GetCrimes()->Unmark(uiWho, CMK_Prison);
	mpcWorld->DressFor(uiWho, mpcWorld->GetStreetDress(uiWho));
	if (mpcWorld->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE)
	{
		FetchChildren(mpcWorld->GetPerson(uiWho)->uiHousehold);
	}
	mpcWorld->Decide(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's closest to them of those who could come today, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonPrison::FindVisitor(SPrisoner* psPrisoner)
{
	SCreatureTie*	psTie;
	uint16			uiBest;
	uint16			uiOther;
	int16			iScore;
	int16			iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = TIE_LIKED - 1;
	for (psTie = mpcWorld->GetTies()->GetFirst(psPrisoner->uiWho); psTie != NULL; psTie = mpcWorld->GetTies()->GetNext(psPrisoner->uiWho, psTie))
	{
		uiOther = psTie->uiWho;
		if ((mpcWorld->GetCreature(uiOther)->uiAge < CAG_Grown) || (mpcWorld->GetCreature(uiOther)->uiLife != CLF_Well) || (mpcWorld->GetCreature(uiOther)->uiUnwell != 0) || (mpcWorld->GetPerson(uiOther)->uiHousehold == BEHAVIOUR_NONE) ||
			mpcWorld->GetCases()->IsLockedUp(uiOther) || (FindVisited(uiOther) != NULL) || (mpcWorld->GetTies()->GetFeeling(uiOther, psPrisoner->uiWho) < 0))
		{
			continue;
		}
		if (mpcWorld->GetWork()->IsDue(uiOther, VISIT_FROM - PRISON_ROUND) || mpcWorld->GetWork()->IsDue(uiOther, VISIT_TO - PRISON_ROUND) || (mpcWorld->GetDistance(uiOther, mpcWorld->GetCreature(uiOther)->sHome, psPrisoner->sBunk) > VISIT_FAR))
		{
			continue;
		}
		iScore = (int16)(psTie->iFeeling + ((psTie->uiKind == CTI_Partner) ? 2 * TIE_MOST : ((psTie->uiKind == CTI_Family) ? TIE_MOST : 0)));
		if (iScore > iBest)
		{
			iBest = iScore;
			uiBest = uiOther;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How many can be talked at in the prison at once, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonPrison::NumBooths(void) { return 2; }


//////////////////////////////////////////////////////////////////////////
//
// One, and when, that nobody else is to have today.  False if they're all somebody's.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::FindBooth(SPrisoner* psPrisoner)
{
	SPrisoner*	psOther;
	size		ui;
	uint16		uiAt;
	uint8		uiBooth;
	bool		bTaken;

	for (uiAt = VISIT_FROM; uiAt + VISIT_LONG <= VISIT_TO; uiAt += VISIT_LONG)
	{
		for (uiBooth = 0; uiBooth < NumBooths(); uiBooth++)
		{
			bTaken = false;
			for (ui = 0; ui < masPrisoners.NumElements(); ui++)
			{
				psOther = masPrisoners.Get(ui);
				bTaken = bTaken || ((psOther->uiVisitor != BEHAVIOUR_NONE) && (psOther->uiBooth == uiBooth) && (psOther->uiVisitAt == uiAt));
			}
			if (!bTaken)
			{
				psPrisoner->uiBooth = uiBooth;
				psPrisoner->uiVisitAt = uiAt;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::Pass(void)
{
	SPrisoner*	psPrisoner;
	uint16		uiVisitor;
	size		ui;

	for (ui = masPrisoners.NumElements(); ui > 0; ui--)
	{
		psPrisoner = masPrisoners.Get(ui - 1);
		if (((int16)(mpcWorld->GetDay() - psPrisoner->uiOut) >= 0) && (mpcWorld->GetMinuteOfDay() >= LET_OUT + psPrisoner->uiWho % 60))
		{
			LetOut(ui - 1);
			continue;
		}
		if ((psPrisoner->uiVisitor != BEHAVIOUR_NONE) && (mpcWorld->GetMinuteOfDay() >= VISIT_TO))
		{
			uiVisitor = psPrisoner->uiVisitor;
			psPrisoner->uiVisitor = BEHAVIOUR_NONE;
			if (mpcWorld->GetSteps()->Get(uiVisitor)->sWant.uiTask == PTA_VisitPrison)
			{
				mpcWorld->GetSteps()->Drop(mpcWorld, uiVisitor);		//It was farther than they thought, or they've talked until now.
			}
		}
		if (mpcWorld->GetMinuteOfDay() == PRISON_ROUND + psPrisoner->uiWho % 60)
		{
			SendChildren(psPrisoner->uiWho);
			uiVisitor = ((uint16)(mpcWorld->GetDay() - psPrisoner->uiVisited) >= VISIT_EACH) ? FindVisitor(psPrisoner) : (uint16)BEHAVIOUR_NONE;
			if ((uiVisitor != BEHAVIOUR_NONE) && FindBooth(psPrisoner))
			{
				psPrisoner->uiVisitor = uiVisitor;
				mpcWorld->GetCrimes()->Mark(uiVisitor, CMK_Visits);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's to see somebody there goes in time for it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::FindVisit(uint16 uiWho, SWant* psWant)
{
	SPrisoner*	psPrisoner;
	SWant		sWant;

	psPrisoner = FindVisited(uiWho);
	if ((psPrisoner == NULL) || (mpcWorld->GetMinuteOfDay() >= VISIT_TO) || (mpcWorld->GetMinuteOfDay() + mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), psPrisoner->sBunk) < psPrisoner->uiVisitAt) || !mpcWorld->IsFreeToGo(uiWho))
	{
		return;
	}
	sWant.Init(PTA_VisitPrison, VISIT_STRENGTH, ITEM_NONE, BL_Duty, PDU_Prison, psPrisoner->uiWho);
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// They've talked, if whoever they came for was there.  They're a little closer for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPrison::EndVisit(uint16 uiWho)
{
	SPrisoner*	psPrisoner;

	psPrisoner = FindVisited(uiWho);
	if (psPrisoner == NULL)
	{
		return false;
	}
	if (IsAtBooth(psPrisoner->uiWho, PTA_PrisonVisited))
	{
		mpcWorld->GetTies()->Change(uiWho, psPrisoner->uiWho, VISIT_FEELING, CTR_TimeTogether, mpcWorld->GetDay());
		mpcWorld->GetTies()->Change(psPrisoner->uiWho, uiWho, VISIT_FEELING, CTR_TimeTogether, mpcWorld->GetDay());
		psPrisoner->uiVisited = mpcWorld->GetDay();
	}
	psPrisoner->uiVisitor = BEHAVIOUR_NONE;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's dead, or has left the town for good.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::Forget(uint16 uiWho)
{
	size	ui;

	for (ui = masPrisoners.NumElements(); ui > 0; ui--)
	{
		if (masPrisoners.Get(ui - 1)->uiWho == uiWho)
		{
			masPrisoners.RemoveAt(ui - 1);
		}
		else if (masPrisoners.Get(ui - 1)->uiVisitor == uiWho)
		{
			masPrisoners.Get(ui - 1)->uiVisitor = BEHAVIOUR_NONE;
		}
	}
	for (ui = masLeftChildren.NumElements(); ui > 0; ui--)
	{
		if (masLeftChildren.Get(ui - 1)->uiChild == uiWho)
		{
			masLeftChildren.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's no such household any more for children to come back to.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPrison::ForgetLeftHome(uint16 uiHousehold)
{
	size	ui;

	for (ui = masLeftChildren.NumElements(); ui > 0; ui--)
	{
		if (masLeftChildren.Get(ui - 1)->uiHousehold == uiHousehold)
		{
			masLeftChildren.RemoveAt(ui - 1);
		}
	}
}

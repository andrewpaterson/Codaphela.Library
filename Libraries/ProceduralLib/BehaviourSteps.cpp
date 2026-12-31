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
#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ClassDefines.h"
#include "BehaviourSteps.h"


//////////////////////////////////////////////////////////////////////////
//
// How long a step takes, where it isn't a way.  Somebody's always queued for as long to watch.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStepTicks(const STaskStep* psStep)
{
	return (int32)psStep->uiMinutes * (((psStep->uiAct == TA_Wait) || (psStep->uiMinutes <= STEP_BRIEF_MOST)) ? STEP_BRIEF_TICKS : TICKS_IN_MINUTE);
}


//////////////////////////////////////////////////////////////////////////
//
// Free.
//
//////////////////////////////////////////////////////////////////////////
void SDoing::Init(void)
{
	sWant.Init();
	sPlace.Init(0, 0);
	uiHolder = ITEM_NONE;
	uiFound = ITEM_NONE;
	uiBegan = 0;
	uiEnds = 0;
	uiStep = 0;
	uiFlags = 0;
	uiMet = 0;
	uiEndTick = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Init(uint16 uiWhos)
{
	uint16	ui;

	PreInit();
	masDoing.Init();
	masDoing.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		masDoing.Get(ui)->Init();
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Class(void)
{
	U_Unknown(CArrayTemplate<SDoing>, masDoing);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Free(void)
{
	masDoing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::Save(CObjectWriter* pcFile)
{
	return masDoing.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::Load(CObjectReader* pcFile)
{
	return masDoing.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SDoing* CStepQueue::Get(uint16 uiWho) { return masDoing.Get(uiWho); }
bool CStepQueue::IsFree(uint16 uiWho) { return Get(uiWho)->sWant.uiTask == BEHAVIOUR_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// The step they're at, NULL if they're free.
//
//////////////////////////////////////////////////////////////////////////
const STaskStep* CStepQueue::GetStep(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	return IsFree(uiWho) ? NULL : &pcWorld->GetTask(Get(uiWho)->sWant.uiTask)->asSteps[Get(uiWho)->uiStep];
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's free sets about something, and the offer, if it has one, is
// theirs or they're in its queue.  False, and they're still free, if it was
// gone.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::Begin(CBehaviourWorld* pcWorld, uint16 uiWho, const SWant* psWant)
{
	SDoing*	psDoing;
	uint16	uiMinutes;
	uint8	uiSeen;

	if (psWant->uiOffer != ITEM_NONE)
	{
		if ((pcWorld->GetTask(psWant->uiTask)->asSteps[0].uiFlags & TS_ARRIVES) != 0)
		{
			ReturnOnFalse(pcWorld->GetOffers()->CanTake(psWant->uiOffer, uiWho, pcWorld->GetNow()));
		}
		else
		{
			uiMinutes = pcWorld->GetDistance(uiWho, pcWorld->GetPlace(uiWho), pcWorld->GetOffers()->Get(psWant->uiOffer)->sPlace);
			ReturnOnFalse(pcWorld->GetOffers()->Take(psWant->uiOffer, uiWho, pcWorld->GetNow(), (uint16)(uiMinutes + STEPS_LATE)));
		}
	}
	psDoing = Get(uiWho);
	uiSeen = (uint8)(psDoing->uiFlags & DOING_SEEN);
	psDoing->Init();
	psDoing->uiFlags = uiSeen;
	psDoing->sWant = *psWant;
	psDoing->sPlace = pcWorld->GetPlace(uiWho);
	if (!StartStep(pcWorld, uiWho, 0, 0))
	{
		Finish(pcWorld, uiWho);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It began so many ticks since, when the one before was over.  False if it
// can't be done: there's nowhere to do it, or the offer has been lost to
// someone else.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::StartStep(CBehaviourWorld* pcWorld, uint16 uiWho, uint8 uiStep, int32 iSince)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint16				uiMinutes;
	int32				iTicks;

	psDoing = Get(uiWho);
	psDoing->uiStep = uiStep;
	psDoing->uiMet = 0;
	psDoing->uiFlags = (uint8)(psDoing->uiFlags & ~DOING_ARRIVED);
	psDoing->uiBegan = pcWorld->GetNow();
	psStep = GetStep(pcWorld, uiWho);
	ReturnOnFalse(FindPlace(pcWorld, uiWho, psStep));

	iTicks = GetStepTicks(psStep);
	if (psStep->uiAct == TA_Go)
	{
		iTicks = (int32)pcWorld->GetDistance(uiWho, pcWorld->GetPlace(uiWho), psDoing->sPlace) * TICKS_IN_MINUTE;
		if ((iTicks > 0) && (iSince >= iTicks))
		{
			iSince = iTicks - 1;  //It isn't over before anybody could have seen them go.
		}
	}
	else if ((iTicks == 0) && (psStep->uiAct != TA_Wait) && ((psDoing->uiFlags & DOING_SEEN) != 0))
	{
		iTicks = STEP_BRIEF_TICKS;  //Long enough to be seen.
	}
	uiMinutes = (uint16)((iTicks + TICKS_IN_MINUTE - 1) / TICKS_IN_MINUTE + STEPS_LATE);
	iTicks += (int32)pcWorld->GetTick() - iSince + TICKS_IN_MINUTE;
	psDoing->uiEnds = (uint16)(psDoing->uiBegan + iTicks / TICKS_IN_MINUTE - 1);
	psDoing->uiEndTick = (uint8)(iTicks % TICKS_IN_MINUTE);
	return KeepOffers(pcWorld, uiWho, psStep, uiMinutes);
}


//////////////////////////////////////////////////////////////////////////
//
// What they've an offer of stays theirs for the minutes a step still takes.
// False if the step can't be done without one they've lost.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::KeepOffers(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep, uint16 uiMinutes)
{
	SDoing*	psDoing;

	psDoing = Get(uiWho);
	if ((psDoing->uiFound != ITEM_NONE) && !pcWorld->GetOffers()->Keep(psDoing->uiFound, uiWho, pcWorld->GetNow(), uiMinutes) && (psStep->uiAt == AT_Found))
	{
		return false;
	}
	if ((psStep->uiAt != AT_Offer) || (psDoing->sWant.uiOffer == ITEM_NONE))
	{
		return true;
	}
	if (psStep->uiAct == TA_Wait)
	{
		return pcWorld->GetOffers()->Take(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow(), uiMinutes);  //If they missed their turn they queue again.
	}
	return pcWorld->GetOffers()->Keep(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow(), uiMinutes) || (psStep->uiAct == TA_Go);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a step's done and what's put into or taken out of there.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::FindPlace(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep)
{
	SDoing*	psDoing;
	SOffer*	psOffer;
	SStepAt	sAt;

	psDoing = Get(uiWho);
	switch (psStep->uiAt)
	{
	case AT_Here:
		psDoing->sPlace = pcWorld->GetPlace(uiWho);
		psDoing->uiHolder = ITEM_NONE;
		return true;
	case AT_Found:
		return true;
	case AT_Offer:
		if (psDoing->sWant.uiOffer == ITEM_NONE)
		{
			return false;
		}
		psOffer = pcWorld->GetOffers()->Get(psDoing->sWant.uiOffer);
		psDoing->sPlace = psOffer->sPlace;
		psDoing->uiHolder = psOffer->uiHolder;
		return true;
	default:
		break;
	}

	sAt.sPlace = pcWorld->GetPlace(uiWho);
	sAt.uiHolder = ITEM_NONE;
	sAt.uiOffer = ITEM_NONE;
	ReturnOnFalse(pcWorld->FindAt(uiWho, psStep->uiAt, psStep, &sAt));
	if (sAt.uiOffer != ITEM_NONE)
	{
		if ((psDoing->uiFound != ITEM_NONE) && (psDoing->uiFound != sAt.uiOffer))
		{
			pcWorld->GetOffers()->Leave(psDoing->uiFound, uiWho, pcWorld->GetNow());
		}
		psDoing->uiFound = sAt.uiOffer;
		ReturnOnFalse(pcWorld->GetOffers()->Take(sAt.uiOffer, uiWho, pcWorld->GetNow(), STEPS_LATE));
	}
	psDoing->sPlace = sAt.sPlace;
	psDoing->uiHolder = sAt.uiHolder;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever draws someone who's seen says when they've got to where a step
// takes them.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Arrive(uint16 uiWho)
{
	Get(uiWho)->uiFlags |= DOING_ARRIVED;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's seen gets about at the pace they're drawn at (Arrive) and
// is some time over every act.  Otherwise a way takes the minutes the world
// says, and acts that take none are all done at once.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::SetSeen(uint16 uiWho, bool bSeen)
{
	SDoing*	psDoing;

	psDoing = Get(uiWho);
	psDoing->uiFlags = (uint8)((psDoing->uiFlags & ~DOING_SEEN) | (bSeen ? DOING_SEEN : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Goes on with what they're doing, as far as the time has come to.  An act
// may have begun them on something else, and then it's that they're doing.
//
//////////////////////////////////////////////////////////////////////////
EStepsTurn CStepQueue::TakeTurn(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint16				uiTask;
	int32				iSince;
	bool				bDone;

	psDoing = Get(uiWho);
	while (!IsFree(uiWho))
	{
		psStep = GetStep(pcWorld, uiWho);
		if (!IsStepOver(pcWorld, uiWho, psStep))
		{
			MeetSoFar(pcWorld, uiWho, psStep);
			return ST_Doing;
		}

		//Whoever isn't seen has a turn a minute, and the next step begins when this one was over.
		iSince = -GetTicksLeft(pcWorld, uiWho);
		if ((iSince < 0) || (iSince > TICKS_IN_MINUTE) || ((psDoing->uiFlags & DOING_SEEN) != 0))
		{
			iSince = 0;
		}
		uiTask = psDoing->sWant.uiTask;
		bDone = EndStep(pcWorld, uiWho, psStep);
		if (psDoing->sWant.uiTask != uiTask)
		{
			return IsFree(uiWho) ? ST_Free : ST_Doing;
		}
		if (bDone && ((psStep->uiFlags & TS_FREES) != 0) && (psDoing->sWant.uiOffer != ITEM_NONE))
		{
			pcWorld->GetOffers()->Leave(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow());
		}
		if ((psDoing->uiFlags & DOING_TIDYING) != 0)
		{
			//What can't be done to tidy up is left.
			while (((psStep->uiFlags & TS_LAST) == 0) && !StartStep(pcWorld, uiWho, (uint8)(psDoing->uiStep + 1), iSince))
			{
				psStep = GetStep(pcWorld, uiWho);
			}
			if ((psStep->uiFlags & TS_LAST) != 0)
			{
				Finish(pcWorld, uiWho);
				return ST_BrokenOff;
			}
			continue;
		}
		if (bDone && ((psStep->uiFlags & TS_LAST) != 0))
		{
			Finish(pcWorld, uiWho);
			return ST_Done;
		}
		if (bDone && ((psDoing->uiFlags & DOING_LEAVING) != 0))
		{
			psDoing->uiStep++;  //What's to be tidied up is what the next step would have begun with.
			bDone = false;
		}
		else if (bDone)
		{
			bDone = StartStep(pcWorld, uiWho, (uint8)(psDoing->uiStep + 1), iSince);
		}
		if (!bDone && !TidyUp(pcWorld, uiWho))
		{
			Finish(pcWorld, uiWho);
			return ST_BrokenOff;
		}
	}
	return ST_Free;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone on their way to what moves, such as somebody they're after, goes to where it is now, and is as much longer or
// shorter about it as that's further or nearer.  If it can't be found they go on to where it was.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Aim(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	SPlace				sWas;
	SPlace				sFrom;
	int16				iLeft;

	psStep = GetStep(pcWorld, uiWho);
	psDoing = Get(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Go) || ((psDoing->uiFlags & DOING_ARRIVED) != 0))
	{
		return;
	}
	sWas = psDoing->sPlace;
	if (!FindPlace(pcWorld, uiWho, psStep))
	{
		psDoing->sPlace = sWas;
		return;
	}
	if (!psDoing->sPlace.Is(sWas))
	{
		sFrom = pcWorld->GetPlace(uiWho);
		psDoing->uiEnds = (uint16)(psDoing->uiEnds + pcWorld->GetDistance(uiWho, sFrom, psDoing->sPlace) - pcWorld->GetDistance(uiWho, sFrom, sWas));
	}
	iLeft = (int16)(psDoing->uiEnds - pcWorld->GetNow());
	KeepOffers(pcWorld, uiWho, psStep, (uint16)(((iLeft > 0) ? iLeft : 0) + STEPS_LATE));
}


//////////////////////////////////////////////////////////////////////////
//
// True if they're free, now, to begin on it.  False if it isn't strong
// enough, or they've first to finish what they're at and tidy up: then
// they're free a turn or a few later, and choose again.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::BreakIn(CBehaviourWorld* pcWorld, uint16 uiWho, const SWant* psWant)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;

	psDoing = Get(uiWho);
	if (IsFree(uiWho))
	{
		return true;
	}
	if (((psDoing->uiFlags & (DOING_TIDYING | DOING_LEAVING)) != 0) || !psWant->BreaksIn(&psDoing->sWant))
	{
		return false;
	}

	psStep = GetStep(pcWorld, uiWho);
	if ((psStep->uiAct != TA_Go) && (psStep->uiAct != TA_Wait) && ((psStep->uiFlags & TS_LONG) == 0))
	{
		psDoing->uiFlags |= DOING_LEAVING;
		return false;
	}
	MeetSoFar(pcWorld, uiWho, psStep);
	if (psStep->uiAct == TA_Go)
	{
		SetPlaceOnWay(pcWorld, uiWho);
	}
	if (!TidyUp(pcWorld, uiWho))
	{
		Finish(pcWorld, uiWho);
	}
	return IsFree(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// They're free at once, wherever they've got to, and tidy nothing up.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Drop(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	const STaskStep*	psStep;

	if (IsFree(uiWho))
	{
		return;
	}
	psStep = GetStep(pcWorld, uiWho);
	MeetSoFar(pcWorld, uiWho, psStep);
	if (psStep->uiAct == TA_Go)
	{
		SetPlaceOnWay(pcWorld, uiWho);
	}
	Finish(pcWorld, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on their way is as far along it as they've had the time for.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::SetPlaceOnWay(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = Get(uiWho);
	pcWorld->SetPlace(uiWho, pcWorld->GetPlaceOnWay(uiWho, pcWorld->GetPlace(uiWho), psDoing->sPlace, (uint16)(pcWorld->GetNow() - psDoing->uiBegan), (uint16)(psDoing->uiEnds - psDoing->uiBegan)));
}


//////////////////////////////////////////////////////////////////////////
//
// On to the steps that tidy up from the one they're at.  False if there's
// nothing to do.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::TidyUp(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint8				uiStep;

	psDoing = Get(uiWho);
	psDoing->uiFlags = (uint8)((psDoing->uiFlags | DOING_TIDYING) & ~DOING_LEAVING);
	uiStep = GetStep(pcWorld, uiWho)->uiTidy;
	if (uiStep == TIDY_NONE)
	{
		return false;
	}
	while (!StartStep(pcWorld, uiWho, uiStep, 0))
	{
		psStep = GetStep(pcWorld, uiWho);
		if ((psStep->uiFlags & TS_LAST) != 0)
		{
			return false;
		}
		uiStep++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They're free, and what they had is anyone's.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::Finish(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	SDoing*	psDoing;
	uint8	uiSeen;

	psDoing = Get(uiWho);
	if (psDoing->sWant.uiOffer != ITEM_NONE)
	{
		pcWorld->GetOffers()->Leave(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow());
	}
	if (psDoing->uiFound != ITEM_NONE)
	{
		pcWorld->GetOffers()->Leave(psDoing->uiFound, uiWho, pcWorld->GetNow());
	}
	uiSeen = (uint8)(psDoing->uiFlags & DOING_SEEN);
	psDoing->Init();
	psDoing->uiFlags = uiSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// Until the step's minutes are over, or less than 0 if they have been for so long.
//
//////////////////////////////////////////////////////////////////////////
int32 CStepQueue::GetTicksLeft(CBehaviourWorld* pcWorld, uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = Get(uiWho);
	return (int32)(int16)(psDoing->uiEnds - pcWorld->GetNow()) * TICKS_IN_MINUTE + psDoing->uiEndTick - pcWorld->GetTick();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::IsStepOver(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep)
{
	SDoing*	psDoing;
	bool	bPast;

	psDoing = Get(uiWho);
	bPast = (GetTicksLeft(pcWorld, uiWho) <= 0);
	if (psStep->uiAct == TA_Go)
	{
		return ((psDoing->uiFlags & DOING_ARRIVED) != 0) || (((psDoing->uiFlags & DOING_SEEN) == 0) && bPast);
	}
	if (psStep->uiAct == TA_Wait)
	{
		return pcWorld->GetOffers()->IsHeldBy(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow()) || ((psStep->uiMinutes != 0) && bPast) || (pcWorld->GetOffers()->GetPlaceInQueue(psDoing->sWant.uiOffer, uiWho) == 0);
	}
	return bPast || (((psStep->uiFlags & TS_UNTIL) != 0) && pcWorld->IsEnough(uiWho, psStep, psDoing->sWant.uiOffer));
}


//////////////////////////////////////////////////////////////////////////
//
// What comes of a step that's over.  False if it couldn't be done.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::EndStep(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep)
{
	SDoing*	psDoing;

	psDoing = Get(uiWho);
	MeetSoFar(pcWorld, uiWho, psStep);
	if (psStep->uiAct >= TA_OwnAct)
	{
		return pcWorld->DoAct(uiWho, psStep, psDoing->sWant.uiOffer);
	}
	switch (psStep->uiAct)
	{
	case TA_Do:
	case TA_Find:
		return true;
	case TA_Go:
		pcWorld->SetPlace(uiWho, psDoing->sPlace);
		return true;
	case TA_Wait:
		return pcWorld->GetOffers()->IsHeldBy(psDoing->sWant.uiOffer, uiWho, pcWorld->GetNow());
	default:
		return MoveItems(pcWorld, uiWho, psStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no such item where it should be, or their hands are full.
//
//////////////////////////////////////////////////////////////////////////
bool CStepQueue::MoveItems(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep)
{
	CItemStore*	pcItems;
	SDoing*		psDoing;
	uint32		uiItem;

	pcItems = pcWorld->GetItems();
	psDoing = Get(uiWho);
	switch (psStep->uiAct)
	{
	case TA_Make:
		return pcItems->AddCarried(psStep->uiItem, psStep->uiState, uiWho) != ITEM_NONE;
	case TA_Take:
		uiItem = (psDoing->uiHolder == ITEM_NONE) ? ITEM_NONE : pcItems->FindHeld(psDoing->uiHolder, psStep->uiItem);
		return (uiItem != ITEM_NONE) && pcItems->PickUp(uiItem, uiWho);
	case TA_PickUp:
		uiItem = pcItems->FindLying(psDoing->sPlace, psStep->uiItem);
		return (uiItem != ITEM_NONE) && pcItems->PickUp(uiItem, uiWho);
	default:
		break;
	}

	uiItem = (psStep->uiItem == ITEM_KIND_NONE) ? pcItems->GetFirstCarried(uiWho) : pcItems->FindCarried(uiWho, psStep->uiItem);
	if (uiItem == ITEM_NONE)
	{
		return psStep->uiItem == ITEM_KIND_NONE;
	}
	switch (psStep->uiAct)
	{
	case TA_PutIn:
		return ((psDoing->uiHolder != ITEM_NONE) && pcItems->PutIn(uiItem, psDoing->uiHolder)) || pcItems->PutDown(uiItem, psDoing->sPlace);
	case TA_PutDown:
		pcItems->PutDown(uiItem, psDoing->sPlace);
		while ((psStep->uiItem == ITEM_KIND_NONE) && (pcItems->GetFirstCarried(uiWho) != ITEM_NONE))
		{
			pcItems->PutDown(pcItems->GetFirstCarried(uiWho), psDoing->sPlace);
		}
		return true;
	case TA_Use:
		pcItems->Remove(uiItem);
		return true;
	case TA_Change:
		pcItems->SetState(uiItem, psStep->uiState);
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So much of the offer's need as goes with the time they've been at it
// (TS_MEETS), so that breaking off half way does half the good.
//
//////////////////////////////////////////////////////////////////////////
void CStepQueue::MeetSoFar(CBehaviourWorld* pcWorld, uint16 uiWho, const STaskStep* psStep)
{
	SDoing*	psDoing;
	SOffer*	psOffer;
	int32	iAll;
	int32	iSoFar;
	uint8	uiMet;

	psDoing = Get(uiWho);
	if (((psStep->uiFlags & TS_MEETS) == 0) || (psDoing->sWant.uiOffer == ITEM_NONE))
	{
		return;
	}
	psOffer = pcWorld->GetOffers()->Get(psDoing->sWant.uiOffer);
	iAll = GetStepTicks(psStep);
	iSoFar = iAll - GetTicksLeft(pcWorld, uiWho);
	if (iSoFar <= 0)
	{
		return;
	}
	uiMet = (iSoFar >= iAll) ? psOffer->uiAmount : (uint8)((int32)psOffer->uiAmount * iSoFar / iAll);
	if (uiMet > psDoing->uiMet)
	{
		pcWorld->Meet(uiWho, psOffer->uiNeed, (uint8)(uiMet - psDoing->uiMet));
		psDoing->uiMet = uiMet;
	}
}


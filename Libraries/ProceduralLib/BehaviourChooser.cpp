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
#include "StandardLib/ClassDefines.h"
#include "BehaviourChooser.h"
#include "BehaviourNeeds.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CChooser::Init(void)
{
	PreInit();
	mpcWorld = NULL;
	mpuiLevels = NULL;
	mpuiUrgencies = NULL;
	muiUnderWay = ITEM_NONE;
	muiWho = BEHAVIOUR_NONE;
	muiBest = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CChooser::Class(void)
{
	U_Pointer(mpcWorld);
	U_Pointer(mpuiLevels);
	U_Pointer(mpuiUrgencies);
	U_UInt32(muiUnderWay);
	U_UInt32Array(mauiBest, CHOOSER_BEST);
	U_Int16Array(maiScores, CHOOSER_BEST);
	U_UInt16(muiWho);
	U_UInt8(muiBest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CChooser::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The levels and the urgencies are of each of the needs offers answer.
// uiUnderWay is the offer they've taken already, if they have.
//
//////////////////////////////////////////////////////////////////////////
void CChooser::Begin(CBehaviourWorld* pcWorld, uint16 uiWho, const uint8* puiLevels, const uint8* puiUrgencies, uint32 uiUnderWay)
{
	mpcWorld = pcWorld;
	muiWho = uiWho;
	mpuiLevels = puiLevels;
	mpuiUrgencies = puiUrgencies;
	muiUnderWay = uiUnderWay;
	muiBest = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// At every offer there.
//
//////////////////////////////////////////////////////////////////////////
void CChooser::LookIn(uint16 uiArea)
{
	uint32	uiOffer;

	for (uiOffer = mpcWorld->GetOffers()->GetFirst(uiArea); uiOffer != ITEM_NONE; uiOffer = mpcWorld->GetOffers()->GetNext(uiOffer))
	{
		LookAt(uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Among those that score the same, the first that's looked at comes first.
//
//////////////////////////////////////////////////////////////////////////
void CChooser::LookAt(uint32 uiOffer)
{
	int16	iScore;
	uint8	uiPlace;
	uint8	ui;

	iScore = GetScore(uiOffer);
	if (iScore <= 0)
	{
		return;
	}
	for (uiPlace = muiBest; (uiPlace > 0) && (maiScores[uiPlace - 1] < iScore); uiPlace--)
	{
	}
	if (uiPlace == CHOOSER_BEST)
	{
		return;
	}
	muiBest = (muiBest < CHOOSER_BEST) ? (uint8)(muiBest + 1) : muiBest;
	for (ui = (uint8)(muiBest - 1); ui > uiPlace; ui--)
	{
		mauiBest[ui] = mauiBest[ui - 1];
		maiScores[ui] = maiScores[ui - 1];
	}
	mauiBest[uiPlace] = uiOffer;
	maiScores[uiPlace] = iScore;
}


//////////////////////////////////////////////////////////////////////////
//
// What it's worth to them: 0 or less for one they can't have or don't want.
//
//////////////////////////////////////////////////////////////////////////
int16 CChooser::GetScore(uint32 uiOffer)
{
	COfferTable*	pcOffers;
	SOffer*			psOffer;
	uint16			uiMinutes;
	uint16			uiPlace;
	uint8			uiUrgency;
	int16			iScore;

	pcOffers = mpcWorld->GetOffers();
	psOffer = pcOffers->Get(uiOffer);
	uiUrgency = (psOffer->uiNeed == NEED_NONE) ? (uint8)0 : mpuiUrgencies[psOffer->uiNeed];
	if ((uiUrgency == 0) || !pcOffers->IsOn(uiOffer, mpcWorld->GetItems()) || !pcOffers->CanTake(uiOffer, muiWho, mpcWorld->GetNow()) || !mpcWorld->MayTake(muiWho, uiOffer))
	{
		return 0;
	}
	uiMinutes = mpcWorld->GetDistance(muiWho, mpcWorld->GetPlace(muiWho), psOffer->sPlace);
	if ((psOffer->uiHeldBy != BEHAVIOUR_NONE) && (psOffer->uiHeldBy != muiWho))
	{
		uiPlace = pcOffers->GetPlaceInQueue(uiOffer, muiWho);
		uiPlace = (uiPlace != 0) ? uiPlace : (uint16)(psOffer->uiQueued + 1);
		uiMinutes = (uint16)(uiMinutes + uiPlace * CHOOSER_QUEUE_MINUTES);
	}
	iScore = Score(uiUrgency, mpuiLevels[psOffer->uiNeed], psOffer->uiAmount, uiMinutes);
	iScore = (int16)(iScore + mpcWorld->GetLiking(muiWho, uiOffer));
	return (uiOffer == muiUnderWay) ? (int16)(iScore + CHOOSER_UNDER_WAY) : iScore;
}


//////////////////////////////////////////////////////////////////////////
//
// The need's urgency times what it's met by, which is no more than what's
// missing, less a little for the distance, and more the more urgent it is.
//
//////////////////////////////////////////////////////////////////////////
int16 CChooser::Score(uint8 uiUrgency, uint8 uiLevel, uint8 uiAmount, uint16 uiMinutes)
{
	uint16	uiWorth;
	uint16	uiFar;

	uiAmount = (uiAmount > NEED_MET - uiLevel) ? (uint8)(NEED_MET - uiLevel) : uiAmount;
	uiWorth = (uint16)((uint16)((uint16)uiUrgency * uiAmount + NEED_MET) >> 8);
	uiFar = (uint16)(uiMinutes >> 1);
	uiFar = (uiFar > 255) ? (uint16)255 : uiFar;
	return (int16)((int16)uiWorth - (int16)((uint16)(uiFar * (uint16)(32 + (uiUrgency >> 1))) >> 7));
}


//////////////////////////////////////////////////////////////////////////
//
// One at random among the few best, but none that's much worse than the
// best.  False if nothing's worth it.  It isn't taken yet.
//
//////////////////////////////////////////////////////////////////////////
bool CChooser::Choose(SWant* psWant)
{
	SOffer*	psOffer;
	uint32	uiOffer;
	int16	iLeast;
	uint8	uiAmong;

	if (muiBest == 0)
	{
		psWant->Init();
		return false;
	}
	iLeast = (int16)(maiScores[0] - maiScores[0] / CHOOSER_NEAR_BEST);
	for (uiAmong = 1; (uiAmong < muiBest) && (maiScores[uiAmong] >= iLeast); uiAmong++)
	{
	}
	uiOffer = mauiBest[mpcWorld->Random(0, (int16)(uiAmong - 1))];
	psOffer = mpcWorld->GetOffers()->Get(uiOffer);
	psWant->Init(psOffer->uiTask, mpuiUrgencies[psOffer->uiNeed], uiOffer, BL_Need, psOffer->uiNeed, BEHAVIOUR_NONE);
	return true;
}


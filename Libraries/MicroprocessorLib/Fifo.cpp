/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/Logger.h"
#include "LongTime.h"
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "Timeline.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "Fifo.h"

//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	//noinspection RepeatedExpression: how the Init of every chip that remembers something ends.
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CFifo::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(SFifoPlace[FIFO_WORDS], masPlaces);
	U_Bool(mbUnknown);
	U_Bool(mbWaiting);
	U_Unknown(SKnownBits, msReady);
	U_Unknown(CClockEdge, mcShiftIn);
	U_Unknown(CClockEdge, mcShiftOut);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see EFifoRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CFifo::GetRoles(SGroupPinRole* asRoles, size uiBits)
{
	asRoles[FFR_Data].Init("D", uiBits, PT_Input, false);
	asRoles[FFR_ShiftIn].Init("SI", 1, PT_Input, false);
	asRoles[FFR_ShiftOut].Init("SO", 1, PT_Input, false);
	asRoles[FFR_Reset].Init("MR", 1, PT_Input, false);
	asRoles[FFR_OutputEnable].Init("OE", 1, PT_Input, false);
	asRoles[FFR_Output].Init("Q", uiBits, PT_Output, false);
	asRoles[FFR_InputReady].Init("DIR", 1, PT_Output, false);
	asRoles[FFR_OutputReady].Init("DOR", 1, PT_Output, false);
	return FFR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::ResetState(void)
{
	size			i;
	SFifoPlace*		psPlace;

	mbUnknown = IsPowerUpUnknown();
	for (i = 0; i < FIFO_WORDS; i++)
	{
		psPlace = &masPlaces[i];
		PowerUpKnownBits(&psPlace->sWord, GetGroupPins()->GetBitCount(FFR_Output));
		psPlace->bFull = !mbUnknown && (PowerUpBits(1) != 0);
		psPlace->iSince = 0;
	}
	mbWaiting = false;
	ReadReady(&msReady);
	mcShiftIn.Init();
	mcShiftOut.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Words it powered up with move on.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::SimulationStarted(CTimeline* pcTimeline)
{
	CTickEvent::Schedule(NanosecondsToTime(FIFO_STAGE_TIME), this, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::WriteOutputs(CTimeline* pcTimeline)
{
	if (GetGroupPins()->IsLow(pcTimeline, FFR_OutputEnable, 0))
	{
		GetGroupPins()->WriteKnownBits(pcTimeline, FFR_Output, 0, &masPlaces[FIFO_WORDS - 1].sWord);
	}
	msReady.WriteBit(pcTimeline, GetGroupPins()->GetPin(FFR_InputReady, 0), 0);
	msReady.WriteBit(pcTimeline, GetGroupPins()->GetPin(FFR_OutputReady, 0), 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: each chip's own pins, in the words CChipInputs has for them.
void CFifo::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, FFR_ShiftIn, FFR_OutputEnable);
	sTake.Init(pcPins->GetPin(FFR_ShiftIn, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(FFR_Reset, 0), false);
	pcInputs->AddTaken(pcPins, FFR_Data, 0, &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			uiRole;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	for (uiRole = FFR_ShiftIn; uiRole <= FFR_ShiftOut; uiRole++)
	{
		pcInputs->AddPulse(pcPins->GetPin(uiRole, 0), true, psTimes->fClockHigh);
		pcInputs->AddPulse(pcPins->GetPin(uiRole, 0), false, psTimes->fClockLow);
	}
	pcInputs->AddPulse(pcPins->GetPin(FFR_Reset, 0), true, psTimes->fResetPulse);
	sTake.Init(pcPins->GetPin(FFR_ShiftIn, 0), true);
	pcInputs->AddTime(pcPins->GetPin(FFR_Reset, 0), TV_Low, &sTake, psTimes->fRecovery, PART_NO_TIME);
	sTake.OnlyWhile(pcPins->GetPin(FFR_Reset, 0), false);
	pcInputs->AddTimes(pcPins, FFR_Data, 0, &sTake, psTimes->fSetup, psTimes->fHold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	if (pcPort == pcPins->GetPin(FFR_ShiftIn, 0))
	{
		if (mcShiftIn.Rises(pcPort->Read(pcTimeline)))
		{
			mbWaiting = true;
		}
		else if (pcPort->Read(pcTimeline).IsLow())
		{
			mbWaiting = false;
		}
	}
	else if (pcPort == pcPins->GetPin(FFR_ShiftOut, 0))
	{
		if (mcShiftOut.Falls(pcPort->Read(pcTimeline)) && masPlaces[FIFO_WORDS - 1].bFull)
		{
			SetPlace(pcTimeline, FIFO_WORDS - 1, false);
		}
	}
	else if (pcPort == pcPins->GetPin(FFR_Reset, 0))
	{
		if (pcPort->Read(pcTimeline).IsHigh())
		{
			Empty(pcTimeline);
		}
	}
	else if (pcPort == pcPins->GetPin(FFR_OutputEnable, 0))
	{
		if (pcPort->Read(pcTimeline).IsLow())
		{
			pcPins->WriteKnownBits(pcTimeline, FFR_Output, 0, &masPlaces[FIFO_WORDS - 1].sWord);
		}
		else
		{
			pcPins->WriteImpedance(pcTimeline, FFR_Output, 0);
		}
	}
	ShiftIn(pcTimeline);
	WriteReadyChanges(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The word next to it can move once it has been so for FIFO_STAGE_TIME.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::SetPlace(CTimeline* pcTimeline, size uiPlace, bool bFull)
{
	masPlaces[uiPlace].bFull = bFull;
	masPlaces[uiPlace].iSince = pcTimeline->GetTime();
	CTickEvent::Schedule(NanosecondsToTime(FIFO_STAGE_TIME), this, pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The word on the data pins, if SI is waiting and the first place has been
// empty for FIFO_STAGE_TIME: DIR is high that long between two words even
// with SI held high, for the FIFO before this one to see it.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::ShiftIn(CTimeline* pcTimeline)
{
	SKnownBits	sWord;

	if (!mbWaiting || mbUnknown || masPlaces[0].bFull || GetGroupPins()->IsHigh(pcTimeline, FFR_Reset, 0))
	{
		return;
	}
	if (masPlaces[0].iSince > pcTimeline->GetTime() - NanosecondsToTime(FIFO_STAGE_TIME))
	{
		return;
	}
	mbWaiting = false;
	sWord.Init(0, GetGroupPins()->GetBitMask(FFR_Data));
	GetGroupPins()->ReadKnownBits(pcTimeline, FFR_Data, 0, &sWord);
	masPlaces[0].sWord = sWord;
	SetPlace(pcTimeline, 0, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::Empty(CTimeline* pcTimeline)
{
	size	i;

	for (i = 0; i < FIFO_WORDS; i++)
	{
		if (masPlaces[i].bFull || mbUnknown)
		{
			SetPlace(pcTimeline, i, false);
		}
	}
	mbUnknown = false;
	mbWaiting = GetGroupPins()->IsHigh(pcTimeline, FFR_ShiftIn, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the place's word can move to the next.
//
//////////////////////////////////////////////////////////////////////////
bool CFifo::CanMove(CTimeline* pcTimeline, size uiPlace)
{
	int64	iLatest;

	if (!masPlaces[uiPlace].bFull || masPlaces[uiPlace + 1].bFull)
	{
		return false;
	}
	iLatest = pcTimeline->GetTime() - NanosecondsToTime(FIFO_STAGE_TIME);
	return (masPlaces[uiPlace].iSince <= iLatest) && (masPlaces[uiPlace + 1].iSince <= iLatest);
}


//////////////////////////////////////////////////////////////////////////
//
// From the last place back, as a place just emptied isn't filled at once.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::ExecuteTick(CTimeline* pcTimeline)
{
	size		i;
	SKnownBits	sWord;

	for (i = FIFO_WORDS - 1; i > 0; i--)
	{
		if (CanMove(pcTimeline, i - 1))
		{
			sWord = masPlaces[i - 1].sWord;
			if (i == FIFO_WORDS - 1)
			{
				SetLastWord(pcTimeline, &sWord);
			}
			masPlaces[i].sWord = sWord;
			SetPlace(pcTimeline, i, true);
			SetPlace(pcTimeline, i - 1, false);
		}
	}
	ShiftIn(pcTimeline);
	WriteReadyChanges(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Drives what of the word is different from the last's, if it's driving.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::SetLastWord(CTimeline* pcTimeline, SKnownBits* psWord)
{
	if (GetGroupPins()->IsLow(pcTimeline, FFR_OutputEnable, 0))
	{
		GetGroupPins()->WriteKnownBits(pcTimeline, FFR_Output, 0, psWord, psWord->GetChanges(&masPlaces[FIFO_WORDS - 1].sWord));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// DIR then DOR.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::ReadReady(SKnownBits* psReady)
{
	psReady->Init((masPlaces[0].bFull ? 0 : 1) | (masPlaces[FIFO_WORDS - 1].bFull ? 2 : 0), mbUnknown ? 3 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFifo::WriteReadyChanges(CTimeline* pcTimeline)
{
	SKnownBits	sReady;
	uint32		uiChanges;
	size		i;

	ReadReady(&sReady);
	uiChanges = sReady.GetChanges(&msReady);
	msReady = sReady;
	for (i = 0; i < 2; i++)
	{
		if (((uiChanges >> i) & 1) != 0)
		{
			msReady.WriteBit(pcTimeline, GetGroupPins()->GetPin(FFR_InputReady + i, 0), i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Place for each, the first first.
//
//////////////////////////////////////////////////////////////////////////
void CFifo::SaveXML(CXMLWriter* pcWriter)
{
	size	i;

	pcWriter->Attribute("unknown", mbUnknown);
	pcWriter->Attribute("waiting", mbWaiting);
	mcShiftIn.SaveXML(pcWriter, "shiftIn");
	mcShiftOut.SaveXML(pcWriter, "shiftOut");
	for (i = 0; i < FIFO_WORDS; i++)
	{
		pcWriter->Begin("Place");
		masPlaces[i].sWord.SaveXML(pcWriter, "word");
		pcWriter->Attribute("full", masPlaces[i].bFull);
		pcWriter->Attribute("since", masPlaces[i].iSince);
		pcWriter->End();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFifo::LoadXML(CMarkupTag* pcTag)
{
	size			i;
	STagIterator	sIter;
	CMarkupTag*		pcPlace;
	SFifoPlace*		psPlace;

	if (!LoadStateBool(pcTag, "unknown", &mbUnknown) || !LoadStateBool(pcTag, "waiting", &mbWaiting) || !mcShiftIn.LoadXML(pcTag, "shiftIn") || !mcShiftOut.LoadXML(pcTag, "shiftOut"))
	{
		return false;
	}
	pcPlace = pcTag->GetTag("Place", &sIter);
	for (i = 0; i < FIFO_WORDS; i++)
	{
		if (pcPlace == NULL)
		{
			return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a Place for each word.", NULL);
		}
		psPlace = &masPlaces[i];
		if (!psPlace->sWord.LoadXML(pcPlace, "word", GetGroupPins()->GetBitMask(FFR_Output)) || !LoadStateBool(pcPlace, "full", &psPlace->bFull) || !LoadStateInt64(pcPlace, "since", 0, MAX_INT64, &psPlace->iSince))
		{
			return false;
		}
		pcPlace = pcTag->GetNextTag(&sIter);
	}
	ReadReady(&msReady);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFifo::NumWords(void) const
{
	size	i;
	size	uiWords;

	uiWords = 0;
	for (i = 0; i < FIFO_WORDS; i++)
	{
		uiWords += masPlaces[i].bFull ? 1 : 0;
	}
	return uiWords;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFifo::GetType(void) { return FIFO_TYPE; }
const char* CFifo::GetStateXMLName(void) const { return "FifoState"; }
CGroupPins* CFifo::GetGroupPins(void) { return (CGroupPins*)&mpPins; }


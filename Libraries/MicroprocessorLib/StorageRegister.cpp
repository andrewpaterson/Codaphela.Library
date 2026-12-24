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
#include "StateXMLFields.h"
#include "Timeline.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "StorageRegister.h"

//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bShift)
{
	PreInit();

	//noinspection RepeatedExpression: how the Init of every chip that remembers something ends.
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	mbShift = bShift;
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CStorageRegister::Class(void)
{
	CIntegratedCircuit::Class();

	U_Bool(mbShift);
	U_Unknown(SKnownBits, msBits);
	U_Unknown(SKnownBits, msBefore);
	U_Int64(miClocked);
	U_Unknown(SKnownBits, msStored);
	U_Unknown(SKnownBits, msLast);
	U_Unknown(CClockEdge, mcInputClock);
	U_Unknown(CClockEdge, mcStorageClock);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see EStorageRegisterRole), into asRoles, named as a
// 74LVC595's or a 74HC590's.
//
//////////////////////////////////////////////////////////////////////////
size CStorageRegister::GetRoles(SGroupPinRole* asRoles, size uiBits, bool bShift)
{
	asRoles[SGR_Input].Init(bShift ? "DS" : "CE", 1, PT_Input, false);
	asRoles[SGR_InputClock].Init(bShift ? "SHCP" : "CPC", 1, PT_Input, false);
	asRoles[SGR_Reset].Init(bShift ? "MR" : "MRC", 1, PT_Input, false);
	asRoles[SGR_StorageClock].Init(bShift ? "STCP" : "CPR", 1, PT_Input, false);
	asRoles[SGR_OutputEnable].Init("OE", 1, PT_Input, false);
	asRoles[SGR_Output].Init("Q", uiBits, PT_Output, false);
	asRoles[SGR_Last].Init(bShift ? "Q7S" : "RCO", 1, PT_Output, false);
	return SGR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::ResetState(void)
{
	PowerUpKnownBits(&msBits, GetGroupPins()->GetBitCount(SGR_Output));
	PowerUpKnownBits(&msStored, GetGroupPins()->GetBitCount(SGR_Output));
	msBefore = msBits;
	miClocked = -1;
	ReadLast(&msLast);
	mcInputClock.Init();
	mcStorageClock.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::WriteOutputs(CTimeline* pcTimeline)
{
	WriteStored(pcTimeline, GetMask());
	msLast.WriteBit(pcTimeline, GetGroupPins()->GetPin(SGR_Last, 0), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The stored bits of uiWhich, while the outputs are enabled.
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::WriteStored(CTimeline* pcTimeline, uint32 uiWhich)
{
	if (GetGroupPins()->IsLow(pcTimeline, SGR_OutputEnable, 0))
	{
		GetGroupPins()->WriteKnownBits(pcTimeline, SGR_Output, 0, &msStored, uiWhich);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A counter's first pin is an enable, a shift register's the bit it takes.
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, mbShift ? SGR_InputClock : SGR_Input, SGR_OutputEnable);
	if (mbShift)
	{
		sTake.Init(pcPins->GetPin(SGR_InputClock, 0), true);
		sTake.OnlyWhile(pcPins->GetPin(SGR_Reset, 0), true);
		pcInputs->AddTaken(pcPins, SGR_Input, 0, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			uiRole;

	if (psTimes == NULL)
	{
		return;
	}
	pcPins = GetGroupPins();
	for (uiRole = SGR_InputClock; uiRole <= SGR_StorageClock; uiRole += SGR_StorageClock - SGR_InputClock)
	{
		pcInputs->AddPulse(pcPins->GetPin(uiRole, 0), true, psTimes->fClockHigh);
		pcInputs->AddPulse(pcPins->GetPin(uiRole, 0), false, psTimes->fClockLow);
	}
	pcInputs->AddPulse(pcPins->GetPin(SGR_Reset, 0), false, psTimes->fResetPulse);
	sTake.Init(pcPins->GetPin(SGR_StorageClock, 0), true);
	pcInputs->AddTime(pcPins->GetPin(SGR_InputClock, 0), TV_High, &sTake, psTimes->fStoreSetup, PART_NO_TIME);
	sTake.Init(pcPins->GetPin(SGR_InputClock, 0), true);
	pcInputs->AddTime(pcPins->GetPin(SGR_Reset, 0), TV_High, &sTake, psTimes->fRecovery, PART_NO_TIME);
	sTake.OnlyWhile(pcPins->GetPin(SGR_Reset, 0), true);
	pcInputs->AddTime(pcPins->GetPin(SGR_Input, 0), TV_Undriven, &sTake, mbShift ? psTimes->fSetup : psTimes->fEnableSetup, psTimes->fHold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;
	size			uiRole;
	size			uiGroup;
	size			uiBit;

	pcPins = GetGroupPins();
	if (!pcPins->FindPin(pcPort, &uiRole, &uiGroup, &uiBit))
	{
		return;
	}

	if (uiRole == SGR_InputClock)
	{
		if (mcInputClock.Rises(pcPort->Read(pcTimeline)))
		{
			ClockInput(pcTimeline);
		}
	}
	else if (uiRole == SGR_StorageClock)
	{
		if (mcStorageClock.Rises(pcPort->Read(pcTimeline)))
		{
			ClockStorage(pcTimeline);
		}
	}
	else if (uiRole == SGR_Reset)
	{
		if (pcPins->IsLow(pcTimeline, SGR_Reset, 0))
		{
			msBits.Init();
			msBefore = msBits;
			WriteLastChange(pcTimeline);
		}
	}
	else if (uiRole == SGR_OutputEnable)
	{
		if (pcPins->IsLow(pcTimeline, SGR_OutputEnable, 0))
		{
			WriteStored(pcTimeline, GetMask());
		}
		else
		{
			pcPins->WriteImpedance(pcTimeline, SGR_Output, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shifts or counts, unless it's being cleared.
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::ClockInput(CTimeline* pcTimeline)
{
	SKnownBits	sInput;

	if (GetGroupPins()->IsLow(pcTimeline, SGR_Reset, 0))
	{
		return;
	}
	msBefore = msBits;
	miClocked = pcTimeline->GetTime();
	if (mbShift)
	{
		sInput.Init(0, 1);
		GetGroupPins()->ReadKnownBits(pcTimeline, SGR_Input, 0, &sInput);
		msBits.Init(((msBits.uiValue << 1) | sInput.uiValue) & GetMask(), ((msBits.uiUnknown << 1) | sInput.uiUnknown) & GetMask());
	}
	else if ((msBits.uiUnknown == 0) && GetGroupPins()->IsLow(pcTimeline, SGR_Input, 0))
	{
		msBits.Init((msBits.uiValue + 1) & GetMask());
	}
	WriteLastChange(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::ClockStorage(CTimeline* pcTimeline)
{
	SKnownBits	sStored;
	uint32		uiChanges;

	sStored = (miClocked == pcTimeline->GetTime()) ? msBefore : msBits;
	uiChanges = sStored.GetChanges(&msStored);
	msStored = sStored;
	WriteStored(pcTimeline, uiChanges);
}


//////////////////////////////////////////////////////////////////////////
//
// A shift register's highest bit, or low for a counter at its greatest.
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::ReadLast(SKnownBits* psLast)
{
	size	uiLast;

	uiLast = GetGroupPins()->GetBitCount(SGR_Output) - 1;
	if (mbShift)
	{
		psLast->Init((msBits.uiValue >> uiLast) & 1, (msBits.uiUnknown >> uiLast) & 1);
	}
	else
	{
		psLast->Init((msBits.uiValue != GetMask()) ? 1 : 0, (msBits.uiUnknown != 0) ? 1 : 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::WriteLastChange(CTimeline* pcTimeline)
{
	SKnownBits	sLast;

	ReadLast(&sLast);
	if (sLast.GetChanges(&msLast) != 0)
	{
		msLast = sLast;
		msLast.WriteBit(pcTimeline, GetGroupPins()->GetPin(SGR_Last, 0), 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStorageRegister::SaveXML(CXMLWriter* pcWriter)
{
	msBits.SaveXML(pcWriter, "bits");
	msBefore.SaveXML(pcWriter, "before");
	pcWriter->Attribute("clocked", miClocked);
	msStored.SaveXML(pcWriter, "stored");
	mcInputClock.SaveXML(pcWriter, "inputClock");
	mcStorageClock.SaveXML(pcWriter, "storageClock");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStorageRegister::LoadXML(CMarkupTag* pcTag)
{
	if (!msBits.LoadXML(pcTag, "bits", GetMask()) || !msBefore.LoadXML(pcTag, "before", GetMask()) || !msStored.LoadXML(pcTag, "stored", GetMask()) ||
		!LoadStateInt64(pcTag, "clocked", -1, MAX_INT64, &miClocked) || !mcInputClock.LoadXML(pcTag, "inputClock") || !mcStorageClock.LoadXML(pcTag, "storageClock"))
	{
		return false;
	}
	ReadLast(&msLast);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStorageRegister::GetType(void) { return mbShift ? SHIFT_REGISTER_TYPE : REGISTERED_COUNTER_TYPE; }
const char* CStorageRegister::GetStateXMLName(void) const { return "StorageRegisterState"; }
CGroupPins* CStorageRegister::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
bool CStorageRegister::IsShift(void) const { return mbShift; }
uint32 CStorageRegister::GetBits(void) const { return msBits.uiValue; }
uint32 CStorageRegister::GetStored(void) const { return msStored.uiValue; }
uint32 CStorageRegister::GetMask(void) { return GetGroupPins()->GetBitMask(SGR_Output); }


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
#include "BaseLib/Logger.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "Voltage.h"
#include "Timeline.h"
#include "TickEvent.h"
#include "TraceChange.h"
#include "SignalWatch.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "BusSwitch.h"


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bSelect, bool bHighEnables, bool bTranslator)
{
	size	i;

	PreInit();

	masGroups.Init();
	for (i = 0; i < pPins->GetGroupCount(); i++)
	{
		masGroups.Add();
	}
	mbSelect = bSelect;
	mbHighEnables = bHighEnables;
	mbTranslator = bTranslator;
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
void CBusSwitch::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(CArrayBusSwitchGroup, masGroups);
	U_Bool(mbSelect);
	U_Bool(mbHighEnables);
	U_Bool(mbTranslator);
	U_Float32(mfPassVoltage);
	U_Float32(mfHoldVoltage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::Free(void)
{
	masGroups.Kill();
	CIntegratedCircuit::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of a bus switch's pins (see EBusSwitchRole), into asRoles: two
// sides of uiBits, or with uiSelectBits inputs for each value of the shared
// select and one output a group.
//
//////////////////////////////////////////////////////////////////////////
size CBusSwitch::GetRoles(SGroupPinRole* asRoles, size uiBits, size uiSelectBits, bool bGroupEnables)
{
	if (uiSelectBits > BUS_SWITCH_MAX_SELECT_BITS)
	{
		uiSelectBits = BUS_SWITCH_MAX_SELECT_BITS;
	}
	asRoles[BSR_A].Init((uiSelectBits > 0) ? "I" : "A", (uiSelectBits > 0) ? (size)1 << uiSelectBits : uiBits, PT_Bidirectional, false);
	asRoles[BSR_B].Init((uiSelectBits > 0) ? "Y" : "B", (uiSelectBits > 0) ? 1 : uiBits, PT_Bidirectional, false);
	asRoles[BSR_Enable].Init((uiSelectBits > 0) ? "E" : "OE", 1, PT_Input, !bGroupEnables);
	if (uiSelectBits == 0)
	{
		return BSR_Select;
	}
	asRoles[BSR_Select].Init("S", uiSelectBits, PT_Input, true);
	return BSR_Select + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Every switch off, telling no one.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::ResetState(void)
{
	size				i;
	size				j;
	SBusSwitchGroup*	psGroup;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		psGroup->iOn = BUS_SWITCH_OFF;
		psGroup->iNext = BUS_SWITCH_OFF;
		psGroup->iNextTime = 0;
		for (j = 0; j < GetGroupPins()->GetBitCount(BSR_B); j++)
		{
			GetGroupPins()->GetPin(BSR_B, i, j)->Unjoin();
		}
	}
	mfPassVoltage = 0.0f;
	mfHoldVoltage = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::SimulationStarted(CTimeline* pcTimeline)
{
	SetVoltages(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::SetVoltages(CTimeline* pcTimeline)
{
	CVoltageConfigurationSource*	pcSource;
	float32							fVcc;

	pcSource = GetVoltageConfigurationSource();
	fVcc = GetVCC(pcTimeline->GetTime());
	mfPassVoltage = pcSource->GetVoltageOut(true, fVcc);
	mfHoldVoltage = mbTranslator ? pcSource->GetHighVoltageIn(fVcc) : mfPassVoltage;
}


//////////////////////////////////////////////////////////////////////////
//
// It drives nothing: its switches go to what its enables and select say.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::WriteOutputs(CTimeline* pcTimeline)
{
	ReadGroups(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// What it passes goes with its supply.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::VccChanged(CTimeline* pcTimeline, float32 fOldVcc)
{
	size	i;

	CIntegratedCircuit::VccChanged(pcTimeline, fOldVcc);
	SetVoltages(pcTimeline);
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		if (masGroups.Get(i)->iOn != BUS_SWITCH_OFF)
		{
			SwitchGroup(pcTimeline, i, masGroups.Get(i)->iOn);
		}
	}
	ReadGroups(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Without power its switches are off.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::PowerGone(CTimeline* pcTimeline)
{
	size	i;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		masGroups.Get(i)->iNext = BUS_SWITCH_OFF;
		SwitchGroup(pcTimeline, i, BUS_SWITCH_OFF);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its enables, and its select, which turns switches on as they do.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::GetChipInputs(CChipInputs* pcInputs)
{
	pcInputs->AddControls(GetGroupPins(), BSR_Enable, GetGroupPins()->GetRoleCount() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBusSwitch::IsSwitch(void) const { return true; }


//////////////////////////////////////////////////////////////////////////
//
// The switched pins only pass on what's on them.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;

	if (!IsPowered(pcTimeline->GetTime()) || !GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit))
	{
		return;
	}
	if ((uiRole == BSR_Enable) || (uiRole == BSR_Select))
	{
		ReadGroups(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the group's enable and the select say it should be joined to.
//
//////////////////////////////////////////////////////////////////////////
int64 CBusSwitch::ReadGroup(CTimeline* pcTimeline, size uiGroup)
{
	CGroupPins*		pcPins;
	bool			bOn;
	uint32			uiSelect;

	pcPins = GetGroupPins();
	bOn = mbHighEnables ? pcPins->IsHigh(pcTimeline, BSR_Enable, uiGroup) : pcPins->IsLow(pcTimeline, BSR_Enable, uiGroup);
	uiSelect = 0;
	if (bOn && mbSelect)
	{
		uiSelect = pcPins->ReadBits(pcTimeline, BSR_Select, uiGroup, &bOn);
	}
	return bOn ? (int64)uiSelect : BUS_SWITCH_OFF;
}


//////////////////////////////////////////////////////////////////////////
//
// Each group that isn't as its pins say, or about to be, will be after the
// time that takes.  A change undone before then never happens.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::ReadGroups(CTimeline* pcTimeline)
{
	size				i;
	SBusSwitchGroup*	psGroup;
	int64				iTo;
	int64				iDelay;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		iTo = ReadGroup(pcTimeline, i);
		if (iTo == psGroup->iNext)
		{
			continue;
		}
		if (iTo == psGroup->iOn)
		{
			psGroup->iNext = iTo;
		}
		else if (GetSwitchTime(pcTimeline, psGroup->iOn, iTo, &iDelay))
		{
			psGroup->iNext = iTo;
			psGroup->iNextTime = pcTimeline->GetTime() + iDelay;
			CTickEvent::Schedule(iDelay, this, pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False at a VCC its family has no times for.
//
//////////////////////////////////////////////////////////////////////////
bool CBusSwitch::GetSwitchTime(CTimeline* pcTimeline, int64 iFrom, int64 iTo, int64* piDelay)
{
	CVoltageConfiguration*	pcConfiguration;

	pcConfiguration = GetVoltageConfigurationSource()->Get(GetVCC(pcTimeline->GetTime()));
	if (pcConfiguration == NULL)
	{
		return false;
	}
	if (iTo == BUS_SWITCH_OFF)
	{
		*piDelay = pcConfiguration->GetLowToDisableSlewTime();
	}
	else if (iFrom == BUS_SWITCH_OFF)
	{
		*piDelay = pcConfiguration->GetHighToEnableSlewTime();
	}
	else
	{
		*piDelay = pcConfiguration->GetLowToHighSlewTime();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::ExecuteTick(CTimeline* pcTimeline)
{
	size				i;
	SBusSwitchGroup*	psGroup;

	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		if ((psGroup->iNext != psGroup->iOn) && (psGroup->iNextTime <= pcTimeline->GetTime()))
		{
			SwitchGroup(pcTimeline, i, psGroup->iNext);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group's switches join their B pins to the A pins of iTo, or to
// nothing, and the traces that moves are told.
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::SwitchGroup(CTimeline* pcTimeline, size uiGroup, int64 iTo)
{
	SBusSwitchGroup*	psGroup;
	size				i;
	CLogicPort*			pcB;
	CLogicPort*			pcFrom;
	CLogicPort*			pcTo;
	CTraceChange		cChange;
	int64				iFrom;

	psGroup = masGroups.Get(uiGroup);
	iFrom = psGroup->iOn;
	psGroup->iOn = iTo;
	for (i = 0; i < GetGroupPins()->GetBitCount(BSR_B); i++)
	{
		pcB = GetGroupPins()->GetPin(BSR_B, uiGroup, i);
		pcFrom = GetAPin(uiGroup, iFrom, i);
		pcTo = GetAPin(uiGroup, iTo, i);
		cChange.Init(pcTimeline->GetTime());
		cChange.Add(pcB->GetTrace());
		cChange.Add((pcFrom != NULL) ? pcFrom->GetTrace() : NULL);
		cChange.Add((pcTo != NULL) ? pcTo->GetTrace() : NULL);
		pcB->Unjoin();
		JoinGroup(uiGroup, i);
		cChange.Notify(pcTimeline);
		cChange.Kill();
		if ((pcTimeline->GetSignalWatch() != NULL) && (pcB->GetTrace() != NULL))
		{
			pcTimeline->GetSignalWatch()->TraceJoined(pcB->GetTrace());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::JoinGroup(size uiGroup, size uiBit)
{
	CLogicPort*		pcA;

	pcA = GetAPin(uiGroup, masGroups.Get(uiGroup)->iOn, uiBit);
	if (pcA != NULL)
	{
		GetGroupPins()->GetPin(BSR_B, uiGroup, uiBit)->Join(pcA, mfPassVoltage, mfHoldVoltage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The A pin the group's B pin uiBit is joined to with the group at iOn, NULL
// when it's off.
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CBusSwitch::GetAPin(size uiGroup, int64 iOn, size uiBit)
{
	if (iOn == BUS_SWITCH_OFF)
	{
		return NULL;
	}
	return GetGroupPins()->GetPin(BSR_A, uiGroup, mbSelect ? (size)iOn : uiBit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBusSwitch::SaveXML(CXMLWriter* pcWriter)
{
	size				i;
	SBusSwitchGroup*	psGroup;

	pcWriter->Attribute("passVoltage", mfPassVoltage);
	pcWriter->Attribute("holdVoltage", mfHoldVoltage);
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		psGroup = masGroups.Get(i);
		pcWriter->Begin("Group");
		pcWriter->Attribute("on", psGroup->iOn);
		pcWriter->Attribute("next", psGroup->iNext);
		pcWriter->Attribute("nextTime", psGroup->iNextTime);
		pcWriter->End();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its switches are joined again without telling their traces' ports, whose
// own state is loaded with them.
//
//////////////////////////////////////////////////////////////////////////
bool CBusSwitch::LoadXML(CMarkupTag* pcTag)
{
	size				i;
	size				j;
	int64				iLast;
	SBusSwitchGroup*	psGroup;
	STagIterator		sIter;
	CMarkupTag*			pcGroup;

	ResetState();
	if (!pcTag->GetFloat32Attribute("passVoltage", &mfPassVoltage) || !pcTag->GetFloat32Attribute("holdVoltage", &mfHoldVoltage))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a passVoltage and holdVoltage.", NULL);
	}
	iLast = mbSelect ? (int64)GetGroupPins()->GetBitCount(BSR_A) - 1 : 0;
	pcGroup = pcTag->GetTag("Group", &sIter);
	for (i = 0; i < masGroups.NumElements(); i++)
	{
		if (pcGroup == NULL)
		{
			return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a Group for each group.", NULL);
		}
		psGroup = masGroups.Get(i);
		if (!LoadStateInt64(pcGroup, "on", BUS_SWITCH_OFF, iLast, &psGroup->iOn) ||
			!LoadStateInt64(pcGroup, "next", BUS_SWITCH_OFF, iLast, &psGroup->iNext) ||
			!LoadStateInt64(pcGroup, "nextTime", 0, MAX_INT64, &psGroup->iNextTime))
		{
			return false;
		}
		for (j = 0; j < GetGroupPins()->GetBitCount(BSR_B); j++)
		{
			JoinGroup(i, j);
		}
		pcGroup = pcTag->GetNextTag(&sIter);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBusSwitch::GetType(void) { return BUS_SWITCH_TYPE; }
const char* CBusSwitch::GetStateXMLName(void) const { return "BusSwitchState"; }
CGroupPins* CBusSwitch::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
int CBusSwitch::GetOn(size uiGroup) { return (int)masGroups.Get(uiGroup)->iOn; }
float32 CBusSwitch::GetPassVoltage(void) const { return mfPassVoltage; }


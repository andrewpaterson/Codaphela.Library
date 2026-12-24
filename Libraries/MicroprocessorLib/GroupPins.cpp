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
#include "BaseLib/StringHelper.h"
#include "LongTime.h"
#include "GroupPins.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SGroupPinRole::Init(const char* szRoleName, size uiBitCount, EPortType ePortType, bool bSharedByGroups)
{
	szName = szRoleName;
	uiBits = uiBitCount;
	eType = ePortType;
	bShared = bSharedByGroups;
}


//////////////////////////////////////////////////////////////////////////
//
// The roles' pins in order, each group's after the last's.  A shared
// role's pins are named without a group number.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::Init(size uiGroups, SGroupPinRole* asRoles, size uiNumRoles, CVoltageConfigurationSource* pcVoltageConfiguration)
{
	size					i;
	size					j;
	size					k;
	size					uiGroupCount;
	SGroupPinRoleStore*		psRole;
	CLogicPort*				pcPort;
	CChars					szName;

	PreInit();

	CPins::Init();
	muiGroups = (uiGroups < 1) ? 1 : uiGroups;
	masRoles.Init();
	mapcPorts.Init();
	for (i = 0; i < uiNumRoles; i++)
	{
		psRole = masRoles.Add();
		StrCpySafe(psRole->szName, asRoles[i].szName, GROUP_PIN_ROLE_NAME);
		psRole->uiBits = asRoles[i].uiBits;
		psRole->eType = asRoles[i].eType;
		psRole->bShared = asRoles[i].bShared;
		psRole->uiFirstPort = mapcPorts.NumElements();

		uiGroupCount = psRole->bShared ? 1 : muiGroups;
		for (j = 0; j < uiGroupCount; j++)
		{
			for (k = 0; k < psRole->uiBits; k++)
			{
				szName.Init();
				CalculateGroupPortName(&szName, j, uiGroupCount, psRole->szName, k, psRole->uiBits);
				pcPort = NewMalloc<CLogicPort>();
				pcPort->Init(psRole->eType, this, szName.Text(), pcVoltageConfiguration);
				mapcPorts.Add(pcPort);
				szName.Kill();
			}
		}
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::Class(void)
{
	CPins::Class();

	U_Size(muiGroups);
	U_Unknown(CArrayGroupPinRoleStore, masRoles);
	U_Unknown(CArrayLogicPortPtr, mapcPorts);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports are freed by CPortHolder.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::Free(void)
{
	mapcPorts.Kill();
	masRoles.Kill();
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Every pin of the role is powered from the chip's second VCC, which is
// added if it hasn't one.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::UseSecondVcc(size uiRole)
{
	size			i;
	size			j;
	CPowerInPort*	pcSupply;

	pcSupply = AddSecondVcc();
	for (i = 0; i < muiGroups; i++)
	{
		for (j = 0; j < GetBitCount(uiRole); j++)
		{
			GetPin(uiRole, i, j)->SetSupply(pcSupply);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long each of the role's pins takes to change from now on (see
// CLogicPort::SetOutputDelay).
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::SetOutputDelay(size uiRole, float64 fNanoseconds)
{
	size	i;
	size	j;

	for (i = 0; i < muiGroups; i++)
	{
		for (j = 0; j < GetBitCount(uiRole); j++)
		{
			GetPin(uiRole, i, j)->SetOutputDelay(NanosecondsToTime(fNanoseconds));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shared role's pin is the same whatever the group.
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CGroupPins::GetPin(size uiRole, size uiGroup, size uiBit)
{
	SGroupPinRoleStore*		psRole;

	psRole = masRoles.SafeGet(uiRole);
	if ((psRole == NULL) || (uiBit >= psRole->uiBits) || (uiGroup >= muiGroups))
	{
		return NULL;
	}
	if (psRole->bShared)
	{
		uiGroup = 0;
	}
	return mapcPorts.GetPtr(psRole->uiFirstPort + uiGroup * psRole->uiBits + uiBit);
}


//////////////////////////////////////////////////////////////////////////
//
// The role, group and bit of the port.  A shared role's port is group 0.
//
//////////////////////////////////////////////////////////////////////////
bool CGroupPins::FindPin(CLogicPort* pcPort, size* puiRole, size* puiGroup, size* puiBit)
{
	size					uiIndex;
	size					i;
	SGroupPinRoleStore*		psRole;
	size					uiOffset;

	uiIndex = mapcPorts.Find(pcPort);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	for (i = masRoles.NumElements(); i > 0; i--)
	{
		psRole = masRoles.Get(i - 1);
		if (uiIndex >= psRole->uiFirstPort)
		{
			uiOffset = uiIndex - psRole->uiFirstPort;
			*puiRole = i - 1;
			*puiGroup = uiOffset / psRole->uiBits;
			*puiBit = uiOffset % psRole->uiBits;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role, bit 0 the least significant.  A bit that
// isn't high reads low; pbAllDriven is whether every bit was high or low.
//
//////////////////////////////////////////////////////////////////////////
uint32 CGroupPins::ReadBits(CTimeline* pcTimeline, size uiRole, size uiGroup, bool* pbAllDriven)
{
	size			i;
	uint32			uiValue;
	STraceValue		sValue;
	bool			bAllDriven;

	uiValue = 0;
	bAllDriven = true;
	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		sValue = GetPin(uiRole, uiGroup, i)->Read(pcTimeline);
		if (sValue.IsHigh())
		{
			uiValue |= 1 << i;
		}
		else if (!sValue.IsLow())
		{
			bAllDriven = false;
		}
	}
	if (pbAllDriven != NULL)
	{
		*pbAllDriven = bAllDriven;
	}
	return uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role, as something that holds uiHeld takes them: a
// bit only just let go is what it was at (CLogicPort::ReadHeld), and one
// that's neither high nor low stays as it is in uiHeld.
//
//////////////////////////////////////////////////////////////////////////
uint32 CGroupPins::ReadHeldBits(CTimeline* pcTimeline, size uiRole, size uiGroup, uint32 uiHeld)
{
	size			i;
	STraceValue		sValue;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		sValue = GetPin(uiRole, uiGroup, i)->ReadHeld(pcTimeline);
		if (sValue.IsHigh())
		{
			uiHeld |= 1 << i;
		}
		else if (sValue.IsLow())
		{
			uiHeld &= ~(1 << i);
		}
	}
	return uiHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// Into psHeld each bit that's high or low, or was when only just let go,
// known; the others stay as held.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::ReadKnownBits(CTimeline* pcTimeline, size uiRole, size uiGroup, SKnownBits* psHeld)
{
	size			i;
	STraceValue		sValue;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		sValue = GetPin(uiRole, uiGroup, i)->ReadHeld(pcTimeline);
		if (sValue.IsHigh() || sValue.IsLow())
		{
			psHeld->uiUnknown &= ~(1 << i);
			psHeld->uiValue &= ~(1 << i);
			psHeld->uiValue |= sValue.IsHigh() ? (1 << i) : 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::WriteBits(CTimeline* pcTimeline, size uiRole, size uiGroup, uint32 uiValue)
{
	size	i;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		GetPin(uiRole, uiGroup, i)->WriteBool(pcTimeline, ((uiValue >> i) & 1) != 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bits of uiWhich, VCC/2 for one that isn't known.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::WriteKnownBits(CTimeline* pcTimeline, size uiRole, size uiGroup, const SKnownBits* psBits, uint32 uiWhich)
{
	size	i;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		if (((uiWhich >> i) & 1) != 0)
		{
			psBits->WriteBit(pcTimeline, GetPin(uiRole, uiGroup, i), i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::WriteImpedance(CTimeline* pcTimeline, size uiRole, size uiGroup)
{
	size	i;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		GetPin(uiRole, uiGroup, i)->WriteImpedance(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::WriteUnknown(CTimeline* pcTimeline, size uiRole, size uiGroup)
{
	size	i;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		GetPin(uiRole, uiGroup, i)->WriteUnknown(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Drives a group's bits of a role at VCC/2, neither high nor low.
//
//////////////////////////////////////////////////////////////////////////
void CGroupPins::WriteHalf(CTimeline* pcTimeline, size uiRole, size uiGroup)
{
	size	i;

	for (i = 0; i < GetBitCount(uiRole); i++)
	{
		GetPin(uiRole, uiGroup, i)->WriteHalf(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroupPins::IsLow(CTimeline* pcTimeline, size uiRole, size uiGroup, size uiBit)
{
	return GetPin(uiRole, uiGroup, uiBit)->Read(pcTimeline).IsLow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGroupPins::IsHigh(CTimeline* pcTimeline, size uiRole, size uiGroup, size uiBit)
{
	return GetPin(uiRole, uiGroup, uiBit)->Read(pcTimeline).IsHigh();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CGroupPins::GetRoleCount(void) const { return masRoles.NumElements(); }
size CGroupPins::GetGroupCount(void) const { return muiGroups; }
uint32 CGroupPins::GetBitMask(size uiRole) { return (uint32)((1ULL << GetBitCount(uiRole)) - 1); }
size CGroupPins::GetBitCount(size uiRole) { return masRoles.SafeGet(uiRole) != NULL ? masRoles.Get(uiRole)->uiBits : 0; }


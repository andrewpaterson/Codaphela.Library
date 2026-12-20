/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "Input.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::Init(CNativeInput* pcNativeInput)
{
	PreInit();

	muiSequence = 0;
	muiTime = 0;
	muiLastTime = 0;
	mpDevices = OLMalloc<CInputDevices>(Lifetime(), &mcActions);
	mpcNativeInput = pcNativeInput;
	mcProgramInput.Init();
	mbReleaseAll = false;
	mcActions.Init(&mpDevices);

	if (mpcNativeInput)
	{
		mpcNativeInput->AddDevicesTo(&mpDevices);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::Class(void)
{
	Nes(M_Pointer(mpDevices));
	U_Unknown(CInputActions, mcActions);
	U_UInt32(muiSequence);
	U_UInt32(muiTime);
	U_UInt32(muiLastTime);
	U_Pointer(mpcNativeInput);
	U_Unknown(CProgramInput, mcProgramInput);
	U_Bool(mbReleaseAll);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInput::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInput::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::Free(void)
{
	//The devices are freed after this (they are Nes).
	mcActions.Kill();
	mcProgramInput.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInput::Read(const char* szDirectory)
{
	if (!szDirectory)
	{
		szDirectory = "../../CommonLibraries/Libraries/InputLib/xml";
	}
	return mpDevices->Read(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::AddProgramInput(void)
{
	mcProgramInput.AddFormat(&mpDevices);
	mcProgramInput.AddCategory(&mpDevices);
	mcProgramInput.AddDevicesTo(&mpDevices);
}


//////////////////////////////////////////////////////////////////////////
//
// For native input whose devices are described in the XML given to Read.
// Init(pcNativeInput) adds the devices before Read can be called.
//
//////////////////////////////////////////////////////////////////////////
bool CInput::AddNativeInput(CNativeInput* pcNativeInput)
{
	if (mpcNativeInput)
	{
		return gcLogger.Error2(__METHOD__, " Native input is already set.", NULL);
	}

	mpcNativeInput = pcNativeInput;
	mpcNativeInput->AddDevicesTo(&mpDevices);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::Step(void)
{
	muiSequence++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::Update(void)
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	ClearStateFlags();
	ClearEvents();
	if (mbReleaseAll)
	{
		bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
		while (bExists)
		{
			pcInputDevice->ReleaseAll(muiSequence);
			bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
		}
		mbReleaseAll = false;
	}
	if (mpcNativeInput)
	{
		mpcNativeInput->Update(&mpDevices, muiSequence);
	}
	mcProgramInput.Update(&mpDevices, muiSequence);
	UpdateRestEvents();
	SortEvents();
	TimeEvents();

	mpDevices->UpdateVirtualDevicesEvents();

	UpdateChords();
	Step();
	muiLastTime = muiTime;
}


//////////////////////////////////////////////////////////////////////////
//
// For when the program's window loses focus: the platform sends what's let
// go after that to the window that has it, so this never hears of it.  At
// the next Update every key, button and axis not at rest goes to rest, with
// events, before what the platform gives, so the chords and actions let go
// of them too.  Ctrl let go in another program doesn't make a later click
// a Ctrl+click.
//
//////////////////////////////////////////////////////////////////////////
void CInput::ReleaseAll(void)
{
	mbReleaseAll = true;
}


//////////////////////////////////////////////////////////////////////////
//
// uiTime is milliseconds from any start, it only needs to go forward.
// Update without it keeps the last time, so partial chords never age.
//
//////////////////////////////////////////////////////////////////////////
void CInput::Update(uint32 uiTime)
{
	muiTime = uiTime;
	Update();
}


//////////////////////////////////////////////////////////////////////////
//
// Each value read this update is given the time it came on Update's
// clock: as long before this update as its native input says it was had
// (CInputDeviceValues::SetTick), but not before the last update, when
// it would have been read.  A value with no time came now.  The chords
// judge timing by it, so a key pressed early in a long paint isn't taken
// as pressed at the paint's end.
//
//////////////////////////////////////////////////////////////////////////
void CInput::TimeEvents(void)
{
	CInputDevice*		pcInputDevice;
	SSetIterator		sIter;
	bool				bExists;
	CInputDeviceValue*	pcValue;
	int64				iNow;
	int64				iAge;
	int64				iOldest;

	iNow = GetDebugTickCount();
	iOldest = (int64)(uint32)(muiTime - muiLastTime);
	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcValue = pcInputDevice->GetInputValues()->StartIteration();
		while (pcValue)
		{
			if (pcValue->iTick < 0)
			{
				pcValue->uiTime = muiTime;
			}
			else
			{
				iAge = iNow - pcValue->iTick;
				if (iAge < 0)
				{
					iAge = 0;
				}
				else if (iAge > iOldest)
				{
					iAge = iOldest;
				}
				pcValue->uiTime = muiTime - (uint32)iAge;
			}
			pcValue = pcInputDevice->GetInputValues()->Iterate(pcValue);
		}
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::ClearEvents(void)
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcInputDevice->ClearEvents();
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::SortEvents(void)
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcInputDevice->SortEvents();
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::DumpEvents()
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcInputDevice->DumpEvents();
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::ClearStateFlags(void)
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcInputDevice->ClearStateFlags();
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInput::UpdateRestEvents(void)
{
	CInputDevice*	pcInputDevice;
	SSetIterator	sIter;
	bool			bExists;

	bExists = mpDevices->mlcDevices.StartIteration(&sIter, &pcInputDevice);
	while (bExists)
	{
		pcInputDevice->UpdateRestEvents(muiSequence);
		bExists = mpDevices->mlcDevices.Iterate(&sIter, &pcInputDevice);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Gives each virtual device's chords the inputs its devices have just
// given.
//
//////////////////////////////////////////////////////////////////////////
void CInput::UpdateChords(void)
{
	CInputVirtualDevice*	pcVirtual;
	SSetIterator			sIter;
	bool					bExists;

	bExists = mpDevices->mlcVirtuals.StartIteration(&sIter, &pcVirtual);
	while (bExists)
	{
		pcVirtual->GetChords()->BeginUpdate(muiTime);
		pcVirtual->UpdateChords();
		pcVirtual->GetChords()->EndUpdate();
		bExists = mpDevices->mlcVirtuals.Iterate(&sIter, &pcVirtual);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInputCategory* CInput::GetCategory(const char* szName)
{
	return mpDevices->GetCategory(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CProgramInput* CInput::GetProgramInput(void) { return &mcProgramInput; }
CInputDevices* CInput::GetDevices(void) { return &mpDevices; }
CInputActions* CInput::GetActions(void) { return &mcActions; }


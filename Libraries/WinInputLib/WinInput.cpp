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
#include "WinInput.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinInput::Init(HWND hWnd, bool bExclusive)
{
	mhWnd = hWnd;
	mbExclusive = bExclusive;
	mcRaw.Init(this);
	mcJoystick.Init(this);
	mcXInput.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinInput::Kill(void)
{
	mcXInput.Kill();
	mcJoystick.Kill();
	mcRaw.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinInput::AddDevicesTo(CInputDevices* pcDevices)
{
	mcRaw.AddDevicesTo(pcDevices);
	mcJoystick.AddDevicesTo(pcDevices);
	mcXInput.AddDevicesTo(pcDevices);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinInput::Update(CInputDevices* pcDevices, uint32 uiSequence)
{
	mcRaw.Update(pcDevices, uiSequence);
	mcJoystick.Update(pcDevices, uiSequence);
	mcXInput.Update(pcDevices, uiSequence);
}


const CDirectInput* CWinInput::GetJoystick(void) const { return &mcJoystick; }
const CWinRawInput* CWinInput::GetRaw(void) const { return &mcRaw; }
CWinRawInput* CWinInput::GetRaw(void) { return &mcRaw; }
const CWinXInput* CWinInput::GetXInput(void) const { return &mcXInput; }
HWND CWinInput::GetHWnd(void) const { return mhWnd; }
bool CWinInput::IsExclusive(void) const { return mbExclusive; }

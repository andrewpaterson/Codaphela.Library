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
#include "InputDevices.h"
#include "NativeDetail.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeDetail::Init(void)
{
	miUniqueID = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeDetail::Kill(void)
{
	//Does nothing.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeDetail::SetUniqueID(int iUniqueID)
{
	miUniqueID = iUniqueID;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the generic device this is the OS's detail of, as pcDeviceDesc
// describes it and at rest, and takes its ID.
//
//////////////////////////////////////////////////////////////////////////
void CNativeDetail::CreateDevice(CInputDevices* pcDevices, CInputDeviceDesc* pcDeviceDesc)
{
	CInputDevice*	pcDevice;

	pcDevice = pcDevices->CreateDevice(pcDeviceDesc);
	pcDevice->GenerateRestState();
	SetUniqueID(pcDevice->GetDeviceID());
}


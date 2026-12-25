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
#include "BaseLib/Chars.h"
#include "BaseLib/GuidClass.h"
#include "WinDirectInput.h"
#define XINPUT_USE_9_1_0
#include <xinput.h>
#include "WinInput.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInputDetail::Init(GUID guidInstance, GUID guidProduct, char* szInstanceName,  char* szProductName, GUID guidFFDriver, WORD wUsagePage, WORD wUsage)
{
	CNativeDetail::Init();
	this->guidFFDriver = guidFFDriver;
	this->guidInstance = guidInstance;
	this->guidProduct = guidProduct;
	this->szInstanceName.Init(szInstanceName);
	this->szProductName.Init(szProductName);
	this->wUsage = wUsage;
	this->wUsagePage = wUsagePage;
	bXInput = false;
	lpDIDevice = NULL;

	szID.Init();
	AppendDescription(&szID);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInputDetail::Kill(void)
{
	szInstanceName.Kill();
	szProductName.Kill();
	szID.Kill();
	ReleaseDevice();
	CNativeDetail::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInputDetail::AppendDescription(CChars* sz)
{
	CGuidClass	cGuid;

	sz->Append("DirectInput Joystick:");

	sz->Append(" Name(");
	sz->Append(szProductName);
	sz->Append("), GUID(");
	cGuid.Init(guidProduct.Data1, guidProduct.Data2, guidProduct.Data3, guidProduct.Data4);
	cGuid.Append(sz);
	sz->Append("), UsagePage(");
	sz->Append(wUsagePage);
	sz->Append("), Usage(");
	sz->Append(wUsage);
	sz->Append(")");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInputDetail::ReleaseDevice(void)
{
	if (lpDIDevice != NULL)
	{
		lpDIDevice->Unacquire();
		lpDIDevice->Release();
		lpDIDevice = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInputDetail::Dump(void)
{
	CChars		sz;

	sz.Init();
	sz.Append("Joystick ");
	sz.Append(": ");
	sz.Append(szID);
	sz.AppendNewLine();
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::Init(CWinInput* pcWinInput)
{
	HRESULT		hRet;

	mpcWinInput = pcWinInput;
	hRet = DirectInput8Create(GetModuleHandle(NULL), DIRECTINPUT_VERSION, IID_IDirectInput8, (VOID**)&mpDInput, NULL);
	if (FAILED(hRet))
	{
		return;
	}

	masDIJoystickDetail.Init();
	ResetDetails();
	CreateDevices();

	DumpDetaills();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::Kill(void)
{
	masDIJoystickDetail.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int FAR PASCAL EnumGameControllerDevices(LPCDIDEVICEINSTANCE pcdiDeviceInstance, LPVOID pVoid)
{
	CDirectInput*	pcThis;

	pcThis = (CDirectInput*)pVoid;
	pcThis->AddDetails((DIDEVICEINSTANCE*)pcdiDeviceInstance);
	return DIENUM_CONTINUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::CreateDevices(void)
{
	size					i;
	CDirectInputDetail*		psJoystickDetail;
	size					uiNumElements;

	uiNumElements = masDIJoystickDetail.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psJoystickDetail = masDIJoystickDetail.Get(i);
		if (!IsXInputDevice(psJoystickDetail))
		{
			psJoystickDetail->bXInput = false;
			if (FAILED(mpDInput->CreateDevice(psJoystickDetail->guidInstance, &psJoystickDetail->lpDIDevice, NULL)))
			{
				psJoystickDetail->lpDIDevice = NULL;
				continue;
			}
			psJoystickDetail->lpDIDevice->SetDataFormat(&c_dfDIJoystick2);
			psJoystickDetail->lpDIDevice->SetCooperativeLevel(mpcWinInput->mhWnd, (mpcWinInput->mbExclusive ? DISCL_EXCLUSIVE : DISCL_NONEXCLUSIVE) | DISCL_FOREGROUND);
			psJoystickDetail->lpDIDevice->Acquire();
		}
		else
		{
			psJoystickDetail->bXInput = true;
			psJoystickDetail->lpDIDevice = NULL;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::ResetDetails(void)
{
	size					i;
	CDirectInputDetail*		pcDetail;
	size					uiNumElements;

	uiNumElements = masDIJoystickDetail.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcDetail = masDIJoystickDetail.Get(i);
		pcDetail->Kill();
	}
	masDIJoystickDetail.Kill();

	mpDInput->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumGameControllerDevices, this, DIEDFL_ALLDEVICES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::AddDetails(DIDEVICEINSTANCE* pcdiDeviceInstance)
{
	CDirectInputDetail*	psDetail;

	psDetail = masDIJoystickDetail.Add();

	psDetail->Init(pcdiDeviceInstance->guidInstance,
		pcdiDeviceInstance->guidProduct,
		pcdiDeviceInstance->tszInstanceName,
		pcdiDeviceInstance->tszProductName,
		pcdiDeviceInstance->guidFFDriver,
		pcdiDeviceInstance->wUsagePage,
		pcdiDeviceInstance->wUsage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::AddDevicesTo(CInputDevices* pcDevices)
{
	size					i;
	CDirectInputDetail*		pcDetail;
	CInputDeviceDesc*		pcDeviceDesc;
	CInputDevice*			pcInputDevice;
	DIDEVCAPS				diDevCaps;
	size					uiNumElements;

	uiNumElements = masDIJoystickDetail.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcDetail = masDIJoystickDetail.Get(i);
		if (pcDetail->lpDIDevice)
		{
			pcDeviceDesc = pcDevices->GetDescription(pcDetail->szID.Text());
			if (!pcDeviceDesc)
			{
				diDevCaps.dwSize = sizeof(DIDEVCAPS);
				pcDetail->lpDIDevice->GetCapabilities(&diDevCaps);
				pcDeviceDesc = AddStandardJoystick(pcDevices, diDevCaps.dwAxes, diDevCaps.dwButtons, diDevCaps.dwPOVs);
			}

			if (pcDeviceDesc)
			{
				pcInputDevice = pcDevices->CreateDevice(pcDeviceDesc);
				pcInputDevice->GenerateRestState();
				pcDetail->SetUniqueID(pcInputDevice->GetDeviceID());
			}
			else
			{
				CChars::Dump("Unknown device: ");
				pcDetail->Dump();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInputDeviceDesc* CDirectInput::AddStandardJoystick(CInputDevices* pcDevices, size iAxes, size iButtons, size iPOVs)
{
	CChars				szName;
	CInputDeviceDesc*	pcDesc;

	//There is one for 2 to 4 axes, and for each even number of buttons from 2 to 12.
	iAxes = (iAxes < 2) ? 2 : ((iAxes > 4) ? 4 : iAxes);
	iButtons += iButtons % 2;
	iButtons = (iButtons < 2) ? 2 : ((iButtons > 12) ? 12 : iButtons);

	szName.Init("DirectInput Joystick: Standard ");
	szName.Append((int)iAxes);
	szName.Append(" Axis ");
	szName.Append((int)iButtons);
	szName.Append((iPOVs >= 1) ? " Button 1 POV Joystick" : " Button Joystick");
	pcDesc = pcDevices->GetDescription(szName.Text());
	szName.Kill();
	return pcDesc;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::Update(CInputDevices* pcDevices, size uiSequence)
{
	size				i;
	CDirectInputDetail*	pcDetail;
	HRESULT				hr;
	DIJOYSTATE2			diJoyState2;
	CInputDevice*		pcDevice;
	size				uiNumElements;

	uiNumElements = masDIJoystickDetail.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcDetail = masDIJoystickDetail.Get(i);
		if ((pcDetail->lpDIDevice) && (pcDetail->miUniqueID != -1))
		{
			pcDevice = pcDevices->GetDevice(pcDetail->miUniqueID);

			// Poll the device to read the current state
			hr = pcDetail->lpDIDevice->Poll();
			if (FAILED(hr))
			{
				hr = pcDetail->lpDIDevice->Acquire();
				continue;
			}
			hr = pcDetail->lpDIDevice->GetDeviceState(sizeof(DIJOYSTATE2), &diJoyState2);
			if (FAILED(hr))
			{
				continue;
			}

			pcDevice->Process(&diJoyState2, (uint32)uiSequence);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectInput::DumpDetaills(void)
{
	size				i;
	CDirectInputDetail*	psDIJoystickDetail;
	size				uiNumElements;

	uiNumElements = masDIJoystickDetail.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psDIJoystickDetail = masDIJoystickDetail.Get(i);
		psDIJoystickDetail->Dump();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDirectInput::IsXInputDevice(CDirectInputDetail* psDetail)
{
	CRawInputDeviceDetail*	psRawDetail;

	psRawDetail = mpcWinInput->mcRaw.GetDetailForName(psDetail->szInstanceName.Text());
	if (psRawDetail)
	{
		if (psRawDetail->szAdditional.Contains("IG_"))
		{
			return true;
		}
	}
	return false;
}

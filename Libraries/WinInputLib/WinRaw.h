/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#ifndef __WIN_RAW_H__
#define __WIN_RAW_H__
#include <winreg.h>
#include <mmsystem.h>
#include "BaseLib/Define.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/GuidClass.h"
#include "InputLib/InputDevices.h"
#include "InputLib/InputDeviceValue.h"
#include "InputLib/NativeDetail.h"

#include "InputLib/KeyboardKeyList.h"


//Milliseconds: a WM_INPUT's time older than this is taken as now.
#define WIN_RAW_INPUT_MAX_AGE	5000


enum ERawDeviceType
{
	RDT_Mouse,
	RDT_Keyboard,
	RDT_General,
	RDT_Joystick,
};


struct SKeyboardID
{
	DWORD	dwType;
	DWORD	dwSubType;
	DWORD	dwKeyboardMode;
	DWORD	dwNumberOfFunctionKeys;
	DWORD	dwNumberOfIndicators;
	DWORD	dwNumberOfKeysTotal;
};


struct SMouseID
{
	DWORD	dwId;
	DWORD	dwNumberOfButtons;
	DWORD	dwSampleRate;
};


struct SGeneralID
{
	DWORD	dwVendorId;
	DWORD	dwProductId;
	DWORD	dwVersionNumber;
	USHORT	usUsagePage;
	USHORT	usUsage;
};


union URawID
{
	SKeyboardID	sKeyboardID;
	SMouseID	sMouseID;
	SGeneralID	sGeneralID;
};


class CRawInputDeviceDetail : public CNativeDetail
{
public:
	ERawDeviceType	eType;
	GUID			guid;
	HANDLE			hDevice;
	CChars			szRegistryKey;
	CChars			szFriendlyName;
	CChars			szID;
	CChars			szAdditional;  //This contains the IG_ for XBox gamepads.
	URawID			uID;  //In theory this should uniquely identify a device type so that a real description can be loaded.  Most are very generic though.

	void	Init(ERawDeviceType eType, CGuidClass* pcGuid, HANDLE hDevice, char* szRegistryKey, char* szFriendlyName, URawID* puID);
	void	Kill(void);
	void	AppendDescription(CChars* sz);
	void	Dump(void);
};


//Laid out as the 'WinRAW Mouse' format in WindowsFormats.xml, which follows RAWMOUSE.
struct SRawMouseEvent
{
	uint16		usFlags;
	uint16		usPadding;
	uint16		usButtonFlags;
	int16		sButtonData;  //The wheel's movement when usButtonFlags has RI_MOUSE_WHEEL.
	uint32		ulRawButtons;
	int32		lLastX;
	int32		lLastY;
	uint32		ulExtraInformation;
};


struct SRawKeyboardEvent
{
	uint16	usMakeCode;
	uint16	usFlags;
	uint16	usReserved;
	uint16	usVKey;
	uint32	uiMessage;
	uint32	uiExtraInformation;
};


struct SRawInputEvent
{
	ERawDeviceType	eType;
	HANDLE			hDevice;
	int64			iTick;  //When Windows had it (its WM_INPUT's GetMessageTime), on GetDebugTickCount's clock.
	union
	{
		SRawMouseEvent		sMouse;
		SRawKeyboardEvent	sKeyboard;
	} uEvent;
};


typedef CArrayTemplate<CRawInputDeviceDetail> CArrayRIDeviceDetail;
typedef CArrayTemplate<SRawInputEvent> CArrayRawInputEvent;


class CWinInput;
class CWinRawInput
{
public:
	CArrayRIDeviceDetail	masRIDeviceDetail;
	CWinInput*				mpcWinInput;
	CArrayRawInputEvent		masRawEvents;  //This needs to be thread safe.

	void					Init(CWinInput* pcWinInput);
	void					Kill(void);
	void					ResetDeviceDetails(void);
	void					AddDeviceDetails(void* pDevice);
	CRawInputDeviceDetail*	AddRawDeviceDetails(void* pDevice, char* szDeviceName, void* psRidInfo);
	void					UpdateJoystickDetails(void* pDevice, CRawInputDeviceDetail* psRIDeviceDetail, char* szDeviceName);
	void					DumpDetails(void);
	CRawInputDeviceDetail*	GetDetailForName(char* szName);
	CRawInputDeviceDetail*	GetDetailForHandle(ERawDeviceType eType, HANDLE hDevice);
	CInputDeviceDesc*		GetStandardMouseDesc(CInputDevices* pcDevices, size iNumButtons);
	CInputDeviceDesc*		GetStandardKeyboardDesc(CInputDevices* pcDevices);
	void					AddDevicesTo(CInputDevices* pcDevices);
	void					Update(CInputDevices* pcDevices, size uiSequence);
};


void WinRawInputEvent(CWinRawInput* pcWinRaw, void* pRawInput);
int64 WinRawInputTick(void);
void WinRawInputCallback(void* pvWinRaw, void* pvRawInput);


#endif // __WIN_RAW_H__


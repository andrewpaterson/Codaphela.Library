/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include <string.h>
#include "EvdevGamepad.h"


//XInput's button bits, the bit numbers WinInputLib's XInputStdGamepad.xml reads.
#define EVDEV_XINPUT_DPAD_UP		0
#define EVDEV_XINPUT_DPAD_DOWN		1
#define EVDEV_XINPUT_DPAD_LEFT		2
#define EVDEV_XINPUT_DPAD_RIGHT		3
#define EVDEV_XINPUT_START			4
#define EVDEV_XINPUT_BACK			5
#define EVDEV_XINPUT_LEFT_THUMB		6
#define EVDEV_XINPUT_RIGHT_THUMB	7
#define EVDEV_XINPUT_LEFT_SHOULDER	8
#define EVDEV_XINPUT_RIGHT_SHOULDER	9
#define EVDEV_XINPUT_A				12
#define EVDEV_XINPUT_B				13
#define EVDEV_XINPUT_X				14
#define EVDEV_XINPUT_Y				15


struct SEvdevButtonBit
{
	uint16	uiCode;
	uint16	uiBit;
};


static SEvdevButtonBit gasEvdevButtonBits[] =
{
	{ EVDEV_BTN_SOUTH,		EVDEV_XINPUT_A },
	{ EVDEV_BTN_EAST,		EVDEV_XINPUT_B },
	{ EVDEV_BTN_WEST,		EVDEV_XINPUT_X },
	{ EVDEV_BTN_NORTH,		EVDEV_XINPUT_Y },
	{ EVDEV_BTN_TL,			EVDEV_XINPUT_LEFT_SHOULDER },
	{ EVDEV_BTN_TR,			EVDEV_XINPUT_RIGHT_SHOULDER },
	{ EVDEV_BTN_SELECT,		EVDEV_XINPUT_BACK },
	{ EVDEV_BTN_START,		EVDEV_XINPUT_START },
	{ EVDEV_BTN_THUMBL,		EVDEV_XINPUT_LEFT_THUMB },
	{ EVDEV_BTN_THUMBR,		EVDEV_XINPUT_RIGHT_THUMB },
	{ EVDEV_BTN_DPAD_UP,	EVDEV_XINPUT_DPAD_UP },
	{ EVDEV_BTN_DPAD_DOWN,	EVDEV_XINPUT_DPAD_DOWN },
	{ EVDEV_BTN_DPAD_LEFT,	EVDEV_XINPUT_DPAD_LEFT },
	{ EVDEV_BTN_DPAD_RIGHT,	EVDEV_XINPUT_DPAD_RIGHT },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::Init(void)
{
	size	i;

	memset(&msState, 0, sizeof(SEvdevGamepadState));
	memset(&msPending, 0, sizeof(SEvdevGamepadState));
	for (i = 0; i < EVDEV_ABS_COUNT; i++)
	{
		masRanges[i].iMinimum = -32768;
		masRanges[i].iMaximum = 32767;
	}
	SetAxisRange(EVDEV_ABS_Z, 0, 255);
	SetAxisRange(EVDEV_ABS_RZ, 0, 255);
	SetAxisRange(EVDEV_ABS_HAT0X, -1, 1);
	SetAxisRange(EVDEV_ABS_HAT0Y, -1, 1);
	mbDropped = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The range the controller gives for axis uiCode (an ABS code).  One that
// isn't a range is ignored.
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::SetAxisRange(uint16 uiCode, int32 iMinimum, int32 iMaximum)
{
	if ((uiCode < EVDEV_ABS_COUNT) && (iMaximum > iMinimum))
	{
		masRanges[uiCode].iMinimum = iMinimum;
		masRanges[uiCode].iMaximum = iMaximum;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One event read from the controller.  The kernel sends a report's
// events then SYN_REPORT; true when a report ends with the state changed
// (GetState).  After SYN_DROPPED, events were lost: the report is ignored
// up to its end, and the state is as it was (the kernel's documentation
// asks for the device's state to be read again, which the next events
// put right for a stick or a button moved again).
//
//////////////////////////////////////////////////////////////////////////
bool CEvdevGamepad::Event(uint16 uiType, uint16 uiCode, int32 iValue)
{
	bool	bChanged;

	if (uiType == EVDEV_EV_SYN)
	{
		if (uiCode == EVDEV_SYN_DROPPED)
		{
			mbDropped = true;
			return false;
		}
		if (uiCode != EVDEV_SYN_REPORT)
		{
			return false;
		}
		if (mbDropped)
		{
			mbDropped = false;
			msPending = msState;
			return false;
		}
		bChanged = memcmp(&msPending, &msState, sizeof(SEvdevGamepadState)) != 0;
		msState = msPending;
		return bChanged;
	}

	if (mbDropped)
	{
		return false;
	}
	if (uiType == EVDEV_EV_KEY)
	{
		Button(uiCode, iValue != 0);  //A key's value is 2 as it repeats.
	}
	else if (uiType == EVDEV_EV_ABS)
	{
		Axis(uiCode, iValue);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SEvdevGamepadState* CEvdevGamepad::GetState(void) { return &msState; }


//////////////////////////////////////////////////////////////////////////
//
// A button the controller has but XInput hasn't (the mode button) is
// ignored.  The triggers as buttons are the triggers all the way.
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::Button(uint16 uiCode, bool bDown)
{
	size	i;

	if (uiCode == EVDEV_BTN_TL2)
	{
		msPending.bLeftTrigger = bDown ? 255 : 0;
		return;
	}
	if (uiCode == EVDEV_BTN_TR2)
	{
		msPending.bRightTrigger = bDown ? 255 : 0;
		return;
	}
	for (i = 0; i < sizeof(gasEvdevButtonBits) / sizeof(SEvdevButtonBit); i++)
	{
		if (gasEvdevButtonBits[i].uiCode == uiCode)
		{
			SetButton(gasEvdevButtonBits[i].uiBit, bDown);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::Axis(uint16 uiCode, int32 iValue)
{
	switch (uiCode)
	{
	case EVDEV_ABS_X:
		msPending.sThumbLX = Stick(uiCode, iValue);
		break;
	case EVDEV_ABS_Y:
		msPending.sThumbLY = Flip(Stick(uiCode, iValue));
		break;
	case EVDEV_ABS_RX:
		msPending.sThumbRX = Stick(uiCode, iValue);
		break;
	case EVDEV_ABS_RY:
		msPending.sThumbRY = Flip(Stick(uiCode, iValue));
		break;
	case EVDEV_ABS_Z:
		msPending.bLeftTrigger = Trigger(uiCode, iValue);
		break;
	case EVDEV_ABS_RZ:
		msPending.bRightTrigger = Trigger(uiCode, iValue);
		break;
	case EVDEV_ABS_HAT0X:
		SetButton(EVDEV_XINPUT_DPAD_LEFT, iValue < 0);
		SetButton(EVDEV_XINPUT_DPAD_RIGHT, iValue > 0);
		break;
	case EVDEV_ABS_HAT0Y:
		SetButton(EVDEV_XINPUT_DPAD_UP, iValue < 0);
		SetButton(EVDEV_XINPUT_DPAD_DOWN, iValue > 0);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvdevGamepad::SetButton(uint16 uiBit, bool bDown)
{
	if (bDown)
	{
		msPending.wButtons |= (uint16)(1 << uiBit);
	}
	else
	{
		msPending.wButtons &= (uint16)~(1 << uiBit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where iValue is in the axis's range, 0 at its minimum to iFull at its
// maximum.
//
//////////////////////////////////////////////////////////////////////////
int64 CEvdevGamepad::Scale(uint16 uiCode, int32 iValue, int64 iFull)
{
	int64	iMinimum;
	int64	iMaximum;

	iMinimum = masRanges[uiCode].iMinimum;
	iMaximum = masRanges[uiCode].iMaximum;
	if (iValue < iMinimum)
	{
		iValue = (int32)iMinimum;
	}
	if (iValue > iMaximum)
	{
		iValue = (int32)iMaximum;
	}
	return ((iValue - iMinimum) * iFull) / (iMaximum - iMinimum);
}


//////////////////////////////////////////////////////////////////////////
//
// iValue in the axis's range as XInput's stick, -32768 to 32767, its
// middle 0.
//
//////////////////////////////////////////////////////////////////////////
int16 CEvdevGamepad::Stick(uint16 uiCode, int32 iValue)
{
	return (int16)(-32768 + Scale(uiCode, iValue, 65535));
}


//////////////////////////////////////////////////////////////////////////
//
// A stick's down as XInput's up: all the way down (-32768) is all the
// way up (32767), the middle staying 0.
//
//////////////////////////////////////////////////////////////////////////
int16 CEvdevGamepad::Flip(int16 iValue)
{
	return (iValue == -32768) ? 32767 : (int16)-iValue;
}


//////////////////////////////////////////////////////////////////////////
//
// iValue in the axis's range as XInput's trigger, 0 to 255.
//
//////////////////////////////////////////////////////////////////////////
uint8 CEvdevGamepad::Trigger(uint16 uiCode, int32 iValue)
{
	return (uint8)Scale(uiCode, iValue, 255);
}

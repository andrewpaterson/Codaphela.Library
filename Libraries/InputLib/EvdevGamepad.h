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
#ifndef __EVDEV_GAMEPAD_H__
#define __EVDEV_GAMEPAD_H__
#include "BaseLib/PrimitiveTypes.h"


//The Linux kernel's input event codes a game controller gives (linux/input-event-codes.h), here so the translation
//builds and is tested on any platform.
#define EVDEV_EV_SYN			0x00
#define EVDEV_EV_KEY			0x01
#define EVDEV_EV_ABS			0x03
#define EVDEV_SYN_REPORT		0
#define EVDEV_SYN_DROPPED		3

#define EVDEV_BTN_SOUTH			0x130
#define EVDEV_BTN_EAST			0x131
#define EVDEV_BTN_NORTH			0x133
#define EVDEV_BTN_WEST			0x134
#define EVDEV_BTN_TL			0x136
#define EVDEV_BTN_TR			0x137
#define EVDEV_BTN_TL2			0x138
#define EVDEV_BTN_TR2			0x139
#define EVDEV_BTN_SELECT		0x13A
#define EVDEV_BTN_START			0x13B
#define EVDEV_BTN_THUMBL		0x13D
#define EVDEV_BTN_THUMBR		0x13E
#define EVDEV_BTN_DPAD_UP		0x220
#define EVDEV_BTN_DPAD_DOWN		0x221
#define EVDEV_BTN_DPAD_LEFT		0x222
#define EVDEV_BTN_DPAD_RIGHT	0x223

#define EVDEV_ABS_X				0x00
#define EVDEV_ABS_Y				0x01
#define EVDEV_ABS_Z				0x02
#define EVDEV_ABS_RX			0x03
#define EVDEV_ABS_RY			0x04
#define EVDEV_ABS_RZ			0x05
#define EVDEV_ABS_HAT0X			0x10
#define EVDEV_ABS_HAT0Y			0x11
#define EVDEV_ABS_COUNT			0x12	//The axes kept: up to the first hat's.


//A game controller's state laid out as XInput's XINPUT_GAMEPAD, which the 'XInput Gamepad' format in
//WinInputLib's WindowsFormats.xml reads, so a Linux controller is described by WinInputLib's standard gamepad
//(XInputStdGamepad.xml) as a Windows one is.  wButtons' bits are XInput's.
struct SEvdevGamepadState
{
	uint16	wButtons;
	uint8	bLeftTrigger;
	uint8	bRightTrigger;
	int16	sThumbLX;
	int16	sThumbLY;  //Up is positive, as XInput's; the kernel's Y axes are down.
	int16	sThumbRX;
	int16	sThumbRY;
};


//The range an axis gives (the kernel's input_absinfo minimum and maximum).
struct SEvdevAxisRange
{
	int32	iMinimum;
	int32	iMaximum;
};


//Turns a Linux game controller's evdev events (/dev/input/event*: a type, a code and a value each) into its state as
//XInput gives it.  The buttons are named by where they are, as the kernel's Documentation/input/gamepad.rst says: the
//south button is A, east B, west X and north Y.  The left stick is ABS_X and ABS_Y, the right ABS_RX and ABS_RY, the
//triggers ABS_Z and ABS_RZ (or the buttons TL2 and TR2 on a controller whose triggers are only buttons), and the
//direction pad the first hat or its own buttons.  An axis's range is the controller's (SetAxisRange, from the
//kernel's EVIOCGABS); until it's given, a stick's is XInput's and a trigger's 0 to 255.
class CEvdevGamepad
{
protected:
	SEvdevGamepadState	msState;  //As of the last report.
	SEvdevGamepadState	msPending;  //With the events since.
	SEvdevAxisRange		masRanges[EVDEV_ABS_COUNT];
	bool				mbDropped;  //Events were lost: the rest of the report is ignored.

public:
	void				Init(void);
	void				Kill(void);

	void				SetAxisRange(uint16 uiCode, int32 iMinimum, int32 iMaximum);
	bool				Event(uint16 uiType, uint16 uiCode, int32 iValue);
	SEvdevGamepadState*	GetState(void);

protected:
	void				Button(uint16 uiCode, bool bDown);
	void				Axis(uint16 uiCode, int32 iValue);
	void				SetButton(uint16 uiBit, bool bDown);
	int64				Scale(uint16 uiCode, int32 iValue, int64 iFull);
	int16				Stick(uint16 uiCode, int32 iValue);
	int16				Flip(int16 iValue);
	uint8				Trigger(uint16 uiCode, int32 iValue);
};


#endif // __EVDEV_GAMEPAD_H__

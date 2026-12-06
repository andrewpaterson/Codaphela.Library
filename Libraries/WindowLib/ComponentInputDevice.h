/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __COMPONENT_INPUT_DEVICE_H__
#define __COMPONENT_INPUT_DEVICE_H__
#include "WindowInputSource.h"
#include "ComponentInputCommand.h"
#include "ComponentInputPrintable.h"
#include "ComponentInputNumKey.h"
#include "ComponentInputKey.h"


#define COMPONENT_INPUT_PRESSED			0.5f	//A key or button's value at or above which it is pressed.
#define COMPONENT_INPUT_STICK_PRESSED	0.25f	//A game controller's: its sticks are pushed part way.


//What the sources of one input device mean to components.  Its sources are
//found by name through CComponentInput's CWindowInputSource.  Sources the
//device doesn't have are skipped so any keyboard or mouse can be used.  A
//game controller's sources mean nothing of their own: only what they're
//bound to ("Gamepad A", see CComponentInput::IsGamepadKeys).
class CComponentInput;
class CComponentInputDevice
{
protected:
	CComponentInput*					mpcComponentInput;
	CInputDevice*						mpcDevice;
	CArrayComponentInputPrintable		masPrintables;
	CArrayComponentInputCommand			masPressedCommands;
	CArrayComponentInputCommand			masReleasedCommands;
	CArrayComponentInputNumKey			masNumKeys;
	CArrayComponentInputKey				masKeys;
	CArrayChars							maszChords;  //The chords made with this keyboard's modifiers, by name.
	bool								mbMouse;
	bool								mbGamepad;

public:
	void						Init(CInputDevice* pcDevice, CComponentInput* pcComponentInput);
	void						Kill(void);

	void						InitKeyboard(void);
	void						InitMouse(void);
	void						InitGamepad(void);

	CComponentInputPrintable*	GetPrintable(CInputSourceDesc* pcSource);
	CComponentInputCommand*		GetPressedCommand(CInputSourceDesc* pcSource);
	CComponentInputCommand*		GetReleasedCommand(CInputSourceDesc* pcSource);
	CInputSourceDesc*			FindPressedSource(EComponentInputCommand eCommand);
	CComponentInputNumKey*		GetNumKeyRemap(CInputSourceDesc* pcSource);
	CComponentInputKey*			GetKey(CInputSourceDesc* pcSource);
	bool						IsKeyDown(EComponentInputKey eKey);
	bool						IsMouse(void) const;
	bool						IsGamepad(void) const;
	bool						IsKeyboard(void) const;
	float						GetPressedValue(void) const;
	CInputDevice*				GetDevice(void) const;

	CInputSourceDesc*			AddCommand(const char* szFriendlyName, EComponentInputCommand eCommand, bool bPressed = true);
	CInputSourceDesc*			SetCommand(const char* szFriendlyName, EComponentInputCommand eCommand);
	void						RemoveCommand(const char* szFriendlyName);
	void						RemoveCommands(EComponentInputCommand eCommand);
	void						AddChord(const char* szName);
	bool						HasChord(const char* szName);
	CInputSourceDesc*			AddPrintable(const char* szFriendlyName, char cNoShiftNoCaps, char cYesShiftNoCaps, char cNoShiftYesCaps, char cYesShiftYesCaps);
	CInputSourceDesc*			AddNumKeyRemap(const char* szFriendlyName, const char* szYesNumLockRemap, const char* szNoNumLockRemap);
	CInputSourceDesc*			AddKey(const char* szFriendlyName, EComponentInputKey eKey);

	CInputSourceDesc*			GetSource(const char* szFriendlyName);
};


//////////////////////////////////////////////////////////////////////////
//
// The meaning in pasMeanings of pcSource, NULL if it has none there.  M
// is any of the meanings, all of which have the source as mpcSource.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* FindComponentInputMeaning(CArrayTemplate<M>* pasMeanings, CInputSourceDesc* pcSource)
{
	size	i;
	M*		psMeaning;

	for (i = 0; i < pasMeanings->NumElements(); i++)
	{
		psMeaning = pasMeanings->Get(i);
		if (psMeaning->mpcSource == pcSource)
		{
			return psMeaning;
		}
	}
	return NULL;
}


typedef CArrayTemplate<CComponentInputDevice>	CArrayComponentInputDevice;


#endif // __COMPONENT_INPUT_DEVICE_H__


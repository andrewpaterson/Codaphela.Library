/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SNES_KEYS_H__
#define __SNES_KEYS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/PrimitiveTypes.h"
#include "SNESControllers.h"


#define SNES_KEYS_NONE		0		//The mapping that is a controller not plugged in.
#define SNES_KEYS_BUTTONS		12		//A mapping's keys: one for each of a controller's buttons.
#define SNES_KEYS_MAX			32		//Mappings, the one that is none among them.
#define SNES_KEYS_XML_TAG		"SNESMappings"
#define SNES_MAPPING_XML_TAG	"Mapping"
#define SNES_BUTTON_XML_TAG	"Button"


//One way of driving a SNES controller with the host's keys: its name, and the key (the input's names, as the PS/2
//keyboard takes them; empty for none) for each button, in the order the controller sends them (SNES_B first).
struct SSNESKeyMapping
{
	CChars	szName;
	CChars	aszKeys[SNES_KEYS_BUTTONS];

	void	Init(const char* szMappingName);
	void	Kill(void);
};


//The host's keys driving an emulated computer's two SNES controllers (CSNESControllers).
//
//The mappings are the emulator's, kept in a file of their own (Load, Save):
//	<SNESMappings>
//		<Mapping Name="Arrows">
//			<Button Name="B" Key="Z"/> ... one for each button with a key (GetButtonName's names).
//		</Mapping>
//	</SNESMappings>
//The first mapping, SNES_KEYS_NONE, is always a controller not plugged in, and isn't in the file.  Without the
//file there are the three the emulator starts with (Arrows, WASD and Numpad).  SetMapping adds or changes one.
//
//Each controller has one of the mappings, which Attach takes from the computer (by name: CSNESControllers::GetKeys)
//and SetController changes.  Key gives the computer a key going down or up: a key a controller's mapping has presses or lets
//go of that button (the emulator gives the keyboard it too).  Keys are given on the window's thread; the computer
//reads its buttons on its own (CEmulatorRunner).
class CSNESKeys
{
protected:
	CSNESControllers*		mpcControllers;
	SSNESKeyMapping			masMappings[SNES_KEYS_MAX];
	size					muiNumMappings;
	size					mauiControllers[SNES_CONTROLLERS];	//Each controller's mapping.
	uint16					mauiButtons[SNES_CONTROLLERS];

public:
	void		Init(void);
	void		Kill(void);

	bool		Load(const char* szFilename);
	bool		Save(const char* szFilename);

	void		Attach(CSNESControllers* pcControllers);
	bool		HasControllers(void) const;
	bool		Key(const char* szName, bool bDown);

	size		GetController(int iController) const;
	void		SetController(int iController, size uiMapping);

	size		NumMappings(void) const;
	const char*	GetName(size uiMapping);
	const char*	GetKey(size uiMapping, int iButton);
	size		FindMapping(const char* szName);
	size		SetMapping(const char* szName, const char* const* aszKeys);

	static const char*	GetButtonName(int iButton);
	static int			FindButton(const char* szName);

protected:
	void		Clear(void);
	void		AddDefaults(void);
	void		Release(int iController);
};


#endif // __SNES_KEYS_H__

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
#ifndef __SNES_KEY_FIELD_H__
#define __SNES_KEY_FIELD_H__
#include "WindowLib/TextField.h"


//A field that is the one key pressed in it, named as the input names it (as CSNESKeys takes
//it): any key, Shift, Control, Enter and Tab too, as a controller's button can be any of them.  It has it before it can
//mean anything else.  Backspace empties it (no key), and Escape goes on, to the dialog's Cancel.
class CSNESKeyField : public CTextField
{
CONSTRUCTABLE(CSNESKeyField);
DESTRUCTABLE(CSNESKeyField);
public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szKey);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	void	KeyDownAction(SComponentInputEvent* psEvent);
};


#endif // __SNES_KEY_FIELD_H__

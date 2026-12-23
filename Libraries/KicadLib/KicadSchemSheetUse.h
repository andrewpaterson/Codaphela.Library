/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela KicadLib

Codaphela KicadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela KicadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela KicadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __KICAD_SCHEM_SHEET_USE_H__
#define __KICAD_SCHEM_SHEET_USE_H__
#include "KicadSchemProperties.h"


class CKicadSchemSheet;


//One use of a schematic: as the root of a design, or as a sheet drawn on another schematic's use.  A schematic drawn as
//several sheets is one file, but each sheet's symbols have their own references, kept by the use's path (the uuids from
//the root down, "/36ae9fab-.../60d88903-...", see CKicadSchemSymbolInstance), and their own values where their fields
//ask for the sheet's: "${Name}" in a symbol's field is the sheet's field of that name, or else that of the sheet it's
//drawn in, up to the root, as KiCad has it.  CKicadSchemFile::UseSheet makes a file one use's.
//
//The sheet and the use it's drawn in aren't held: they outlive the use.
class CKicadSchemSheetUse
{
protected:
	CChars					mszPath;
	CKicadSchemSheet*		mpcSheet;  //NULL for a root.
	CKicadSchemSheetUse*	mpcDrawnIn;  //NULL for a root.

public:
	void		Init(const char* szRootUuid);
	void		Init(CKicadSchemSheetUse* pcDrawnIn, CKicadSchemSheet* pcSheet);
	void		Kill(void);

	const char*	GetPath(void) const;
	const char*	GetField(const char* szName);
	void		Expand(CKicadSchemProperties* pcProperties);

protected:
	bool		ExpandText(CChars* pszDest, CKicadSchemProperties* pcProperties, CKicadSchemProperty* pcProperty);
};


#endif // __KICAD_SCHEM_SHEET_USE_H__


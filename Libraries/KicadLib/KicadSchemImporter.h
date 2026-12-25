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
#ifndef __KICAD_SCHEM_IMPORTER_H__
#define __KICAD_SCHEM_IMPORTER_H__
#include "BaseLib/ErrorTypes.h"
#include "KicadSchemExpression.h"
#include "KicadSchemFile.h"


//Turns the expression tree of a .kicad_sch file into a CKicadSchemFile.  It reads the formats of KiCad 6 (version
//20211123) to KiCad 10 (20260306).  Expressions it doesn't need are skipped, so newer files mostly still import.
//
//A symbol library's tree, a .kicad_sym file's (kicad_symbol_lib ...), is turned into one too: its symbols are the
//file's library symbols, as a schematic's (lib_symbols ...) are, named without the library ("R", not "Device:R").
class CKicadSchemImporter
{
protected:
	CKicadSchemFile*	mpcFile;
	CChars				mszFileName;

public:
	void		Init(CKicadSchemFile* pcFile, char* szFileName);
	void		Kill(void);

	ETristate	Import(CKicadSchemExpression* pcRoot);

protected:
	ETristate	ImportHeader(CKicadSchemExpression* pcRoot);
	ETristate	ImportLibrary(CKicadSchemExpression* pcRoot);
	ETristate	ImportLibSymbols(CKicadSchemExpression* pcLibSymbols);
	ETristate	ImportLibSymbol(CKicadSchemExpression* pcExpression);
	ETristate	ImportLibSubSymbol(CKicadSchemExpression* pcExpression, CKicadSchemLibSymbol* pcLibSymbol);
	ETristate	ImportLibPin(CKicadSchemExpression* pcExpression, CKicadSchemLibSymbol* pcLibSymbol, int32 iUnit, int32 iBodyStyle);
	ETristate	ImportSymbol(CKicadSchemExpression* pcExpression);
	ETristate	ImportSymbolInstances(CKicadSchemExpression* pcInstances, CKicadSchemSymbol* pcSymbol);
	ETristate	ImportOldSymbolInstances(CKicadSchemExpression* pcSymbolInstances);
	ETristate	ImportProperties(CKicadSchemExpression* pcExpression, CKicadSchemProperties* pcProperties);
	ETristate	ImportWire(CKicadSchemExpression* pcExpression, bool bBus);
	ETristate	ImportJunction(CKicadSchemExpression* pcExpression);
	ETristate	ImportNoConnect(CKicadSchemExpression* pcExpression);
	ETristate	ImportBusEntry(CKicadSchemExpression* pcExpression);
	ETristate	ImportLabel(CKicadSchemExpression* pcExpression, EKicadSchemLabelType eType);
	ETristate	ImportSheet(CKicadSchemExpression* pcExpression);

	bool		GetAt(CKicadSchemExpression* pcExpression, SFloat64Vec2* psPosition, float64* pfAngle);
	bool		GetXY(CKicadSchemExpression* pcExpression, SFloat64Vec2* psPoint);
	bool		IsHidden(CKicadSchemExpression* pcExpression);
	bool		GetUnitAndBodyStyle(const char* szSubSymbolName, int32* piUnit, int32* piBodyStyle);

	ETristate	GetInstancePath(CKicadSchemExpression* pcPath, const char** pszPath, const char** pszReference);
	ETristate	GetTwoTexts(CKicadSchemExpression* pcChild, const char* szTag, const char** pszFirst, const char** pszSecond, const char* szError);
	ETristate	Error(CKicadSchemExpression* pcExpression, const char* szError);
};


#endif // __KICAD_SCHEM_IMPORTER_H__


/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GerberLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GERBER_PARSER_H__
#define __GERBER_PARSER_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/TextParser.h"
#include "BaseLib/CalculatorSymbols.h"
#include "GerberCommands.h"


//Design page: Docs/libraries/gerberlib/index.md
class CGerberParser
{
protected:
	CTextParser			mcParser;
	CChars				mszFilename;
	CGerberCommands*	mpcCommands;
	bool				mbSkipWhitespace;
	CCalculatorSymbols	mcSymbols;

	bool				mbFormatSpecified;
	uint16				muiXWholes;
	uint16				muiXDecimals;
	uint16				muiYWholes;
	uint16				muiYDecimals;

	bool				mbInRegion;

public:
	bool		Init(char* szText, lsize iTextLen, char* szFileName, CGerberCommands* pcCommands);
	void		Kill(void);

	ETristate	Parse(void);

protected:
	ETristate	ParseCommandG04(void);
	ETristate	ParseCommandMO(void);
	ETristate	ParseCommandFS(void);
	ETristate	ParseCommandAD(void);
	ETristate	ParseCommandAM(void);
	ETristate	ParseCommandDnn(void);
	ETristate	ParseCommandG74(void);
	ETristate	ParseCommandG75(void);
	ETristate	ParseCommandG01(void);
	ETristate	ParseCommandG02(void);
	ETristate	ParseCommandG03(void);
	ETristate	ParseCommandOperation(void);
	ETristate	ParseCommandLP(void);
	ETristate	ParseCommandLM(void);
	ETristate	ParseCommandLR(void);
	ETristate	ParseCommandLS(void);
	ETristate	ParseRegionStatement(void);
	ETristate	ParseABStatement(void);
	ETristate	ParseSRStatement(void);
	ETristate	ParseBlockStatement(void);
	ETristate	ParseBlockBody(const char* szClose, char* szNotClosedError);
	ETristate	ParseRegionContours(void);
	ETristate	ParseCommandTF(void);
	ETristate	ParseCommandTA(void);
	ETristate	ParseCommandTO(void);
	ETristate	ParseCommandTD(void);
	ETristate	ParseCommandM02(void);

	ETristate	ParseNamedCommand(const char* szCommand, size* puiLength);
	ETristate	ParseNumberCommand(const char* szCommand, CNumber* pcNumber);
	ETristate	ParseCommandAndCharacter(const char* szCommand, char cAfter);
	ETristate	ParseCommandEnd(void);
	ETristate	ParseLastNumber(CNumber* pcNumber);
	ETristate	ParseApertureDCode(uint32* puiDCode);
	ETristate	ParseRepeats(char cAxis, uint64* pulliRepeats);
	ETristate	ParseExpression(CGerberExpression* pcGerberExpression);
	ETristate	ParseExpressionAndCharacter(CGerberExpression* pcGerberExpression, char cAfter);
	ETristate	ParseAttributeArguments(CGerberCommandAttribute* pcCommandAttribute);
	ETristate	ParseCoordinate(char cAxis, uint16 uiWholes, uint16 uiDecimals, CNumber* pcCoordinate);
	ETristate	ParseCoordinates(char cXAxis, char cYAxis, CNumber* pcX, CNumber* pcY, bool* pbX, bool* pbY);

	ETristate	ParseApertureMacroPrimitive(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroVariableDefinition(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroComment(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroCircle(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroVectorLine(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroCenterLine(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroOutline(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroPolygon(CGerberCommandApertureMacro* pcApertureMacro);
	ETristate	ParseApertureMacroThermal(CGerberCommandApertureMacro* pcApertureMacro);

	ETristate	Error(char* szError);

	ETristate	GetCommentString(char* szString, size uiSize, size* piLength);
	ETristate	GetFieldString(char* szString, size uiSize, size* piLength);

	ETristate	GetNameString(char* szString, size uiSize, size* piLength);
	ETristate	GetNameLength(size* puiLength);
};


#define ReturnSyntanxError() return Error("Syntax Error, could not parse Command:")


#define ReturnOnFalseOrSyntaxErrorOnError(tResult) \
if (tResult == TRIFALSE) return TRIFALSE;\
if (tResult == TRIERROR) ReturnSyntanxError()

#define ReturnSyntaxErrorOnErrorOrFalse(tResult) \
if (tResult == TRIFALSE || tResult == TRIERROR) ReturnSyntanxError()

#define ReturnSyntaxErrorOnError(tResult) \
if (tResult == TRIERROR) ReturnSyntanxError()

#define ReturnNoMemoryOnNull(pv) \
if (pv == NULL) return Error("There is no memory for its text, could not parse Command:")


//The aperture macro arithmetic operators.  The symbols must outlive every expression parsed with them.
void InitGerberCalculatorSymbols(CCalculatorSymbols* pcSymbols);


#endif //  __GERBER_PARSER_H__


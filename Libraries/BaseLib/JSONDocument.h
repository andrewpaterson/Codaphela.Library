/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __JSON_DOCUMENT_H__
#define __JSON_DOCUMENT_H__
#include "ArrayTemplate.h"
#include "Chars.h"
#include "ErrorTypes.h"


//No value: a member or element that isn't there.
#define JSON_NONE	((size)-1)


enum EJSONType
{
	JT_Null,
	JT_False,
	JT_True,
	JT_Number,
	JT_String,
	JT_Array,
	JT_Object,
};


//One value of a CJSONDocument: what it is, and where its parts are.
struct SJSONNode
{
	EJSONType	eType;
	size		uiName;		//Offsets into the document's text, JSON_NONE for none.
	size		uiText;
	size		uiFirst;	//Values, JSON_NONE for none.
	size		uiLast;
	size		uiNext;
};


typedef CArrayTemplate<SJSONNode>	CArrayJSONNodes;


//Reads one JSON text (RFC 8259) and keeps its values for the caller to ask for.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CJSONDocument
{
protected:
	CArrayJSONNodes	masNodes;
	CChars			mszText;		//Names and texts, each ended with a '\0'.
	CChars			mszError;		//Why the last Parse failed.

	const char*		mszPos;			//While parsing.
	const char*		mszEnd;
	size			muiDepth;

public:
	void		Init(void);
	void		Kill(void);

	bool		Parse(const char* szText, size uiLength);
	bool		Parse(const char* szText);
	void		Clear(void);

	size		GetRoot(void) const;
	EJSONType	GetType(size uiNode);
	char*		GetName(size uiNode);
	char*		GetText(size uiNode);
	size		GetFirst(size uiNode);
	size		GetNext(size uiNode);
	size		NumChildren(size uiNode);
	size		GetMember(size uiObject, const char* szName);
	size		GetElement(size uiArray, size uiIndex);

	char*		GetString(size uiObject, const char* szName);
	bool		GetBool(size uiObject, const char* szName, bool bDefault);
	const char*	GetError(void) const;

protected:
	size		AddNode(EJSONType eType, size uiParent, size uiName);
	bool		AppendText(const char* szText, size uiLength);
	bool		ParseValue(size uiParent, size uiName);
	bool		ParseObject(size uiNode);
	bool		ParseArray(size uiNode);
	ETristate	ParseSeparator(char cEnd, const char* szError);
	bool		ParseString(size* puiText);
	bool		ParseEscape(void);
	bool		ParseUnicodeEscape(void);
	bool		ParseNumber(size uiParent, size uiName);
	bool		ParseLiteral(const char* szLiteral, EJSONType eType, size uiParent, size uiName);
	bool		ParseHex(uint32* puiValue);
	void		SkipWhitespace(void);
	bool		Error(const char* szMessage);
};


#endif // __JSON_DOCUMENT_H__


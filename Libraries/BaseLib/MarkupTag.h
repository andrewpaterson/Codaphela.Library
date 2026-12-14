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

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __MARKUP_TAG_H__
#define __MARKUP_TAG_H__
#include "ArrayTemplatePtr.h"
#include "Number.h"
#include "MarkupBase.h"
#include "ArrayNameIntAndPointer.h"


typedef CArrayTemplatePtr<CMarkupBase>	CArrayMarkupBase;


//Where a walk of a CMarkupTag's child tags (GetTag, then the next with the same iterator) has got to.
struct STagIterator
{
	size			iIndex;
	CMarkupTag*		mpcCurrent;
	bool			bNamed;
};


class CMarkupText;
class CMarkupNamedRef;
//An element of a parsed markup document (CXMLFile's, through CMarkup): its name, its attributes, and the tags
//and text inside it, found by name with GetTag and an STagIterator.
class CMarkupTag : public CMarkupBase
{
protected:
	CArrayMarkupBase			macBases;
	CArrayNameIntAndPointer		mcAttributes;
	CCharsImmutable				mszName;

public:
	void				Init(CMarkupTag* pcParent);
	void				Init(const char* szName, CMarkupTag* pcParent);
	void				Kill(void) override;
	bool				IsEmpty(void) const;
	bool				GetAttribute(const char* szAttribute, void** ppvData, uint* puiType = NULL);
	void*				GetAttribute(size uiIndex, uint* puiType, char** szName = NULL);
	char*				GetAttribute(const char* szAttribute);
	char*				GetStringAttribute(const char* szAttribute);
	bool				GetInt32Attribute(const char* szAttribute, int32* piValue);
	bool				GetInt64Attribute(const char* szAttribute, int64* piValue);
	bool				GetBoolAttribute(const char* szAttribute, bool* pbValue);
	bool				GetFloat32Attribute(const char* szAttribute, float32* pfValue);
	bool				GetFloat64Attribute(const char* szAttribute, float64* pfValue);
	size				GetNumAttributes(void) const;
	CMarkupTag*			GetTag(const char* szTagName, STagIterator* psIter = NULL);
	CMarkupTag*			GetTag(const char* szTagName, size iTagNumber);
	CMarkupTag*			GetNextTag(STagIterator* psIter);
	CMarkupTag*			GetTagFromIndex(const char* szTagName, STagIterator* psIter);
	CMarkupTag*			GetTagFromIndex(STagIterator* psIter);
	CMarkupTag*			GetTag(STagIterator* psIter = NULL);
	bool				Is(const char* szName);
	bool				GetText(CChars* psz, bool bFirstContiguous = true, bool bFirstTag = false);
	void				SetName(char* szName);
	const char*			GetName(void) const;
	CMarkupTag*			AppendTag(void);
	CMarkupTag*			AppendTag(const char* szName);
	CMarkupText*		AppendText(void);
	CMarkupText*		AppendText(char* szText);
	CMarkupNamedRef*	AppendNamedReference(char* szIdentifier);
	bool				AddStringAttribute(const char* szString);
	bool				AddStringAttribute(const char* szAttribute, const char* szString, bool bAllowDuplicates);
	bool				AddNumberAttribute(CNumber* pcNumber);
	bool				AddNumberAttribute(const char* szAttribute, CNumber* pcNumber, bool bAllowDuplicates);
	bool				AddBooleanAttribute(bool bValue);
	bool				AddBooleanAttribute(const char* szAttribute, bool bValue, bool bAllowDuplicates);
	bool				AddNullAttribute(void);
	bool				AddNullAttribute(const char* szAttribute, bool bAllowDuplicates);
	bool				ContainsOnlyText(void);
	bool				Swap(CMarkupBase* pcNew, CMarkupBase* pcOld);
	CMallocator*		GetMalloc(void) const;
	void				Print(CChars* psz) override;
	size				Print(CChars* psz, size iDepth, size iLine) override;
	void				Dump(void);

protected:
	void				PrintType(CChars* psz, char* szValue, uint uiType);
	char*				MallocString(const char* szSource);
};


#endif // __MARKUP_TAG_H__


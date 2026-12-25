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
#include "Logger.h"
#include "MarkupDoc.h"
#include "Markup.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::Init(CMarkup* pcMarkup)
{
	mpcRootTag = NULL;
	macRefs.Init();
	macSubstitutes.Init();
	mpcMarkup = pcMarkup;
	mbFixing = false;
	maszComments.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::Kill(void)
{
	CMarkupSubstitute*	pcSubstitute;
	size				i;

	if (mpcRootTag)
	{
		mpcRootTag->Kill();
		mpcRootTag = NULL;
	}

	//One that a document still to be killed refers to is killed with it.
	for (i = 0; i < macSubstitutes.NumElements(); i++)
	{
		pcSubstitute = *macSubstitutes.Get(i);
		pcSubstitute->RemoveAndKill();
	}

	maszComments.Kill();
	macSubstitutes.Kill();
	macRefs.Kill();
	mpcMarkup = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkupTag* CMarkupDoc::GetRootTag(void) const
{
	return mpcRootTag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkupTag* CMarkupDoc::SetRootTag(const char* szTagName)
{
	CMarkupTag* pcTag;

	if (mpcRootTag == NULL)
	{
		pcTag = mpcMarkup->AllocateTag(this);
		pcTag->Init(szTagName, NULL);
		mpcRootTag = pcTag;
		return pcTag;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkupTag* CMarkupDoc::AppendTag(CMarkupTag* pcCurrent, const char* szTagName, lsize iLine, lsize iColumn)
{
	if (!pcCurrent)
	{
		pcCurrent = SetRootTag(szTagName);
	}
	else
	{
		pcCurrent = pcCurrent->AppendTag(szTagName);
	}
	if (pcCurrent)
	{
		pcCurrent->SetLineAndColumn(iLine, iColumn);
	}
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMarkupDoc::Print(CChars* psz)
{
	return Print(psz, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMarkupDoc::Print(CChars* psz, size iDepth, size iLine)
{
	if (!mpcRootTag)
	{
		psz->Append(' ', (iDepth + 1)*2);
		psz->Append("No root element!\n");
		iLine++;
	}
	else
	{
		iLine = mpcRootTag->Print(psz, iDepth, iLine);
	}
	return iLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupDoc::Is(const char* szName)
{
	if (mpcRootTag)
	{
		if (mpcRootTag->Is(szName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::AddSubstitute(CMarkupSubstitute* pcSubstitute)
{
	macSubstitutes.Add(pcSubstitute);
	pcSubstitute->AddRef();
}


//////////////////////////////////////////////////////////////////////////
//
// The substitute this document declared by that name, else any of the
// markup's: a file may refer to what the file that includes it declared.
//
//////////////////////////////////////////////////////////////////////////
CMarkupSubstitute* CMarkupDoc::GetSubstitute(char* szName)
{
	CMarkupSubstitute*	pcSubstitute;
	size				i;

	for (i = 0; i < macSubstitutes.NumElements(); i++)
	{
		pcSubstitute = *macSubstitutes.Get(i);
		if (pcSubstitute->Is(szName))
		{
			return pcSubstitute;
		}
	}
	return mpcMarkup->GetSubstitute(szName);
}


//////////////////////////////////////////////////////////////////////////
// Those of the documents it refers to are joined too, each before it is
// referred to: one that refers back to a document being joined is refused, as
// the tree would never end.
//
//////////////////////////////////////////////////////////////////////////
bool CMarkupDoc::FixReferences(void)
{
	CMarkupReference*	pcRef;
	size				i;
	CMarkupNamedRef*	pcNamedRef;
	CMarkupSubstitute*	pcSubstitute;
	CMarkupRefDoc*		pcMarkupRefDoc;
	CMarkupRefText*		pcMarkupRefText;
	CMarkupReference*	pcReference;
	CMarkupDoc*			pcDoc;

	mbFixing = true;
	for (i = 0; i < macRefs.NumElements(); i++)
	{
		pcRef = (*(macRefs.Get(i)));
		if (pcRef->IsNamedRef())
		{
			pcNamedRef = (CMarkupNamedRef*)pcRef;
			pcSubstitute = GetSubstitute(pcNamedRef->mszName.Text());
			if (!pcSubstitute)
			{
				gcLogger.Error2(__METHOD__, " Entity [", pcNamedRef->mszName.Text(), "] isn't declared.", NULL);
				macRefs.RemoveRange(0, i);
				mbFixing = false;
				return false;
			}
			if (pcSubstitute->IsDoc())
			{
				pcDoc = ((CMarkupSubDoc*)pcSubstitute)->mpcDoc;
				if (pcDoc->mbFixing)
				{
					gcLogger.Error2(__METHOD__, " Entity [", pcNamedRef->mszName.Text(), "] refers to itself.", NULL);
				}
				if (pcDoc->mbFixing || !pcDoc->FixReferences())
				{
					macRefs.RemoveRange(0, i);
					mbFixing = false;
					return false;
				}
			}

			pcReference = NULL;
			if (pcSubstitute->IsText())
			{
				pcMarkupRefText = mpcMarkup->AllocateRefText(this);
				pcMarkupRefText->Init((CMarkupSubText*)pcSubstitute, pcNamedRef->mpcParent);
				pcReference = pcMarkupRefText;
			}
			else if (pcSubstitute->IsDoc())
			{
				pcMarkupRefDoc = mpcMarkup->AllocateRefDoc(this);
				pcMarkupRefDoc->Init((CMarkupSubDoc*)pcSubstitute, pcNamedRef->mpcParent);
				pcReference = pcMarkupRefDoc;
			}

			if (pcReference)
			{
				pcNamedRef->mpcParent->Swap(pcReference, pcNamedRef);
				pcNamedRef->Kill();
				mpcMarkup->Deallocated(pcNamedRef);
			}
		}
	}

	//All of them are joined, and freed.
	macRefs.ReInit();
	mbFixing = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::AddReference(CMarkupReference* pcRef)
{
	macRefs.Add(pcRef);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CMarkup* CMarkupDoc::GetMarkup(void) const
{
	return mpcMarkup;
}


//////////////////////////////////////////////////////////////////////////
//
// uiLength characters of szText, the text between a comment's <!-- and
// -->.
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::AddComment(const char* szText, lsize uiLength)
{
	maszComments.Add(szText, 0, (size)uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMarkupDoc::NumComments(void) const
{
	return maszComments.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CMarkupDoc::GetComment(size uiIndex)
{
	return maszComments.GetText(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMarkupDoc::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.Dump();
	sz.Kill();
}


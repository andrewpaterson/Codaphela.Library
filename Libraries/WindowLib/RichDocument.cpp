/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "RichDocument.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::Init(ERichBlockKind eKind, int32 iFirstLine, int32 iLastLine)
{
	this->eKind = eKind;
	iLevel = 0;
	this->iFirstLine = iFirstLine;
	this->iLastLine = iLastLine;
	bHeader = false;
	bOpen = false;
	eDirection = GD_TopToBottom;
	pcDiagram = NULL;
	szText.Init();
	szTitle.Init();
	szKind.Init();
	asRuns.Init();
	asColours.Init();
	asNodes.Init();
	asEdges.Init();
	apcChildren.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::Kill(void)
{
	size		i;
	CRichBlock*	pcChild;
	SRichNode*	psNode;

	for (i = 0; i < apcChildren.NumElements(); i++)
	{
		pcChild = *apcChildren.Get(i);
		SafeKill(pcChild);
	}
	apcChildren.Kill();
	for (i = 0; i < asNodes.NumElements(); i++)
	{
		psNode = asNodes.Get(i);
		psNode->szId.Kill();
		psNode->szLabel.Kill();
	}
	asNodes.Kill();
	asEdges.Kill();
	SafeKill(pcDiagram);
	asColours.Kill();
	asRuns.Kill();
	szKind.Kill();
	szTitle.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A child of eKind added after the others.
//
//////////////////////////////////////////////////////////////////////////
CRichBlock* CRichBlock::AddChild(ERichBlockKind eKind, int32 iFirstLine, int32 iLastLine)
{
	CRichBlock*	pcChild;

	pcChild = NewMalloc<CRichBlock>();
	pcChild->Init(eKind, iFirstLine, iLastLine);
	apcChildren.Add(pcChild);
	return pcChild;
}


size CRichBlock::NumChildren(void) const { return apcChildren.NumElements(); }
CRichBlock* CRichBlock::GetChild(size uiIndex) { return *apcChildren.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// uiLength bytes of szText appended to the block's text in uiStyle, as a
// link to iLink (-1 for none).  A run joins the one before it if they are
// alike.
//
//////////////////////////////////////////////////////////////////////////
SRichRun* CRichBlock::AddText(const char* szText, size uiLength, uint8 uiStyle, int32 iLink)
{
	SRichRun*	psRun;
	SRichRun*	psLast;

	if (uiLength == 0)
	{
		return NULL;
	}
	psLast = (asRuns.NumElements() > 0) ? asRuns.Tail() : NULL;
	if ((psLast != NULL) && (psLast->uiStyle == uiStyle) && (psLast->iLink == iLink) && !psLast->bColour && (iLink == -1))
	{
		this->szText.Append(szText, uiLength);
		psLast->uiLength += uiLength;
		return psLast;
	}

	psRun = asRuns.Add();
	psRun->uiStart = this->szText.Length();
	psRun->uiLength = uiLength;
	psRun->uiStyle = uiStyle;
	psRun->iLink = iLink;
	psRun->bColour = false;
	psRun->sColour = 0;
	this->szText.Append(szText, uiLength);
	return psRun;
}


//////////////////////////////////////////////////////////////////////////
//
// A run of its own whatever is before it, as AddText's may be the last
// one made longer, and that one keeps its colour.
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::AddColouredText(const char* szText, size uiLength, uint8 uiStyle, ARGB32 sColour)
{
	SRichRun*	psRun;

	if (uiLength > 0)
	{
		psRun = asRuns.Add();
		psRun->uiStart = this->szText.Length();
		psRun->uiLength = uiLength;
		psRun->uiStyle = uiStyle;
		psRun->iLink = -1;
		psRun->bColour = true;
		psRun->sColour = sColour;
		this->szText.Append(szText, uiLength);
	}
}


SRichRun* CRichBlock::AddText(const char* szText, uint8 uiStyle, int32 iLink) { return AddText(szText, strlen(szText), uiStyle, iLink); }
size CRichBlock::NumRuns(void) const { return asRuns.NumElements(); }
SRichRun* CRichBlock::GetRun(size uiIndex) { return asRuns.Get(uiIndex); }
bool CRichBlock::HasText(void) const { return szText.Length() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// A code block's colour over uiLength bytes of its text from uiStart.
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::AddColour(size uiStart, size uiLength, ARGB32 sColour)
{
	SRichColour*	psColour;

	psColour = asColours.Add();
	psColour->uiStart = uiStart;
	psColour->uiLength = uiLength;
	psColour->sColour = sColour;
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram's node, its index.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichBlock::AddNode(const char* szId, const char* szLabel)
{
	SRichNode*	psNode;

	psNode = asNodes.Add();
	psNode->szId.Init(szId);
	psNode->szLabel.Init(szLabel);
	return (int32)asNodes.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the node szId, -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichBlock::FindNode(const char* szId)
{
	size	i;

	for (i = 0; i < asNodes.NumElements(); i++)
	{
		if (asNodes.Get(i)->szId.Equals(szId))
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::AddEdge(int32 iFrom, int32 iTo)
{
	SRichEdge*	psEdge;

	psEdge = asEdges.Add();
	psEdge->iFrom = iFrom;
	psEdge->iTo = iTo;
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram's model for its maker to fill: the block holds it.  A block
// with one is the same as another with one if their sources (szText) are.
//
//////////////////////////////////////////////////////////////////////////
CDiagram* CRichBlock::AddDiagram(void)
{
	SafeKill(pcDiagram);
	pcDiagram = NewMalloc<CDiagram>();
	pcDiagram->Init();
	return pcDiagram;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the blocks show the same: their kinds, text, runs, colours,
// diagrams and children, whatever their source lines and whether a
// collapsible is open: the reader opens and closes those.
//
//////////////////////////////////////////////////////////////////////////
bool CRichBlock::Equals(CRichBlock* pcOther)
{
	size			i;
	SRichRun*		psRun;
	SRichRun*		psOtherRun;
	SRichColour*	psColour;
	SRichColour*	psOtherColour;

	if ((eKind != pcOther->eKind) || (iLevel != pcOther->iLevel) || (bHeader != pcOther->bHeader) || (eDirection != pcOther->eDirection))
	{
		return false;
	}
	if (!szText.Equals(&pcOther->szText) || !szTitle.Equals(&pcOther->szTitle) || !szKind.Equals(&pcOther->szKind))
	{
		return false;
	}
	if ((asRuns.NumElements() != pcOther->asRuns.NumElements()) || (asColours.NumElements() != pcOther->asColours.NumElements()) ||
		(asNodes.NumElements() != pcOther->asNodes.NumElements()) || (asEdges.NumElements() != pcOther->asEdges.NumElements()) ||
		((pcDiagram == NULL) != (pcOther->pcDiagram == NULL)) ||
		(apcChildren.NumElements() != pcOther->apcChildren.NumElements()))
	{
		return false;
	}
	for (i = 0; i < asRuns.NumElements(); i++)
	{
		psRun = asRuns.Get(i);
		psOtherRun = pcOther->asRuns.Get(i);
		if ((psRun->uiStart != psOtherRun->uiStart) || (psRun->uiLength != psOtherRun->uiLength) || (psRun->uiStyle != psOtherRun->uiStyle) ||
			(psRun->iLink != psOtherRun->iLink) || (psRun->bColour != psOtherRun->bColour) || (psRun->sColour != psOtherRun->sColour))
		{
			return false;
		}
	}
	for (i = 0; i < asColours.NumElements(); i++)
	{
		psColour = asColours.Get(i);
		psOtherColour = pcOther->asColours.Get(i);
		if ((psColour->uiStart != psOtherColour->uiStart) || (psColour->uiLength != psOtherColour->uiLength) || (psColour->sColour != psOtherColour->sColour))
		{
			return false;
		}
	}
	for (i = 0; i < asNodes.NumElements(); i++)
	{
		if (!asNodes.Get(i)->szLabel.Equals(&pcOther->asNodes.Get(i)->szLabel))
		{
			return false;
		}
	}
	for (i = 0; i < asEdges.NumElements(); i++)
	{
		if ((asEdges.Get(i)->iFrom != pcOther->asEdges.Get(i)->iFrom) || (asEdges.Get(i)->iTo != pcOther->asEdges.Get(i)->iTo))
		{
			return false;
		}
	}
	for (i = 0; i < apcChildren.NumElements(); i++)
	{
		if (!GetChild(i)->Equals(pcOther->GetChild(i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The block and its children as text, one line each, for tests: its
// kind, lines and text.
//
//////////////////////////////////////////////////////////////////////////
void CRichBlock::Print(CChars* pszDest, int iDepth)
{
	size		i;
	SRichRun*	psRun;

	pszDest->Append(' ', iDepth * 2);
	pszDest->Append(RichBlockKindToString(eKind));
	pszDest->Append(" ");
	pszDest->Append(iFirstLine);
	pszDest->Append("-");
	pszDest->Append(iLastLine);
	if (iLevel != 0)
	{
		pszDest->Append(" level ");
		pszDest->Append(iLevel);
	}
	if (bHeader)
	{
		pszDest->Append(" header");
	}
	if (!szTitle.Empty())
	{
		pszDest->Append(" [");
		pszDest->Append(&szTitle);
		pszDest->Append("]");
	}
	for (i = 0; i < asRuns.NumElements(); i++)
	{
		psRun = asRuns.Get(i);
		pszDest->Append(" \"");
		pszDest->Append(szText.Text() + psRun->uiStart, (int)psRun->uiLength);
		pszDest->Append("\"");
		if (psRun->uiStyle & RRS_Bold) pszDest->Append("b");
		if (psRun->uiStyle & RRS_Italic) pszDest->Append("i");
		if (psRun->uiStyle & RRS_Code) pszDest->Append("c");
		if (psRun->uiStyle & RRS_Superscript) pszDest->Append("s");
		if (psRun->iLink >= 0)
		{
			pszDest->Append("@");
			pszDest->Append(psRun->iLink);
		}
	}
	if ((asRuns.NumElements() == 0) && (szText.Length() > 0))
	{
		pszDest->Append(" \"");
		pszDest->Append(&szText);
		pszDest->Append("\"");
	}
	pszDest->AppendNewLine();
	for (i = 0; i < apcChildren.NumElements(); i++)
	{
		GetChild(i)->Print(pszDest, iDepth + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDocument::Init(void)
{
	mcRoot.Init(RBK_Document, -1, -1);
	maszLinks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDocument::Kill(void)
{
	maszLinks.Kill();
	mcRoot.Kill();
}


CRichBlock* CRichDocument::GetRoot(void) { return &mcRoot; }
size CRichDocument::NumLinks(void) const { return maszLinks.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// A link's target, its index for a run.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichDocument::AddLink(const char* szTarget)
{
	maszLinks.Add(szTarget);
	return (int32)maszLinks.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for one there isn't.
//
//////////////////////////////////////////////////////////////////////////
const char* CRichDocument::GetLink(int32 iLink)
{
	if ((iLink < 0) || ((size)iLink >= maszLinks.NumElements()))
	{
		return NULL;
	}
	return maszLinks.GetText(iLink);
}


//////////////////////////////////////////////////////////////////////////
//
// The same blocks, as CRichBlock::Equals, and its links go to the same
// targets.
//
//////////////////////////////////////////////////////////////////////////
bool CRichDocument::Equals(CRichDocument* pcOther)
{
	int32	i;

	if ((NumLinks() != pcOther->NumLinks()) || !mcRoot.Equals(pcOther->GetRoot()))
	{
		return false;
	}
	for (i = 0; i < (int32)NumLinks(); i++)
	{
		if (StringCompare(GetLink(i), pcOther->GetLink(i)) != 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichDocument::Print(CChars* pszDest)
{
	size	i;

	for (i = 0; i < mcRoot.NumChildren(); i++)
	{
		mcRoot.GetChild(i)->Print(pszDest, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* RichBlockKindToString(ERichBlockKind eKind)
{
	switch (eKind)
	{
	case RBK_Document:		return "Document";
	case RBK_Paragraph:		return "Paragraph";
	case RBK_Heading:		return "Heading";
	case RBK_List:			return "List";
	case RBK_ListItem:		return "Item";
	case RBK_Table:			return "Table";
	case RBK_TableRow:		return "Row";
	case RBK_TableCell:		return "Cell";
	case RBK_Code:			return "Code";
	case RBK_Quote:			return "Quote";
	case RBK_Box:			return "Box";
	case RBK_Collapsible:	return "Collapsible";
	case RBK_Image:			return "Image";
	case RBK_Rule:			return "Rule";
	case RBK_Diagram:		return "Diagram";
	default:				return "Unknown";
	}
}


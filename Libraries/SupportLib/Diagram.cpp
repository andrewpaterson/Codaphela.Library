/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "Diagram.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramText::Init(const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, int32 iDetail, const char* szSymbol)
{
	this->szText.Init(szText ? szText : "");
	this->szSymbol.Init(szSymbol ? szSymbol : "");
	uiFont = (uint8)eFont;
	uiKind = (uint8)eKind;
	this->iDetail = iDetail;
	iWidth = 0;
	iTop = 0;
	iHeight = 0;
	bUnderline = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramText::Kill(void)
{
	szSymbol.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramBox::Init(const char* szSymbol, EDiagramBoxStyle eStyle)
{
	this->szSymbol.Init(szSymbol ? szSymbol : "");
	szLink.Init();
	asTexts.Init();
	uiStyle = (uint8)eStyle;
	uiBorder = DBB_Solid;
	uiRing = 0;
	iDetail = 0;
	iTypeWidth = 0;
	iFolded = 0;
	fImportance = 0.0f;
	sPosition = SInt32Vec2(0, 0);
	sSize = SInt32Vec2(0, 0);
	bPlaced = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramBox::Kill(void)
{
	size	i;

	for (i = 0; i < asTexts.NumElements(); i++)
	{
		asTexts.Get(i)->Kill();
	}
	asTexts.Kill();
	szLink.Kill();
	szSymbol.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the point is in the box, its edges included.
//
//////////////////////////////////////////////////////////////////////////
bool SDiagramBox::Contains(SInt32Vec2* psPoint)
{
	return (psPoint->x >= sPosition.x) && (psPoint->x <= sPosition.x + sSize.x) &&
		   (psPoint->y >= sPosition.y) && (psPoint->y <= sPosition.y + sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramLine::Init(size uiFrom, size uiTo, EDiagramLineStyle eStyle, EDiagramArrow eHead, EDiagramArrow eTail, const char* szLabel)
{
	this->uiFrom = uiFrom;
	this->uiTo = uiTo;
	uiStyle = (uint8)eStyle;
	uiHead = (uint8)eHead;
	uiTail = (uint8)eTail;
	this->szLabel.Init(szLabel ? szLabel : "");
	uiLabelFont = DF_Text;
	bLabelPlaced = false;
	sLabel = SInt32Vec2(0, 0);
	sLabelSize = SInt32Vec2(0, 0);
	asPoints.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramLine::Kill(void)
{
	asPoints.Kill();
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the point is within iDistance of one of the line's segments.
//
//////////////////////////////////////////////////////////////////////////
bool SDiagramLine::IsNear(SInt32Vec2* psPoint, int32 iDistance)
{
	SInt32Vec2*	psStart;
	SInt32Vec2*	psEnd;
	float64		fDx;
	float64		fDy;
	float64		fLength;
	float64		fAlong;
	float64		fX;
	float64		fY;
	size		i;

	for (i = 1; i < asPoints.NumElements(); i++)
	{
		psStart = asPoints.Get(i - 1);
		psEnd = asPoints.Get(i);
		fDx = (float64)(psEnd->x - psStart->x);
		fDy = (float64)(psEnd->y - psStart->y);
		fLength = fDx * fDx + fDy * fDy;
		fAlong = (fLength > 0) ? (((psPoint->x - psStart->x) * fDx + (psPoint->y - psStart->y) * fDy) / fLength) : 0;
		fAlong = (fAlong < 0) ? 0 : ((fAlong > 1) ? 1 : fAlong);
		fX = psStart->x + fAlong * fDx - psPoint->x;
		fY = psStart->y + fAlong * fDy - psPoint->y;
		if (fX * fX + fY * fY <= (float64)iDistance * iDistance)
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
void SDiagramKey::Init(EDiagramLineStyle eStyle, EDiagramArrow eHead, const char* szText)
{
	uiStyle = (uint8)eStyle;
	uiHead = (uint8)eHead;
	this->szText.Init(szText ? szText : "");
}


void SDiagramKey::Kill(void) { szText.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::Init(void)
{
	masBoxes.Init();
	masLines.Init();
	masKeys.Init();
	msKeyPosition = SInt32Vec2(0, 0);
	msKeySize = SInt32Vec2(0, 0);
	mbKeyPlaced = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::Kill(void)
{
	size	i;

	for (i = 0; i < masKeys.NumElements(); i++)
	{
		masKeys.Get(i)->Kill();
	}
	masKeys.Kill();
	for (i = 0; i < masLines.NumElements(); i++)
	{
		masLines.Get(i)->Kill();
	}
	masLines.Kill();
	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		masBoxes.Get(i)->Kill();
	}
	masBoxes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box standing for the symbol (a class's key, a flowchart node's id):
// its place in the boxes.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::AddBox(const char* szSymbol, EDiagramBoxStyle eStyle)
{
	masBoxes.Add()->Init(szSymbol, eStyle);
	return masBoxes.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A line of text in the box, shown at iDetail and more; szSymbol is the
// member it shows, if it shows one.
//
//////////////////////////////////////////////////////////////////////////
SDiagramText* CDiagram::AddText(size uiBox, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, int32 iDetail, const char* szSymbol)
{
	SDiagramText*	psText;

	psText = masBoxes.Get(uiBox)->asTexts.Add();
	psText->Init(szText, eFont, eKind, iDetail, szSymbol);
	return psText;
}


//////////////////////////////////////////////////////////////////////////
//
// A line from one box to another: its place in the lines.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::AddLine(size uiFrom, size uiTo, EDiagramLineStyle eStyle, EDiagramArrow eHead, EDiagramArrow eTail, const char* szLabel)
{
	masLines.Add()->Init(uiFrom, uiTo, eStyle, eHead, eTail, szLabel);
	return masLines.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A folded group: a box standing for iBoxes boxes not drawn, its text a
// note such as "+12 more".  It has no symbol.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::AddFolded(int32 iBoxes, const char* szText)
{
	size	uiBox;

	uiBox = AddBox(NULL, DBS_Folded);
	masBoxes.Get(uiBox)->iFolded = iBoxes;
	AddText(uiBox, szText, DF_Text, DTK_Note);
	return uiBox;
}


//////////////////////////////////////////////////////////////////////////
//
// The source's boxes, their texts, its lines and its key added to this
// one (an empty one, Init'ed, to make a copy), as they are: placed or
// not.
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::Copy(CDiagram* pcSource)
{
	SDiagramBox*	psBox;
	SDiagramBox*	psCopy;
	SDiagramText*	psText;
	SDiagramText*	psTextCopy;
	SDiagramLine*	psLine;
	SDiagramLine*	psLineCopy;
	SDiagramKey*	psKey;
	size			uiFirst;
	size			uiBox;
	size			i;
	size			j;

	uiFirst = masBoxes.NumElements();
	for (i = 0; i < pcSource->NumBoxes(); i++)
	{
		psBox = pcSource->GetBox(i);
		uiBox = AddBox(psBox->szSymbol.Text(), (EDiagramBoxStyle)psBox->uiStyle);
		for (j = 0; j < psBox->asTexts.NumElements(); j++)
		{
			psText = psBox->asTexts.Get(j);
			psTextCopy = AddText(uiBox, psText->szText.Text(), (EDiagramFont)psText->uiFont, (EDiagramTextKind)psText->uiKind, psText->iDetail, psText->szSymbol.Text());
			psTextCopy->iWidth = psText->iWidth;
			psTextCopy->iTop = psText->iTop;
			psTextCopy->iHeight = psText->iHeight;
			psTextCopy->bUnderline = psText->bUnderline;
		}
		psCopy = GetBox(uiBox);
		psCopy->uiBorder = psBox->uiBorder;
		psCopy->uiRing = psBox->uiRing;
		psCopy->iDetail = psBox->iDetail;
		psCopy->iTypeWidth = psBox->iTypeWidth;
		psCopy->iFolded = psBox->iFolded;
		psCopy->fImportance = psBox->fImportance;
		psCopy->sPosition = psBox->sPosition;
		psCopy->sSize = psBox->sSize;
		psCopy->bPlaced = psBox->bPlaced;
		psCopy->szLink.Set(psBox->szLink);
	}
	for (i = 0; i < pcSource->NumLines(); i++)
	{
		psLine = pcSource->GetLine(i);
		psLineCopy = GetLine(AddLine(uiFirst + psLine->uiFrom, uiFirst + psLine->uiTo, (EDiagramLineStyle)psLine->uiStyle, (EDiagramArrow)psLine->uiHead, (EDiagramArrow)psLine->uiTail, psLine->szLabel.Text()));
		psLineCopy->uiLabelFont = psLine->uiLabelFont;
		psLineCopy->bLabelPlaced = psLine->bLabelPlaced;
		psLineCopy->sLabel = psLine->sLabel;
		psLineCopy->sLabelSize = psLine->sLabelSize;
		for (j = 0; j < psLine->asPoints.NumElements(); j++)
		{
			*psLineCopy->asPoints.Add() = *psLine->asPoints.Get(j);
		}
	}
	for (i = 0; i < pcSource->NumKeys(); i++)
	{
		psKey = pcSource->GetKey(i);
		AddKey((EDiagramLineStyle)psKey->uiStyle, (EDiagramArrow)psKey->uiHead, psKey->szText.Text());
	}
	if (pcSource->IsKeyPlaced())
	{
		PlaceKey(pcSource->GetKeyPosition(), pcSource->GetKeySize());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class diagram's class: its annotation (interface, abstract), if it
// has one, small between guillemets; then its name in the code font,
// bold, italic too if it is abstract.  Its members follow (AddMember).
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::AddClassBox(const char* szSymbol, const char* szName, const char* szAnnotation, bool bAbstract, EDiagramBoxStyle eStyle)
{
	CChars	szText;
	size	uiBox;

	uiBox = AddBox(szSymbol, eStyle);
	if (!StrEmpty(szAnnotation))
	{
		szText.Init("\xC2\xAB");
		szText.Append(szAnnotation)->Append("\xC2\xBB");
		AddText(uiBox, szText.Text(), DF_CodeSmall, DTK_Note);
		szText.Kill();
	}
	AddText(uiBox, szName, bAbstract ? DF_CodeBoldItalic : DF_CodeBold, DTK_Title);
	return uiBox;
}


//////////////////////////////////////////////////////////////////////////
//
// A field or a method of a class's box, as written, in the code font,
// italic if it is abstract: a method has brackets, as Mermaid tells them
// apart.  A rule goes above the box's first member and between its
// fields and its methods, so its fields go first.
//
//////////////////////////////////////////////////////////////////////////
SDiagramText* CDiagram::AddMember(size uiBox, const char* szText, bool bAbstract, const char* szSymbol)
{
	SDiagramBox*	psBox;
	SDiagramText*	psLast;
	size			uiTexts;

	psBox = GetBox(uiBox);
	uiTexts = psBox->asTexts.NumElements();
	psLast = (uiTexts > 0) ? psBox->asTexts.Get(uiTexts - 1) : NULL;
	if ((psLast == NULL) || (psLast->uiKind != DTK_Member) || ((strchr(szText, '(') != NULL) && !psLast->szText.Contains("(")))
	{
		AddText(uiBox, "", DF_Code, DTK_Separator);
	}
	return AddText(uiBox, szText, bAbstract ? DF_CodeItalic : DF_Code, DTK_Member, 0, szSymbol);
}


//////////////////////////////////////////////////////////////////////////
//
// A flowchart's node: a box of its label's lines, split at line feeds,
// each a label in the text font.  The website's pages and the IDE's
// preview make their flowcharts' boxes with it.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::AddLabelBox(const char* szSymbol, const char* szLabel)
{
	CChars			szText;
	CArrayChars		aszLines;
	size			uiBox;
	size			i;

	uiBox = AddBox(szSymbol, DBS_Box);
	szText.Init(szLabel);
	aszLines.Init();
	szText.Split(&aszLines, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		AddText(uiBox, aszLines.GetText(i), DF_Text, DTK_Label);
	}
	aszLines.Kill();
	szText.Kill();
	return uiBox;
}


//////////////////////////////////////////////////////////////////////////
//
// A row of the key: a sample of the line style with its head, and what
// it means.
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::AddKey(EDiagramLineStyle eStyle, EDiagramArrow eHead, const char* szText)
{
	masKeys.Add()->Init(eStyle, eHead, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The key to a class diagram's lines, the website's: what each kind of
// line between two classes means.
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::AddClassLinesKey(void)
{
	AddKey(DLS_Base, DA_HollowTriangle, "derives from it");
	AddKey(DLS_Overrides, DA_HollowTriangle, "overrides the virtuals of an ancestor further up: the functions");
	AddKey(DLS_Value, DA_Triangle, "held by value: the field");
	AddKey(DLS_Holds, DA_Triangle, "a pointer (*, Ptr, a collection of them): the field");
	AddKey(DLS_Uses, DA_Triangle, "named in declarations: the functions declaring it");
	AddKey(DLS_Body, DA_Triangle, "named only in bodies: the functions using it");
	AddKey(DLS_Outer, DA_Triangle, "one step further out");
}


//////////////////////////////////////////////////////////////////////////
//
// Where a layout put the key, and how big it is.
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::PlaceKey(SInt32Vec2 sPosition, SInt32Vec2 sSize)
{
	msKeyPosition = sPosition;
	msKeySize = sSize;
	mbKeyPlaced = true;
}


size CDiagram::NumKeys(void) const { return masKeys.NumElements(); }
SDiagramKey* CDiagram::GetKey(size uiKey) { return masKeys.SafeGet(uiKey); }
bool CDiagram::IsKeyPlaced(void) const { return mbKeyPlaced; }
SInt32Vec2 CDiagram::GetKeyPosition(void) const { return msKeyPosition; }
SInt32Vec2 CDiagram::GetKeySize(void) const { return msKeySize; }
size CDiagram::NumBoxes(void) const { return masBoxes.NumElements(); }
SDiagramBox* CDiagram::GetBox(size uiBox) { return masBoxes.SafeGet(uiBox); }
size CDiagram::NumLines(void) const { return masLines.NumElements(); }
SDiagramLine* CDiagram::GetLine(size uiLine) { return masLines.SafeGet(uiLine); }


//////////////////////////////////////////////////////////////////////////
//
// The first box standing for the symbol, MAX_SIZE if none does.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::FindBox(const char* szSymbol)
{
	size	i;

	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		if (masBoxes.Get(i)->szSymbol.Equals(szSymbol))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the box's lines its detail shows.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a count and the n'th of what it counts, as NumElements and Get are.
size CDiagram::NumShown(size uiBox)
{
	SDiagramBox*	psBox;
	size			i;
	size			uiShown;

	psBox = masBoxes.Get(uiBox);
	uiShown = 0;
	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		if (psBox->asTexts.Get(i)->iDetail <= psBox->iDetail)
		{
			uiShown++;
		}
	}
	return uiShown;
}


//////////////////////////////////////////////////////////////////////////
//
// The box's uiShown'th line of those its detail shows, NULL if it shows
// fewer.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a count and the n'th of what it counts, as NumElements and Get are.
SDiagramText* CDiagram::GetShown(size uiBox, size uiShown)
{
	SDiagramBox*	psBox;
	SDiagramText*	psText;
	size			i;

	psBox = masBoxes.Get(uiBox);
	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		psText = psBox->asTexts.Get(i);
		if (psText->iDetail <= psBox->iDetail)
		{
			if (uiShown == 0)
			{
				return psText;
			}
			uiShown--;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the point hits: a shown line of a placed box's text, else the
// box, else a line within DIAGRAM_HIT_DISTANCE; boxes added later are
// over those before them.  False if it hits nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagram::HitTest(SInt32Vec2* psPoint, SDiagramHit* psHit)
{
	SDiagramBox*	psBox;
	SDiagramText*	psText;
	size			i;
	size			j;
	int32			iY;

	psHit->eKind = DHK_Nothing;
	psHit->uiBox = MAX_SIZE;
	psHit->uiText = MAX_SIZE;
	psHit->uiLine = MAX_SIZE;
	for (i = masBoxes.NumElements(); i > 0; i--)
	{
		psBox = masBoxes.Get(i - 1);
		if (!psBox->bPlaced || !psBox->Contains(psPoint))
		{
			continue;
		}
		psHit->eKind = DHK_Box;
		psHit->uiBox = i - 1;
		iY = psPoint->y - psBox->sPosition.y;
		for (j = 0; j < psBox->asTexts.NumElements(); j++)
		{
			psText = psBox->asTexts.Get(j);
			if ((psText->iDetail <= psBox->iDetail) && (psText->iHeight > 0) && (iY >= psText->iTop) && (iY < psText->iTop + psText->iHeight))
			{
				psHit->eKind = DHK_Text;
				psHit->uiText = j;
				break;
			}
		}
		return true;
	}
	for (i = masLines.NumElements(); i > 0; i--)
	{
		if (masLines.Get(i - 1)->IsNear(psPoint, DIAGRAM_HIT_DISTANCE))
		{
			psHit->eKind = DHK_Line;
			psHit->uiLine = i - 1;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each box takes the place of the box standing for the same symbol in
// the diagram before, so a layout can start from where things were: the
// number of boxes placed.  Boxes with no symbol (folded groups) aren't.
//
//////////////////////////////////////////////////////////////////////////
size CDiagram::KeepPlaces(CDiagram* pcBefore)
{
	SDiagramBox*	psBox;
	SDiagramBox*	psBefore;
	size			i;
	size			uiBefore;
	size			uiPlaced;

	uiPlaced = 0;
	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		psBox = masBoxes.Get(i);
		if (psBox->szSymbol.Empty())
		{
			continue;
		}
		uiBefore = pcBefore->FindBox(psBox->szSymbol.Text());
		psBefore = (uiBefore != MAX_SIZE) ? pcBefore->GetBox(uiBefore) : NULL;
		if (psBefore && psBefore->bPlaced)
		{
			psBox->sPosition = psBefore->sPosition;
			psBox->bPlaced = true;
			uiPlaced++;
		}
	}
	return uiPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The smallest rectangle holding every placed box and every line's
// points; both 0, 0 if there are none.
//
//////////////////////////////////////////////////////////////////////////
void CDiagram::GetBounds(SInt32Vec2* psMinimum, SInt32Vec2* psMaximum)
{
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	SInt32Vec2*		psPoint;
	size			i;
	size			j;
	bool			bAny;

	bAny = false;
	*psMinimum = SInt32Vec2(0, 0);
	*psMaximum = SInt32Vec2(0, 0);
	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		psBox = masBoxes.Get(i);
		if (!psBox->bPlaced)
		{
			continue;
		}
		if (!bAny || (psBox->sPosition.x < psMinimum->x)) { psMinimum->x = psBox->sPosition.x; }
		if (!bAny || (psBox->sPosition.y < psMinimum->y)) { psMinimum->y = psBox->sPosition.y; }
		if (!bAny || (psBox->sPosition.x + psBox->sSize.x > psMaximum->x)) { psMaximum->x = psBox->sPosition.x + psBox->sSize.x; }
		if (!bAny || (psBox->sPosition.y + psBox->sSize.y > psMaximum->y)) { psMaximum->y = psBox->sPosition.y + psBox->sSize.y; }
		bAny = true;
	}
	for (i = 0; i < masLines.NumElements(); i++)
	{
		psLine = masLines.Get(i);
		for (j = 0; j < psLine->asPoints.NumElements(); j++)
		{
			psPoint = psLine->asPoints.Get(j);
			if (!bAny || (psPoint->x < psMinimum->x)) { psMinimum->x = psPoint->x; }
			if (!bAny || (psPoint->y < psMinimum->y)) { psMinimum->y = psPoint->y; }
			if (!bAny || (psPoint->x > psMaximum->x)) { psMaximum->x = psPoint->x; }
			if (!bAny || (psPoint->y > psMaximum->y)) { psMaximum->y = psPoint->y; }
			bAny = true;
		}
		if (psLine->bLabelPlaced)
		{
			if (!bAny || (psLine->sLabel.x - psLine->sLabelSize.x / 2 < psMinimum->x)) { psMinimum->x = psLine->sLabel.x - psLine->sLabelSize.x / 2; }
			if (!bAny || (psLine->sLabel.y - psLine->sLabelSize.y / 2 < psMinimum->y)) { psMinimum->y = psLine->sLabel.y - psLine->sLabelSize.y / 2; }
			if (!bAny || (psLine->sLabel.x + psLine->sLabelSize.x / 2 > psMaximum->x)) { psMaximum->x = psLine->sLabel.x + psLine->sLabelSize.x / 2; }
			if (!bAny || (psLine->sLabel.y + psLine->sLabelSize.y / 2 > psMaximum->y)) { psMaximum->y = psLine->sLabel.y + psLine->sLabelSize.y / 2; }
			bAny = true;
		}
	}
	if (mbKeyPlaced)
	{
		if (!bAny || (msKeyPosition.x < psMinimum->x)) { psMinimum->x = msKeyPosition.x; }
		if (!bAny || (msKeyPosition.y < psMinimum->y)) { psMinimum->y = msKeyPosition.y; }
		if (!bAny || (msKeyPosition.x + msKeySize.x > psMaximum->x)) { psMaximum->x = msKeyPosition.x + msKeySize.x; }
		if (!bAny || (msKeyPosition.y + msKeySize.y > psMaximum->y)) { psMaximum->y = msKeyPosition.y + msKeySize.y; }
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A field's name in its text (DTK_Field): after the tab following its
// type; the whole text if it has no tab.
//
//////////////////////////////////////////////////////////////////////////
const char* FindDiagramFieldName(const char* szField)
{
	const char*	szTab;

	szTab = strchr(szField, '\t');
	return (szTab != NULL) ? szTab + 1 : szField;
}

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
#include <string.h>
#include "BaseLib/Chars.h"
#include "StandardLib/ClassDefines.h"
#include "Window.h"
#include "SupportLib/ImagePremultipliedBlend.h"
#include "CodeEditor.h"


//////////////////////////////////////////////////////////////////////////
//
// szText (UTF8) is the code, in pFamily's default style.  The gutter's
// numbers are in the same font.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, const char* szText)
{
	PreInit();

	maLineComponents.Init();
	mauiGapIds.Init();
	mauiLines.Init();
	muiGutterLines = 0;
	macMarks.Init();
	mbMarksChanged = false;
	masChangeBars.Init();
	mbChangeBarsChanged = false;
	mbGlyphColumn = false;
	masGlyphs.Init();
	mcGlyphClicked.Init();
	muiIconColumns = 0;
	mauiIconWidths.Init();
	muiIconChars = 0;
	muiClickedColumn = 0;
	masIcons.Init();
	maIconCelSources.Init();
	maIconCels.Init();
	mcIconClicked.Init();
	msBandNumberColour = pTheme->GetColour(TC_LineNumberActive);
	mcGutterClicked.Init();
	mcChangeBarClicked.Init();
	mcChanged.Init();
	maszNotes.Init();
	muiNoteWidth = 0;
	msNoteColour = pTheme->GetColour(TC_LineNumber);
	maszAnnotations.Init();
	maszAnnotationTips.Init();
	masAnnotationBackgrounds.Init();
	muiAnnotationWidth = 0;
	msAnnotationColour = pTheme->GetColour(TC_LineNumber);
	mcAnnotationClicked.Init();
	CContainer::Init(pWindow);
	SetSizedByContent(true);

	OTMallocHeld<CTextArea>(mpTextArea, pWindow, pTheme, pFamily, szText);
	mpTextArea->SetAlignment(CSH_Left, CSV_Top);
	mpTextArea->GetChangeEvent()->Add(this, &CCodeEditor::CodeChanged);
	mpTextArea->SetCode(true, "//", "/*", "*/");  //C and C++ unless whoever made it says otherwise (GetTextArea).

	//The gutter is only to read: a press in it passes to the code editor.
	OTMallocHeld<CTextArea>(mpGutter, pWindow, pTheme, pFamily, "");
	mpGutter->SetEditable(false);
	mpGutter->SetSelectable(false);
	mpGutter->SetCanGetFocus(false);
	mpGutter->SetColour(pTheme->GetColour(TC_LineNumber));
	mpGutter->SetAlignment(CSH_Left, CSV_Top);
	OTMallocHeld<CClearCanvasDraw>(mpGutterDraw, pTheme->GetColour(TC_Gutter));
	OTMallocHeld<CCanvas>(mpGutterBackground, pWindow, mpGutterDraw);

	//Line components are drawn over the code, and the gutter, on its background, over both: later children are
	//drawn over earlier ones and found under the pointer first.
	AddComponent(mpTextArea);
	AddComponent(mpGutterBackground);
	AddComponent(mpGutter);
	UpdateGutter();

	//A press on the gutter (or what isn't the code's) focuses the code editor, which gives the focus to its code.
	SetCanGetFocus(true);
	AddInputAction(CIC_ActivateComponent, this, &CCodeEditor::ClickAction);
	AddInputAction(CIC_StartDragSelect, this, &CCodeEditor::StartDragSelectAction);
	AddInputAction(CIC_ContextMenu, this, &CCodeEditor::GutterMenuAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::Free(void)
{
	if (mpTextArea.IsNotNull())
	{
		mpTextArea->GetChangeEvent()->Remove(this);
	}
	mcAnnotationClicked.Kill();
	masAnnotationBackgrounds.Kill();
	maszAnnotationTips.Kill();
	maszAnnotations.Kill();
	maszNotes.Kill();
	mcChanged.Kill();
	mcGutterClicked.Kill();
	mcChangeBarClicked.Kill();
	mcIconClicked.Kill();
	masIcons.Kill();
	mauiIconWidths.Kill();
	mcGlyphClicked.Kill();
	masGlyphs.Kill();
	masChangeBars.Kill();
	macMarks.Kill();
	mauiLines.Kill();
	mauiGapIds.Kill();
	CContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::Class(void)
{
	CContainer::Class();
	M_Pointer(mpGutter);
	M_Pointer(mpGutterBackground);
	M_Pointer(mpGutterDraw);
	M_Pointer(mpTextArea);
	M_Embedded(maLineComponents);
	U_Unknown(CArrayCodeEditorGapIds, mauiGapIds);
	U_Unknown(CArrayCodeEditorLines, mauiLines);
	U_Size(muiGutterLines);
	U_Unknown(CArrayCodeEditorMarks, macMarks);
	U_Bool(mbMarksChanged);
	U_Unknown(CArrayCodeEditorChangeBars, masChangeBars);
	U_Bool(mbChangeBarsChanged);
	U_Bool(mbGlyphColumn);
	U_Unknown(CArrayCodeEditorGlyphs, masGlyphs);
	U_Unknown(CGutterClickEvent, mcGlyphClicked);
	U_Size(muiIconColumns);
	U_Unknown(CArraySize, mauiIconWidths);
	U_Size(muiIconChars);
	U_Size(muiClickedColumn);
	U_Unknown(CArrayCodeEditorGlyphs, masIcons);
	M_Embedded(maIconCelSources);
	M_Embedded(maIconCels);
	U_Unknown(CGutterIconClickEvent, mcIconClicked);
	U_UInt32(msBandNumberColour);
	U_Unknown(CGutterClickEvent, mcGutterClicked);
	U_Unknown(CGutterClickEvent, mcChangeBarClicked);
	U_Unknown(CComponentEvent<CCodeEditor>, mcChanged);
	U_Unknown(CArrayChars, maszNotes);
	U_Size(muiNoteWidth);
	U_UInt32(msNoteColour);
	U_Unknown(CArrayChars, maszAnnotations);
	U_Unknown(CArrayChars, maszAnnotationTips);
	U_Unknown(CArrayUint32, masAnnotationBackgrounds);
	U_Size(muiAnnotationWidth);
	U_UInt32(msAnnotationColour);
	U_Unknown(CGutterClickEvent, mcAnnotationClicked);
}


//////////////////////////////////////////////////////////////////////////
//
// The width of the gutter as it would be laid out now.
//
//////////////////////////////////////////////////////////////////////////
int32 CCodeEditor::GetGutterWidth(void)
{
	UpdateGutter();
	return mpGutter->GetDesiredSize().x;
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent is shown under line uiLine of the code, in a gap as high as
// it wants.  False if there is no such line, the line has a component
// already or pComponent is already under a line.
//
//////////////////////////////////////////////////////////////////////////
bool CCodeEditor::AddLineComponent(size uiLine, Ptr<CComponent> pComponent)
{
	if ((uiLine >= mpTextArea->NumLines()) || (mpTextArea->GetLineGap(uiLine) > 0) || (FindLineComponent(pComponent) != MAX_SIZE))
	{
		return false;
	}

	mpTextArea->SetLineGap(uiLine, GetGapHeight(pComponent));
	maLineComponents.Add(pComponent);
	*mauiGapIds.Add() = mpTextArea->GetLineGapId(uiLine);
	*mauiLines.Add() = uiLine;
	AddComponent(pComponent);
	BringGutterToFront();

	//What it is laid out from has changed.
	LayoutChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent is no longer shown, and its line's gap closes.  False if it
// wasn't under a line.
//
//////////////////////////////////////////////////////////////////////////
bool CCodeEditor::RemoveLineComponent(Ptr<CComponent> pComponent)
{
	size	uiIndex;
	size	uiLine;

	uiIndex = FindLineComponent(pComponent);
	if (uiIndex == MAX_SIZE)
	{
		return false;
	}

	uiLine = mpTextArea->FindLineGap(*mauiGapIds.Get(uiIndex));
	if (uiLine != MAX_SIZE)
	{
		mpTextArea->SetLineGap(uiLine, 0);
	}
	RemoveLineComponentAt(uiIndex);

	//What it is laid out from has changed.
	LayoutChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets line component uiIndex and takes it out of the code editor.
// Its gap is left as it is.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::RemoveLineComponentAt(size uiIndex)
{
	Ptr<CComponent>	pComponent;

	pComponent = maLineComponents.Get(uiIndex);
	maLineComponents.RemoveAt(uiIndex);
	mauiGapIds.RemoveAt(uiIndex, true);
	mauiLines.RemoveAt(uiIndex, true);
	RemoveComponent(pComponent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::RemoveAllLineComponents(void)
{
	while (maLineComponents.NumElements() > 0)
	{
		RemoveLineComponent(maLineComponents.Get(maLineComponents.NumElements() - 1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line pComponent is under, MAX_SIZE if it isn't under one.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetLineOf(Ptr<CComponent> pComponent)
{
	size	uiIndex;

	uiIndex = FindLineComponent(pComponent);
	if (uiIndex == MAX_SIZE)
	{
		return MAX_SIZE;
	}
	return mpTextArea->FindLineGap(*mauiGapIds.Get(uiIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// The component under line uiLine, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CCodeEditor::GetComponentOn(size uiLine)
{
	size	i;

	for (i = 0; i < maLineComponents.NumElements(); i++)
	{
		if (mpTextArea->FindLineGap(*mauiGapIds.Get(i)) == uiLine)
		{
			return maLineComponents.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter and the code side by side, as high as the code with its
// gaps.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetRequiredSize(void)
{
	SInt32Vec2	sGutter;
	SInt32Vec2	sText;

	Update();
	sGutter = mpGutter->GetDesiredSize();
	sText = mpTextArea->GetDesiredSize();
	msRequiredSize.x = sGutter.x + ((sText.x > 0) ? sText.x : 0);
	msRequiredSize.y = (sText.y > sGutter.y) ? sText.y : sGutter.y;
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter on the left, the code filling the rest of the area (or more
// if it needs it), and each line component in its line's gap.  Scrolled
// sideways in a scroll pane, the gutter is at the view's left.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	int32				iGutter;
	SInt32Vec2			sText;
	SInt32Vec2			sTextPosition;
	SInt32Vec2			sGutterPosition;
	SInt32Vec2			sSize;
	CInt32Rect			cView;
	size				i;
	size				uiLine;
	CInt32Rect			cGap;
	Ptr<CComponent>		pComponent;

	Update();
	SetContainerBounds(sPosition, sAreaSize);

	iGutter = mpGutter->GetDesiredSize().x;
	sText = mpTextArea->GetDesiredSize();
	sSize.x = (sText.x > sAreaSize.x - iGutter) ? sText.x : sAreaSize.x - iGutter;
	sSize.y = (sText.y > sAreaSize.y) ? sText.y : sAreaSize.y;
	sTextPosition.Init(sPosition.x + iGutter, sPosition.y);
	sGutterPosition = sPosition;
	if (GetScrollView(&cView) && (cView.GetLeft() > sGutterPosition.x))
	{
		sGutterPosition.x = cView.GetLeft();
	}
	mpGutterBackground->Layout(sGutterPosition, SInt32Vec2(iGutter, sSize.y));
	mpGutter->Layout(sGutterPosition, SInt32Vec2(iGutter, sSize.y));
	mpTextArea->Layout(sTextPosition, sSize);

	for (i = 0; i < maLineComponents.NumElements(); i++)
	{
		pComponent = maLineComponents.Get(i);
		uiLine = *mauiLines.Get(i);
		if (mpTextArea->GetLineGapBounds(uiLine, &cGap))
		{
			pComponent->Layout(SInt32Vec2(sTextPosition.x + cGap.GetLeft(), sTextPosition.y + cGap.GetTop()), SInt32Vec2(cGap.GetWidth(), cGap.GetHeight()));
		}
	}

	SetActualBounds(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::FindLineComponent(Ptr<CComponent> pComponent)
{
	size	i;

	for (i = 0; i < maLineComponents.NumElements(); i++)
	{
		if (&maLineComponents.Get(i) == &pComponent)
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The height of pComponent's gap: the height it wants, at least a pixel
// (a gap of nothing would be removed).
//
//////////////////////////////////////////////////////////////////////////
int32 CCodeEditor::GetGapHeight(Ptr<CComponent> pComponent)
{
	int32	iHeight;

	iHeight = pComponent->GetDesiredSize().y;
	return (iHeight > 0) ? iHeight : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the code editor is measured or laid out: line components whose
// lines went are removed, the others' gaps are as high as they want, and
// the gutter is numbered and gapped like the code.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::Update(void)
{
	UpdateLineComponents();
	UpdateGutter();
}


//////////////////////////////////////////////////////////////////////////
//
// The code was edited (the text area's change event).  Line components
// whose lines went are removed before the change event is called, so its
// listeners see the code editor as the code is now.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::CodeChanged(void)
{
	UpdateLineComponents();
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// Each line component's line is found from its gap, in one pass through
// the text area's gaps.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::UpdateLineComponents(void)
{
	size					i;
	size					uiIndex;
	size					uiLine;
	CArrayTextLayoutGap*	pasGaps;
	STextLayoutGap*			psGap;

	for (i = 0; i < mauiLines.NumElements(); i++)
	{
		*mauiLines.Get(i) = MAX_SIZE;
	}
	pasGaps = mpTextArea->GetLineGaps();
	for (i = 0; i < pasGaps->NumElements(); i++)
	{
		psGap = pasGaps->Get(i);
		uiIndex = FindGapId(psGap->uiId);
		if (uiIndex != MAX_SIZE)
		{
			*mauiLines.Get(uiIndex) = psGap->uiLine;
		}
	}

	//Changing a gap's height doesn't move the gaps; removing a component only changes the arrays after it.
	i = maLineComponents.NumElements();
	while (i > 0)
	{
		i--;
		uiLine = *mauiLines.Get(i);
		if (uiLine == MAX_SIZE)
		{
			RemoveLineComponentAt(i);
		}
		else
		{
			mpTextArea->SetLineGap(uiLine, GetGapHeight(maLineComponents.Get(i)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the line component whose gap has id uiId, MAX_SIZE if
// none has.  The ids are ascending.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::FindGapId(uint32 uiId)
{
	size	uiLow;
	size	uiHigh;
	size	uiMiddle;
	uint32	uiMiddleId;

	uiLow = 0;
	uiHigh = mauiGapIds.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		uiMiddleId = *mauiGapIds.Get(uiMiddle);
		if (uiMiddleId == uiId)
		{
			return uiMiddle;
		}
		if (uiMiddleId < uiId)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each line of the code: its mark (or a space), its number
// (from 1) right aligned, and a space for the change bars, then its note
// right aligned and a space if any line has one.  Drawn as tiles if the
// code is.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::UpdateGutter(void)
{
	size	uiLines;
	size	uiDigits;
	size	uiLine;
	size	uiColumn;
	char	cMark;
	CChars	szRows;
	char*	szNote;

	if (mpGutter->IsTiledText() != mpTextArea->IsTiledText())
	{
		mpGutter->SetTiledText(mpTextArea->IsTiledText());
	}

	uiLines = mpTextArea->NumLines();
	uiDigits = CountDigits(uiLines);
	if ((uiLines != muiGutterLines) || mbMarksChanged)
	{
		szRows.Init();
		muiNoteWidth = GetNoteWidth();
		muiAnnotationWidth = GetAnnotationWidth();
		for (uiLine = 0; uiLine < uiLines; uiLine++)
		{
			if (mbGlyphColumn)
			{
				cMark = (GetLineGlyph(uiLine) && !GetLineGlyph(uiLine)->bArrow) ? GetLineGlyph(uiLine)->cGlyph : '\0';
				szRows.Append((cMark != '\0') ? cMark : ' ');
				szRows.Append(' ', CODE_EDITOR_GLYPH_WIDTH - 1);
			}
			for (uiColumn = 0; uiColumn < muiIconColumns; uiColumn++)
			{
				//An icon drawn as an image has a space for its character.
				cMark = (GetLineIcon(uiColumn, uiLine) && (GetLineIcon(uiColumn, uiLine)->iCel < 0)) ? GetLineIcon(uiColumn, uiLine)->cGlyph : '\0';
				szRows.Append((cMark != '\0') ? cMark : ' ');
				szRows.Append(' ', (int)(mauiIconWidths.GetValue(uiColumn) - 1));
			}
			if (muiAnnotationWidth > 0)
			{
				szNote = (uiLine < maszAnnotations.NumElements()) ? maszAnnotations.GetText(uiLine) : (char*)"";
				szRows.Append(szNote);
				szRows.Append(' ', (int)(muiAnnotationWidth - strlen(szNote)));
			}
			cMark = GetLineMark(uiLine);
			szRows.Append((cMark != '\0') ? cMark : ' ');
			szRows.Append(' ', (int)(uiDigits - CountDigits(uiLine + 1)));
			szRows.Append((int)(uiLine + 1));
			szRows.Append(' ');
			if (muiNoteWidth > 0)
			{
				szNote = (uiLine < maszNotes.NumElements()) ? maszNotes.GetText(uiLine) : (char*)"";
				szRows.Append(' ', (int)(muiNoteWidth - strlen(szNote)));
				szRows.Append(szNote);
				szRows.Append(' ');
			}
			if (uiLine + 1 < uiLines)
			{
				szRows.Append('\n');
			}
		}
		mpGutter->SetText(szRows.Text());
		szRows.Kill();
		muiGutterLines = uiLines;
		mbMarksChanged = false;

		//Setting the text cleared them.
		mbChangeBarsChanged = true;
	}
	if (mbChangeBarsChanged)
	{
		DrawChangeBars(uiDigits);
		mbChangeBarsChanged = false;
	}
	mpGutter->SetLineGaps(mpTextArea->GetLineGaps());
}


//////////////////////////////////////////////////////////////////////////
//
// Each changed line's row has its last column, after its number, in its
// bar's colour, or the whole row for a band with its number in the band
// number colour.  Removed lines are a line at the top of the row below
// them.  Bars past the last line are cut off.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::DrawChangeBars(size uiDigits)
{
	size					i;
	size					uiLine;
	size					uiEnd;
	size					uiColumn;
	size					uiLines;
	SCodeEditorChangeBar*	psBar;

	mpGutter->ClearBackgrounds();
	mpGutter->ClearSpans();
	DrawGlyphs();
	DrawAnnotations();
	DrawNotes(uiDigits);
	uiLines = mpGutter->NumLines();
	uiColumn = GetMarkColumn() + 1 + uiDigits;
	for (i = 0; i < masChangeBars.NumElements(); i++)
	{
		psBar = masChangeBars.Get(i);
		if (psBar->bOutline)
		{
			mpGutter->AddLineBoundary((psBar->uiStartLine < uiLines) ? psBar->uiStartLine : uiLines, CODE_EDITOR_REMOVED_THICKNESS, psBar->sColour, true);
			if (psBar->uiEndLine > psBar->uiStartLine)
			{
				mpGutter->AddLineBoundary((psBar->uiEndLine < uiLines) ? psBar->uiEndLine : uiLines, CODE_EDITOR_REMOVED_THICKNESS, psBar->sColour, true);
			}
		}
		else if (psBar->uiStartLine == psBar->uiEndLine)
		{
			mpGutter->AddLineBoundary((psBar->uiStartLine < uiLines) ? psBar->uiStartLine : uiLines, CODE_EDITOR_REMOVED_THICKNESS, psBar->sColour);
		}
		else if (psBar->bBand)
		{
			uiEnd = (psBar->uiEndLine < uiLines) ? psBar->uiEndLine : uiLines;
			if (psBar->uiStartLine < uiEnd)
			{
				mpGutter->AddLineBackground(psBar->uiStartLine, uiEnd, psBar->sColour);
			}
			for (uiLine = psBar->uiStartLine; uiLine < uiEnd; uiLine++)
			{
				mpGutter->AddSpan(mpGutter->GetLineStart(uiLine) + GetMarkColumn(), uiColumn - GetMarkColumn(), msBandNumberColour);
			}
		}
		else
		{
			uiEnd = (psBar->uiEndLine < uiLines) ? psBar->uiEndLine : uiLines;
			for (uiLine = psBar->uiStartLine; uiLine < uiEnd; uiLine++)
			{
				mpGutter->AddBackground(mpGutter->GetLineStart(uiLine) + uiColumn, mpGutter->GetLineStart(uiLine) + uiColumn + 1, psBar->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The change bars are drawn on the gutter again before the next paint
// (PrepareArea): they colour it, but don't change its size, so the window
// isn't laid out again.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ChangeBarsChanged(void)
{
	mbChangeBarsChanged = true;
	if (mpWindow.IsNotNull())
	{
		mpWindow->RequestPaint();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before the code editor's children are prepared for the paint: change
// bars set since the gutter was last updated are drawn on it, and the
// gutter draws again only the rows they changed.  If the gutter's lines
// or marks are out of date it is updated when the window is next laid
// out instead.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::PrepareArea(bool bDrawn, bool bClipped, CInt32Rect* pcClip, CInt32Rect* pcArea)
{
	CContainer::PrepareArea(bDrawn, bClipped, pcClip, pcArea);
	if (!mbChangeBarsChanged)
	{
		return;
	}

	if ((muiGutterLines != mpTextArea->NumLines()) || mbMarksChanged)
	{
		LayoutChanged();
		return;
	}
	DrawChangeBars(CountDigits(muiGutterLines));
	mbChangeBarsChanged = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The digits uiNumber is written in.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::CountDigits(size uiNumber)
{
	size	uiDigits;

	for (uiDigits = 1; uiNumber >= 10; uiNumber /= 10)
	{
		uiDigits++;
	}
	return uiDigits;
}


//////////////////////////////////////////////////////////////////////////
//
// cMark is shown next to line uiLine's number ('\0' for none).
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineMark(size uiLine, char cMark)
{
	if (GetLineMark(uiLine) == cMark)
	{
		return;
	}
	while (macMarks.NumElements() <= uiLine)
	{
		*macMarks.Add() = '\0';
	}
	*macMarks.Get(uiLine) = cMark;
	mbMarksChanged = true;

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The mark next to line uiLine, '\0' if it has none.
//
//////////////////////////////////////////////////////////////////////////
char CCodeEditor::GetLineMark(size uiLine)
{
	return (uiLine < macMarks.NumElements()) ? *macMarks.Get(uiLine) : '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearLineMarks(void)
{
	if (macMarks.NumElements() > 0)
	{
		macMarks.ReInit();
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiLine's note, after its number ("" or NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineNote(size uiLine, const char* szNote)
{
	if (szNote == NULL)
	{
		szNote = "";
	}
	if ((uiLine >= maszNotes.NumElements()) && (szNote[0] == '\0'))
	{
		return;
	}
	while (maszNotes.NumElements() <= uiLine)
	{
		maszNotes.Add("");
	}
	if (maszNotes.Get(uiLine)->Equals(szNote))
	{
		return;
	}
	maszNotes.Get(uiLine)->Set(szNote);
	mbMarksChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCodeEditor::GetLineNote(size uiLine)
{
	return (uiLine < maszNotes.NumElements()) ? maszNotes.GetText(uiLine) : "";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearLineNotes(void)
{
	if (maszNotes.NumElements() > 0)
	{
		maszNotes.ReInit();
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetNoteColour(ARGB32 sColour)
{
	msNoteColour = sColour;
	mbChangeBarsChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The longest note's length, 0 for none.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetNoteWidth(void)
{
	size	i;
	size	uiWidth;

	uiWidth = 0;
	for (i = 0; i < maszNotes.NumElements(); i++)
	{
		if ((size)maszNotes.Get(i)->Length() > uiWidth)
		{
			uiWidth = (size)maszNotes.Get(i)->Length();
		}
	}
	return uiWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// Each line's note in the note colour.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::DrawNotes(size uiDigits)
{
	size	uiLine;
	size	uiLength;

	for (uiLine = 0; (muiNoteWidth > 0) && (uiLine < maszNotes.NumElements()) && (uiLine < mpGutter->NumLines()); uiLine++)
	{
		uiLength = (size)maszNotes.Get(uiLine)->Length();
		if (uiLength > 0)
		{
			mpGutter->AddSpan(mpGutter->GetLineStart(uiLine) + GetMarkColumn() + 1 + uiDigits + 1 + muiNoteWidth - uiLength, uiLength, msNoteColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the gutter's first column, two characters wide, is the lines'
// glyphs (SetLineGlyph).
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetGlyphColumn(bool bGlyphColumn)
{
	if (mbGlyphColumn != bGlyphColumn)
	{
		mbGlyphColumn = bGlyphColumn;
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// cGlyph in sColour is shown in the glyph column beside line uiLine ('\0'
// for none), on a cell of sBackground if given.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour)
{
	SetLineGlyph(uiLine, cGlyph, sColour, 0, false, TAS_Rectangle, 0, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground)
{
	SetLineGlyph(uiLine, cGlyph, sColour, sBackground, true, TAS_Rectangle, 0, false);
}


//////////////////////////////////////////////////////////////////////////
//
// cGlyph in sColour on a circle or a diamond (eShape) of sBackground in
// its cell: filled if iThickness is 0, else an outline that thick.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground, ETextAreaShape eShape, int32 iThickness)
{
	SetLineGlyph(uiLine, cGlyph, sColour, sBackground, true, eShape, iThickness, false);
}


//////////////////////////////////////////////////////////////////////////
//
// An arrow pointing right in sColour in line uiLine's glyph cell, as a
// debugger marks the line it is stopped at, over the background of the
// glyph the line had (a breakpoint's circle, say), in place of its
// character.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineArrow(size uiLine, ARGB32 sColour)
{
	SCodeEditorGlyph*	psGlyph;

	psGlyph = GetLineGlyph(uiLine);
	if (psGlyph)
	{
		SetLineGlyph(uiLine, '>', sColour, psGlyph->sBackground, psGlyph->bBackground, psGlyph->eShape, psGlyph->iThickness, true);
	}
	else
	{
		SetLineGlyph(uiLine, '>', sColour, 0, false, TAS_Rectangle, 0, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground, bool bBackground, ETextAreaShape eShape, int32 iThickness, bool bArrow)
{
	SCodeEditorGlyph*	psGlyph;

	psGlyph = GetLineGlyph(uiLine);
	if (psGlyph && (psGlyph->cGlyph == cGlyph) && (psGlyph->sColour == sColour) && (psGlyph->bArrow == bArrow) && (psGlyph->bBackground == bBackground) && (!bBackground || ((psGlyph->sBackground == sBackground) && (psGlyph->eShape == eShape) && (psGlyph->iThickness == iThickness))))
	{
		return;
	}
	if ((psGlyph == NULL) && (cGlyph == '\0'))
	{
		return;
	}
	while (masGlyphs.NumElements() <= uiLine)
	{
		psGlyph = masGlyphs.Add();
		psGlyph->cGlyph = '\0';
		psGlyph->sColour = 0;
		psGlyph->sBackground = 0;
		psGlyph->bBackground = false;
		psGlyph->eShape = TAS_Rectangle;
		psGlyph->iThickness = 0;
		psGlyph->bArrow = false;
		psGlyph->iCel = -1;
	}
	psGlyph = masGlyphs.Get(uiLine);
	psGlyph->cGlyph = cGlyph;
	psGlyph->sColour = sColour;
	psGlyph->sBackground = sBackground;
	psGlyph->bBackground = bBackground;
	psGlyph->eShape = eShape;
	psGlyph->iThickness = iThickness;
	psGlyph->bArrow = bArrow;
	mbMarksChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Line uiLine's glyph, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
SCodeEditorGlyph* CCodeEditor::GetLineGlyph(size uiLine)
{
	SCodeEditorGlyph*	psGlyph;

	psGlyph = masGlyphs.SafeGet(uiLine);
	return (psGlyph && (psGlyph->cGlyph != '\0')) ? psGlyph : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearLineGlyphs(void)
{
	if (masGlyphs.NumElements() > 0)
	{
		masGlyphs.ReInit();
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The glyphs' colours and cells, on the gutter numbered for them.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::DrawGlyphs(void)
{
	size				uiLine;
	size				uiColumn;
	size				uiStart;
	SCodeEditorGlyph*	psGlyph;

	for (uiLine = 0; mbGlyphColumn && (uiLine < masGlyphs.NumElements()) && (uiLine < mpGutter->NumLines()); uiLine++)
	{
		psGlyph = GetLineGlyph(uiLine);
		if (psGlyph)
		{
			uiStart = mpGutter->GetLineStart(uiLine);
			if (psGlyph->bBackground && (psGlyph->eShape == TAS_Rectangle))
			{
				mpGutter->AddBackground(uiStart, uiStart + CODE_EDITOR_GLYPH_WIDTH, psGlyph->sBackground);
			}
			else if (psGlyph->bBackground)
			{
				mpGutter->AddBackgroundShape(uiStart, uiStart + CODE_EDITOR_GLYPH_WIDTH, psGlyph->eShape, psGlyph->iThickness, psGlyph->sBackground);
			}
			if (psGlyph->bArrow)
			{
				//Filled, with a black edge as Visual Studio's has, so it shows on a breakpoint's red and on the gutter.
				mpGutter->AddBackgroundShape(uiStart, uiStart + CODE_EDITOR_GLYPH_WIDTH, TAS_Arrow, 0, psGlyph->sColour);
				mpGutter->AddBackgroundShape(uiStart, uiStart + CODE_EDITOR_GLYPH_WIDTH, TAS_Arrow, 1, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
			}
			else
			{
				mpGutter->AddSpan(uiStart, 1, psGlyph->sColour);
			}
		}
	}

	//The icons, in their columns after the glyphs'.
	for (uiLine = 0; (muiIconColumns > 0) && (uiLine * muiIconColumns < masIcons.NumElements()) && (uiLine < mpGutter->NumLines()); uiLine++)
	{
		for (uiColumn = 0; uiColumn < muiIconColumns; uiColumn++)
		{
			psGlyph = GetLineIcon(uiColumn, uiLine);
			if (psGlyph)
			{
				//A cell is the character's alone; a shape or an image is centred in the whole column.
				uiStart = mpGutter->GetLineStart(uiLine) + GetIconColumnStart(uiColumn);
				if ((psGlyph->iCel >= 0) && ((size)psGlyph->iCel < maIconCels.NumElements()))
				{
					mpGutter->AddBackgroundCel(uiStart, uiStart + mauiIconWidths.GetValue(uiColumn), maIconCels.Get((size)psGlyph->iCel));
					continue;
				}
				if (psGlyph->bBackground && (psGlyph->eShape == TAS_Rectangle))
				{
					mpGutter->AddBackground(uiStart, uiStart + 1, psGlyph->sBackground);
				}
				else if (psGlyph->bBackground)
				{
					mpGutter->AddBackgroundShape(uiStart, uiStart + mauiIconWidths.GetValue(uiColumn), psGlyph->eShape, 0, psGlyph->sBackground);
				}
				mpGutter->AddSpan(uiStart, 1, psGlyph->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many columns of icons the gutter has, after the glyphs' column,
// each a character wide.  Changing it forgets the icons there were and
// the columns' widths.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetIconColumns(size uiColumns)
{
	size	i;

	if (muiIconColumns != uiColumns)
	{
		muiIconColumns = uiColumns;
		mauiIconWidths.ReInit();
		for (i = 0; i < uiColumns; i++)
		{
			mauiIconWidths.Add(1);
		}
		muiIconChars = uiColumns;
		masIcons.ReInit();
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// cIcon in sColour is shown in icon column uiColumn beside line uiLine
// ('\0' for none), on a cell of sBackground if given.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour)
{
	SetLineIcon(uiColumn, uiLine, cIcon, sColour, 0, false, TAS_Rectangle, -1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground)
{
	SetLineIcon(uiColumn, uiLine, cIcon, sColour, sBackground, true, TAS_Rectangle, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// The icon's character on eShape (TAS_Bookmark, a bookmark's ribbon) in
// sBackground, rather than on the whole cell.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground, ETextAreaShape eShape)
{
	SetLineIcon(uiColumn, uiLine, cIcon, sColour, sBackground, true, eShape, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// The icon drawn as the image pCel, centred in its column, as IntelliJ
// IDEA's gutter icons are; its opacity is straight, as a canvas draws a
// cel.  cIcon says what it is (GetLineIcon gives it) but isn't drawn.
// The editor keeps each image it is given, and a premultiplied copy the
// gutter draws.  An image that can't be premultiplied is drawn as given.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineIconCel(size uiColumn, size uiLine, char cIcon, Ptr<CImageCel> pCel)
{
	size			uiCel;
	Ptr<CImageCel>	pPremultiplied;

	if (pCel.IsNull())
	{
		SetLineIcon(uiColumn, uiLine, cIcon, 0, 0, false, TAS_Rectangle, -1);
		return;
	}
	for (uiCel = 0; uiCel < maIconCelSources.NumElements(); uiCel++)
	{
		if (maIconCelSources.Get(uiCel) == pCel)
		{
			break;
		}
	}
	if (uiCel == maIconCelSources.NumElements())
	{
		pPremultiplied = PremultiplyImageCel(pCel);
		maIconCelSources.Add(pCel);
		maIconCels.Add(pPremultiplied.IsNotNull() ? pPremultiplied : pCel);
	}
	SetLineIcon(uiColumn, uiLine, cIcon, 0, 0, false, TAS_Rectangle, (int32)uiCel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground, bool bBackground, ETextAreaShape eShape, int32 iCel)
{
	SCodeEditorGlyph*	psGlyph;
	size				uiIndex;

	if (uiColumn >= muiIconColumns)
	{
		return;
	}
	psGlyph = GetLineIcon(uiColumn, uiLine);
	if (psGlyph && (psGlyph->cGlyph == cIcon) && (psGlyph->sColour == sColour) && (psGlyph->iCel == iCel) && (psGlyph->bBackground == bBackground) && (!bBackground || ((psGlyph->sBackground == sBackground) && (psGlyph->eShape == eShape))))
	{
		return;
	}
	if ((psGlyph == NULL) && (cIcon == '\0'))
	{
		return;
	}
	uiIndex = uiLine * muiIconColumns + uiColumn;
	while (masIcons.NumElements() < (uiLine + 1) * muiIconColumns)
	{
		psGlyph = masIcons.Add();
		psGlyph->cGlyph = '\0';
		psGlyph->sColour = 0;
		psGlyph->sBackground = 0;
		psGlyph->bBackground = false;
		psGlyph->eShape = TAS_Rectangle;
		psGlyph->iThickness = 0;
		psGlyph->bArrow = false;
		psGlyph->iCel = -1;
	}
	psGlyph = masIcons.Get(uiIndex);
	psGlyph->cGlyph = cIcon;
	psGlyph->sColour = sColour;
	psGlyph->sBackground = sBackground;
	psGlyph->bBackground = bBackground;
	psGlyph->eShape = eShape;
	psGlyph->iCel = iCel;
	mbMarksChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Line uiLine's icon in column uiColumn, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
SCodeEditorGlyph* CCodeEditor::GetLineIcon(size uiColumn, size uiLine)
{
	SCodeEditorGlyph*	psGlyph;

	if (uiColumn >= muiIconColumns)
	{
		return NULL;
	}
	psGlyph = masIcons.SafeGet(uiLine * muiIconColumns + uiColumn);
	return (psGlyph && (psGlyph->cGlyph != '\0')) ? psGlyph : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every line's icon in a column goes.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearLineIcons(size uiColumn)
{
	size	i;
	bool	bChanged;

	if (uiColumn >= muiIconColumns)
	{
		return;
	}
	bChanged = false;
	for (i = uiColumn; i < masIcons.NumElements(); i += muiIconColumns)
	{
		bChanged = bChanged || (masIcons.Get(i)->cGlyph != '\0');
		masIcons.Get(i)->cGlyph = '\0';
	}
	if (bChanged)
	{
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's column of marks: after the glyphs' when there are glyphs.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetMarkColumn(void) const
{
	return GetAnnotationColumn() + muiAnnotationWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's first character of the annotations' column, after the
// glyphs' and the icons'.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetAnnotationColumn(void) const
{
	return (mbGlyphColumn ? CODE_EDITOR_GLYPH_WIDTH : 0) + muiIconChars;
}


//////////////////////////////////////////////////////////////////////////
//
// How many characters wide the icon column uiColumn is (a shape as big
// as a glyph's wants CODE_EDITOR_GLYPH_WIDTH).  Its icons' characters are
// in its first.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetIconColumnWidth(size uiColumn, size uiWidth)
{
	if ((uiColumn >= muiIconColumns) || (uiWidth == 0) || (mauiIconWidths.GetValue(uiColumn) == uiWidth))
	{
		return;
	}
	muiIconChars = muiIconChars - mauiIconWidths.GetValue(uiColumn) + uiWidth;
	mauiIconWidths.SetValue(uiColumn, uiWidth);
	mbMarksChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's character the icon column uiColumn starts at.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetIconColumnStart(size uiColumn)
{
	size	uiStart;
	size	i;

	uiStart = mbGlyphColumn ? CODE_EDITOR_GLYPH_WIDTH : 0;
	for (i = 0; i < uiColumn; i++)
	{
		uiStart += mauiIconWidths.GetValue(i);
	}
	return uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// The icon column the gutter's character uiCharacter is in, which must
// be one of theirs.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::FindIconColumn(size uiCharacter)
{
	size	uiColumn;
	size	uiEnd;

	uiEnd = mbGlyphColumn ? CODE_EDITOR_GLYPH_WIDTH : 0;
	for (uiColumn = 0; uiColumn + 1 < muiIconColumns; uiColumn++)
	{
		uiEnd += mauiIconWidths.GetValue(uiColumn);
		if (uiCharacter < uiEnd)
		{
			break;
		}
	}
	return uiColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// Lines uiStartLine up to uiEndLine changed, or with uiStartLine equal to
// uiEndLine, lines were removed above line uiStartLine (the number of
// lines for after the last).
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::AddChangeBar(size uiStartLine, size uiEndLine, ARGB32 sColour)
{
	AddChangeBar(uiStartLine, uiEndLine, sColour, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// As AddChangeBar, but the lines' whole rows of the gutter are coloured.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::AddChangeBand(size uiStartLine, size uiEndLine, ARGB32 sColour)
{
	AddChangeBar(uiStartLine, uiEndLine, sColour, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// As AddChangeBand, but the rows aren't coloured: a dotted line is drawn
// across the gutter above the first and below the last, or one where the
// lines would be if there are none.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::AddChangeOutline(size uiStartLine, size uiEndLine, ARGB32 sColour)
{
	AddChangeBar(uiStartLine, uiEndLine, sColour, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::AddChangeBar(size uiStartLine, size uiEndLine, ARGB32 sColour, bool bBand, bool bOutline)
{
	SCodeEditorChangeBar*	psBar;

	if (uiEndLine < uiStartLine)
	{
		return;
	}
	psBar = masChangeBars.Add();
	psBar->uiStartLine = uiStartLine;
	psBar->uiEndLine = uiEndLine;
	psBar->sColour = sColour;
	psBar->bBand = bBand;
	psBar->bOutline = bOutline;
	ChangeBarsChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearChangeBars(void)
{
	if (masChangeBars.NumElements() > 0)
	{
		masChangeBars.ReInit();
		ChangeBarsChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colour of the line numbers on change bands; the editor's caret line
// number colour unless set.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetBandNumberColour(ARGB32 sColour)
{
	if (msBandNumberColour != sColour)
	{
		msBandNumberColour = sColour;
		ChangeBarsChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if a change bar (not a band) is beside line uiLine: it changed, or
// lines were removed just above or below it.
//
//////////////////////////////////////////////////////////////////////////
bool CCodeEditor::IsChangeBarAt(size uiLine)
{
	size					i;
	SCodeEditorChangeBar*	psBar;

	for (i = 0; i < masChangeBars.NumElements(); i++)
	{
		psBar = masChangeBars.Get(i);
		if (psBar->bBand)
		{
			continue;
		}
		if (psBar->uiStartLine == psBar->uiEndLine)
		{
			if ((uiLine == psBar->uiStartLine) || (uiLine + 1 == psBar->uiStartLine))
			{
				return true;
			}
		}
		else if ((uiLine >= psBar->uiStartLine) && (uiLine < psBar->uiEndLine))
		{
			return true;
		}
	}
	return false;
}


CGutterClickEvent* CCodeEditor::GetChangeBarClickEvent(void) { return &mcChangeBarClicked; }
CGutterClickEvent* CCodeEditor::GetGlyphClickEvent(void) { return &mcGlyphClicked; }
CGutterClickEvent* CCodeEditor::GetAnnotationClickEvent(void) { return &mcAnnotationClicked; }
bool CCodeEditor::HasAnnotations(void) const { return maszAnnotations.NumElements() > 0; }
CGutterIconClickEvent* CCodeEditor::GetIconClickEvent(void) { return &mcIconClicked; }
size CCodeEditor::NumIconColumns(void) const { return muiIconColumns; }
bool CCodeEditor::HasGlyphColumn(void) const { return mbGlyphColumn; }
size CCodeEditor::NumChangeBars(void) const { return masChangeBars.NumElements(); }
SCodeEditorChangeBar* CCodeEditor::GetChangeBar(size uiIndex) { return masChangeBars.SafeGet(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// A press that came to the code editor (it focussed it) gives the focus to
// the code, so what is typed goes there.  A press on a line's number
// selects the line and drags by lines from it; the glyph, mark and change
// bar columns call their click events with the line.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClickAction(SComponentInputEvent* psEvent)
{
	SInt32Vec2	sIcon;
	size		uiLine;

	mpWindow->GetFocus()->SetFocus(mpTextArea);

	switch (FindGutterColumn(psEvent->x, psEvent->y, &uiLine))
	{
	case CEGC_Glyph:
		mcGlyphClicked.Call(this, uiLine);
		break;
	case CEGC_Icon:
		sIcon.Init((int32)FindIconColumn(muiClickedColumn), (int32)uiLine);
		mcIconClicked.Call(this, sIcon);
		break;
	case CEGC_ChangeBar:
		mcChangeBarClicked.Call(this, uiLine);
		break;
	case CEGC_Annotation:
		mcAnnotationClicked.Call(this, uiLine);
		break;
	case CEGC_Mark:
		mcGutterClicked.Call(this, uiLine);
		break;
	case CEGC_Number:
	case CEGC_Note:
		StartLineDrag(psEvent, false);
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shift or control press that came to the code editor: on a line's
// number it extends the code's selection to the whole line.  Elsewhere it
// only gives the code the focus.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::StartDragSelectAction(SComponentInputEvent* psEvent)
{
	size	uiLine;

	mpWindow->GetFocus()->SetFocus(mpTextArea);
	if (FindGutterColumn(psEvent->x, psEvent->y, &uiLine) == CEGC_Number)
	{
		StartLineDrag(psEvent, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The code's text area, which has the focus, drags by lines from the
// press.  The drag that came to the code editor is stopped for it.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::StartLineDrag(SComponentInputEvent* psEvent, bool bExtend)
{
	int32	x;
	int32	y;

	x = GetPosition().x + psEvent->x - mpTextArea->GetPosition().x;
	y = GetPosition().y + psEvent->y - mpTextArea->GetPosition().y;
	mpTextArea->StartLineDrag(x, y, bExtend);
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's column the press at x, y (relative to the code editor) is
// in, and the line it is next to.  The gutter's rows are the code's, and
// so are its lines.  The first two columns are the glyphs' when there
// are glyphs, then the icons' columns, then the marks', the number and
// last the change bars'.  Past a row's end is its last column.
//
//////////////////////////////////////////////////////////////////////////
ECodeEditorGutterColumn CCodeEditor::FindGutterColumn(int32 x, int32 y, size* puiLine)
{
	size	uiPosition;
	size	uiColumn;
	size	uiBarColumn;
	bool	bCharacter;

	//The press is relative to the code editor; the gutter can be scrolled along it.
	*puiLine = 0;
	x += GetPosition().x;
	y += GetPosition().y;
	if (!mpGutter->IsPointIn(x, y))
	{
		return CEGC_None;
	}

	uiBarColumn = GetMarkColumn() + 1 + CountDigits(mpTextArea->NumLines());
	bCharacter = mpGutter->FindCharacterAt(x - mpGutter->GetPosition().x, y - mpGutter->GetPosition().y, &uiPosition);
	*puiLine = mpGutter->FindLine(uiPosition);
	uiColumn = bCharacter ? uiPosition - mpGutter->GetLineStart(*puiLine) : uiBarColumn;

	muiClickedColumn = uiColumn;
	if (mbGlyphColumn && (uiColumn < CODE_EDITOR_GLYPH_WIDTH))
	{
		return CEGC_Glyph;
	}
	if (uiColumn < GetAnnotationColumn())
	{
		return CEGC_Icon;
	}
	if (uiColumn < GetMarkColumn())
	{
		return CEGC_Annotation;
	}
	if (uiColumn == GetMarkColumn())
	{
		return CEGC_Mark;
	}
	if ((muiNoteWidth > 0) && bCharacter && (uiColumn > uiBarColumn))
	{
		return CEGC_Note;
	}
	if ((uiColumn >= uiBarColumn) && IsChangeBarAt(*puiLine))
	{
		return CEGC_ChangeBar;
	}
	return CEGC_Number;
}


//////////////////////////////////////////////////////////////////////////
//
// pcRect (in the window) is shown right of the gutter, which is over the
// code's left when it is scrolled sideways.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ScrollToShow(CInt32Rect* pcRect)
{
	CInt32Rect	cRect;

	cRect.Init(pcRect);
	cRect.msTopLeft.x -= mpGutter->GetActualSize().x;
	CContainer::ScrollToShow(&cRect);
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's background and the gutter are the last children, so they
// are drawn over line components added since.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::BringGutterToFront(void)
{
	RemoveComponent(mpGutter);
	RemoveComponent(mpGutterBackground);
	AddComponent(mpGutterBackground);
	AddComponent(mpGutter);
}


//////////////////////////////////////////////////////////////////////////
//
// Called when the gutter is pressed, with the code editor and the line
// the press was next to:
// pEditor->GetGutterClickEvent()->Add(this, &CMyContent::LineChosen).
//
//////////////////////////////////////////////////////////////////////////
CGutterClickEvent* CCodeEditor::GetGutterClickEvent(void)
{
	return &mcGutterClicked;
}


//////////////////////////////////////////////////////////////////////////
//
// Called with the code editor when it catches up with an edit to the
// code, before its line components and gutter are updated.
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CCodeEditor>* CCodeEditor::GetChangeEvent(void)
{
	return &mcChanged;
}


Ptr<CTextArea> CCodeEditor::GetTextArea(void) const { return mpTextArea; }
Ptr<CTextArea> CCodeEditor::GetGutter(void) const { return mpGutter; }


//////////////////////////////////////////////////////////////////////////
//
// The gutter's context menu, opened by the right button anywhere in it,
// apart from the code's; NULL for none.  Its opener (CMenuContainer::
// GetOpener, while its opening event is called) is the gutter.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetGutterContextMenu(Ptr<CMenuContainer> pMenu)
{
	mpGutter->SetContextMenu(pMenu);
}


//////////////////////////////////////////////////////////////////////////
//
// The right button on the gutter, which can't have the keys, so the
// press focussed the code editor: the code is given them, as a left
// press gives them, and the gutter's context menu opens at the pointer,
// giving them back to the code when it closes.  The caret stays where it
// is.  Without a gutter menu, or elsewhere, the press goes on to the
// editor's parents.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::GutterMenuAction(SComponentInputEvent* psEvent)
{
	size	uiLine;

	if (mpGutter->GetContextMenu().IsNull() || (FindGutterColumn(psEvent->x, psEvent->y, &uiLine) == CEGC_None))
	{
		psEvent->bPass = true;
		return;
	}
	mpWindow->GetFocus()->SetFocus(mpTextArea);
	mpGutter->OpenContextMenu(SInt32Vec2(GetPosition().x + psEvent->x, GetPosition().y + psEvent->y));
}


//////////////////////////////////////////////////////////////////////////
//
// The line, from 0, of the gutter's row under the window's pointer: the
// line a gutter context menu opening now is for.  False if the pointer
// isn't over the gutter.
//
//////////////////////////////////////////////////////////////////////////
bool CCodeEditor::FindPointerLine(size* puiLine)
{
	return FindPointerColumn(puiLine) != CEGC_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter's column under the window's pointer, and the line, from 0,
// of its row.  CEGC_None if the pointer isn't over the gutter.
//
//////////////////////////////////////////////////////////////////////////
ECodeEditorGutterColumn CCodeEditor::FindPointerColumn(size* puiLine)
{
	SInt32Vec2	sPointer;

	sPointer = mpWindow->GetFocus()->GetPointer();
	return FindGutterColumn(sPointer.x - GetPosition().x, sPointer.y - GetPosition().y, puiLine);
}
size CCodeEditor::NumLineComponents(void) { return maLineComponents.NumElements(); }
Ptr<CComponent> CCodeEditor::GetLineComponent(size uiIndex) { return maLineComponents.Get(uiIndex); }



//////////////////////////////////////////////////////////////////////////
//
// Line uiLine's annotation, szText (NULL for none), with szTip as its
// tool tip (NULL for none), on sBackground (0 for the gutter's).  The
// column is there from the first annotation set, even an empty one.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetLineAnnotation(size uiLine, const char* szText, const char* szTip, ARGB32 sBackground)
{
	if (szText == NULL)
	{
		szText = "";
	}
	if (szTip == NULL)
	{
		szTip = "";
	}
	while (maszAnnotations.NumElements() <= uiLine)
	{
		maszAnnotations.Add("");
		maszAnnotationTips.Add("");
		masAnnotationBackgrounds.Add(0);
	}
	maszAnnotationTips.Get(uiLine)->Set(szTip);
	if (maszAnnotations.Get(uiLine)->Equals(szText) && (masAnnotationBackgrounds.GetValue(uiLine) == sBackground) && (muiAnnotationWidth > 0))
	{
		return;
	}
	maszAnnotations.Get(uiLine)->Set(szText);
	masAnnotationBackgrounds.SetValue(uiLine, sBackground);
	mbMarksChanged = true;
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Line uiLine's annotation, "" for none.
//
//////////////////////////////////////////////////////////////////////////
const char* CCodeEditor::GetLineAnnotation(size uiLine)
{
	if (uiLine >= maszAnnotations.NumElements())
	{
		return "";
	}
	return maszAnnotations.GetText(uiLine);
}


//////////////////////////////////////////////////////////////////////////
//
// Every line's annotation goes, and with them the column.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::ClearAnnotations(void)
{
	if (maszAnnotations.NumElements() > 0)
	{
		maszAnnotations.ReInit();
		maszAnnotationTips.ReInit();
		masAnnotationBackgrounds.ReInit();
		mbMarksChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::SetAnnotationColour(ARGB32 sColour)
{
	if (msAnnotationColour != sColour)
	{
		msAnnotationColour = sColour;
		mbChangeBarsChanged = true;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The annotations' column: the longest and a space after it, 0 if no
// line has one.
//
//////////////////////////////////////////////////////////////////////////
size CCodeEditor::GetAnnotationWidth(void)
{
	size	i;
	size	uiWidth;

	if (maszAnnotations.NumElements() == 0)
	{
		return 0;
	}
	uiWidth = 0;
	for (i = 0; i < maszAnnotations.NumElements(); i++)
	{
		if ((size)maszAnnotations.Get(i)->Length() > uiWidth)
		{
			uiWidth = (size)maszAnnotations.Get(i)->Length();
		}
	}
	return uiWidth + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each annotated line's background across the column, and its text in
// the annotations' colour.
//
//////////////////////////////////////////////////////////////////////////
void CCodeEditor::DrawAnnotations(void)
{
	size	uiLine;
	size	uiStart;
	size	uiLength;
	ARGB32	sBackground;

	for (uiLine = 0; (muiAnnotationWidth > 0) && (uiLine < maszAnnotations.NumElements()) && (uiLine < mpGutter->NumLines()); uiLine++)
	{
		uiStart = mpGutter->GetLineStart(uiLine) + GetAnnotationColumn();
		sBackground = masAnnotationBackgrounds.GetValue(uiLine);
		if (sBackground != 0)
		{
			mpGutter->AddBackground(uiStart, uiStart + muiAnnotationWidth, sBackground);
		}
		uiLength = (size)maszAnnotations.Get(uiLine)->Length();
		if (uiLength > 0)
		{
			mpGutter->AddSpan(uiStart, uiLength, msAnnotationColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tip of the annotation under the window's pointer, as IntelliJ
// IDEA's shows its commit's details.  Another line's is another tip, so
// the tool tips show it afresh as the pointer moves down the column.
//
//////////////////////////////////////////////////////////////////////////
bool CCodeEditor::GetToolTip(CChars* pszDest)
{
	size	uiLine;

	if (CContainer::GetToolTip(pszDest))
	{
		return true;
	}
	if ((maszAnnotations.NumElements() == 0) || mpWindow.IsNull() || mpWindow->GetFocus().IsNull())
	{
		return false;
	}
	if (FindPointerColumn(&uiLine) != CEGC_Annotation)
	{
		return false;
	}
	if ((uiLine >= maszAnnotationTips.NumElements()) || maszAnnotationTips.Get(uiLine)->Empty())
	{
		return false;
	}
	pszDest->Append(maszAnnotationTips.Get(uiLine));
	return true;
}

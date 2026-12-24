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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourFormat.h"
#include "Window.h"
#include "FillContainer.h"
#include "DiffView.h"


//////////////////////////////////////////////////////////////////////////
//
// The titles are in pTitleFont and the texts in pFamily.  psColours NULL
// is the theme's (SDiffViewColours::Init).
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, SDiffViewColours* psColours)
{
	PreInit();

	CGridContainer::Init(pWindow);
	if (psColours)
	{
		memcpy(&msColours, psColours, sizeof(SDiffViewColours));
	}
	else
	{
		msColours.Init(&pTheme);
	}
	mcDiff.Init("");
	mcProducer.Init();
	mcMapper.Init(&mcDiff);
	mbScrollToBlock = false;
	muiScrollBlock = 0;
	muiCurrentBlock = DIFF_VIEW_NO_BLOCK;

	OTMallocHeld<CDiffPanes>(mpPanes, pWindow, pTheme, pTitleFont, pFamily, 2, msColours.sDivider);
	mpPanes->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpPanes->GetScrollEvent()->Add(this, &CDiffView::PaneScrolled);

	mpToolbar = CreateToolbar(pWindow, pTheme);
	AddComponent(mpToolbar, 0, 0, 1, 1, 1, 0);
	AddComponent(mpPanes, 0, 1, 1, 1, 1, 1);

	AddInputAction(CIC_NextDifference, this, &CDiffView::DifferenceAction);
	AddInputAction(CIC_PreviousDifference, this, &CDiffView::DifferenceAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpPanes);
	U_Data(SDiffViewColours, msColours);
	U_Unknown(CSimpleTextDiff, mcDiff);
	U_Unknown(CTextDiffProducer, mcProducer);
	U_Unknown(CTextDiffLineMapper, mcMapper);
	U_Bool(mbScrollToBlock);
	U_LSize(muiScrollBlock);
	U_LSize(muiCurrentBlock);
	M_Pointer(mpToolbar);
	M_Pointer(mpPreviousButton);
	M_Pointer(mpNextButton);
	M_Pointer(mpWhitespaceBox);
	M_Pointer(mpHighlightBox);
	M_Pointer(mpCountLabel);
	M_Pointer(mpCountBox);
}


//////////////////////////////////////////////////////////////////////////
//
// The panes' scroll event and the toolbar's events don't hold the view,
// so it takes its functions off them.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::Free(void)
{
	if (mpPanes.IsNotNull())
	{
		mpPanes->GetScrollEvent()->Remove(this);
	}
	if (mpPreviousButton.IsNotNull())
	{
		mpPreviousButton->GetClickEvent()->Remove(this);
	}
	if (mpNextButton.IsNotNull())
	{
		mpNextButton->GetClickEvent()->Remove(this);
	}
	if (mpWhitespaceBox.IsNotNull())
	{
		mpWhitespaceBox->GetSelectionEvent()->Remove(this);
	}
	if (mpHighlightBox.IsNotNull())
	{
		mpHighlightBox->GetSelectionEvent()->Remove(this);
	}
	mcMapper.Kill();
	mcProducer.Kill();
	mcDiff.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The old text (szText1) on the left and the new on the right.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::ShowTexts(const char* szTitle1, const char* szText1, const char* szTitle2, const char* szText2)
{
	mcProducer.ProduceFromText(&mcDiff, szTitle1, szText1, szTitle2, szText2);
	Update();
	ScrollToBlock(0);
}


//////////////////////////////////////////////////////////////////////////
//
// The file names are the titles.  False if either couldn't be read (it is
// shown empty).
//
//////////////////////////////////////////////////////////////////////////
bool CDiffView::ShowFiles(const char* szFilename1, const char* szFilename2)
{
	bool	bResult;

	bResult = mcProducer.ProduceFromFiles(&mcDiff, szFilename1, szFilename2);
	Update();
	ScrollToBlock(0);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::SetWhitespace(ETextDiffWhitespace eWhitespace)
{
	mcProducer.SetWhitespace(eWhitespace);
	mcProducer.Produce(&mcDiff);
	Update();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::SetHighlight(ETextDiffHighlight eHighlight)
{
	mcProducer.SetHighlight(eHighlight);
	mcProducer.Produce(&mcDiff);
	Update();
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the diff as it is now: each side's text and title, then each
// block's colours.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::Update(void)
{
	lsize	uiBlock;

	ShowSide(TDS_Left);
	ShowSide(TDS_Right);
	for (uiBlock = 0; uiBlock < mcDiff.NumBlocks(); uiBlock++)
	{
		ShowBlock(mcDiff.GetBlock(uiBlock));
	}
	mpPanes->ForgetScrolls();
	mbScrollToBlock = false;
	muiCurrentBlock = DIFF_VIEW_NO_BLOCK;
	UpdateToolbar();
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The side's lines joined with line feeds, whatever ended them, so the
// text area's line n is the content's line n.  Text that hasn't changed
// is kept, with its spans (syntax highlighting), and only its colours for
// the diff are cleared.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::ShowSide(ETextDiffSide eSide)
{
	CTextContent*	pcContent;
	CChars			szText;
	lsize			uiLine;
	Ptr<CTextArea>	pTextArea;

	pcContent = GetContent(eSide);
	szText.Init();
	for (uiLine = 0; uiLine < pcContent->NumLines(); uiLine++)
	{
		if (uiLine > 0)
		{
			szText.Append('\n');
		}
		szText.Append(pcContent->GetLineText(uiLine), (size)pcContent->GetLineLength(uiLine));
	}
	pTextArea = GetEditor(eSide)->GetTextArea();
	if (!szText.Equals(pTextArea->GetText()))
	{
		pTextArea->SetText(szText.Text());
	}
	mpPanes->ClearBands(eSide);
	GetTitle(eSide)->SetText(pcContent->GetTitle());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The block's lines on each side (a band, or a thin line where they would
// be on a side that has none), and the characters that changed in it.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::ShowBlock(STextDiffBlock* psBlock)
{
	ETextDiffBlockType	eType;
	lsize				uiFragment;
	STextDiffFragment*	psFragment;
	ARGB32				sChanges;

	eType = psBlock->GetType();
	sChanges = msColours.GetChanges(eType);
	mpPanes->AddBand(TDS_Left, psBlock->uiStartLine1, psBlock->uiEndLine1, msColours.GetLines(eType), sChanges);
	mpPanes->AddBand(TDS_Right, psBlock->uiStartLine2, psBlock->uiEndLine2, msColours.GetLines(eType), sChanges);

	for (uiFragment = 0; uiFragment < psBlock->uiNumFragments; uiFragment++)
	{
		psFragment = mcDiff.GetFragment(psBlock, uiFragment);
		if (psFragment->uiEnd1 > psFragment->uiStart1)
		{
			GetEditor(TDS_Left)->GetTextArea()->AddBackground(MapOffset(TDS_Left, psFragment->uiStart1), MapOffset(TDS_Left, psFragment->uiEnd1), sChanges);
		}
		if (psFragment->uiEnd2 > psFragment->uiStart2)
		{
			GetEditor(TDS_Right)->GetTextArea()->AddBackground(MapOffset(TDS_Right, psFragment->uiStart2), MapOffset(TDS_Right, psFragment->uiEnd2), sChanges);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The text area's position of an offset in the side's content.  An
// offset in a line's separator is at its line feed in the text area
// (which the last line hasn't).
//
//////////////////////////////////////////////////////////////////////////
size CDiffView::MapOffset(ETextDiffSide eSide, lsize uiOffset)
{
	CTextContent*	pcContent;
	lsize			uiLine;
	lsize			uiColumn;
	lsize			uiMaximum;

	pcContent = GetContent(eSide);
	if (pcContent->NumLines() == 0)
	{
		return 0;
	}
	uiLine = pcContent->FindLine(uiOffset);
	uiColumn = uiOffset - pcContent->GetLineStart(uiLine);
	uiMaximum = pcContent->GetLineLength(uiLine);
	if ((uiLine + 1 < pcContent->NumLines()) && (pcContent->GetLineSeparator(uiLine) != TLS_None))
	{
		uiMaximum++;
	}
	if (uiColumn > uiMaximum)
	{
		uiColumn = uiMaximum;
	}
	return GetEditor(eSide)->GetTextArea()->GetLineStart((size)uiLine) + (size)uiColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines of the side scrolled are mapped to the other side, then the
// shapes on the divider follow the sides.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	CGridContainer::Layout(sPosition, sAreaSize);
	if (mbScrollToBlock && mpPanes->IsLaidOut())
	{
		ScrollToBlockNow();
	}
	UpdateDivider();
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolls both sides to the block uiBlock when the view is next laid out
// (when the sides' heights are known): its first lines a quarter of the
// way down each side.  False if there is no such block.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffView::ScrollToBlock(lsize uiBlock)
{
	if (uiBlock >= mcDiff.NumBlocks())
	{
		return false;
	}
	mbScrollToBlock = true;
	muiScrollBlock = uiBlock;
	muiCurrentBlock = uiBlock;
	LayoutChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each side is scrolled itself, rather than one following the other: a
// block with no lines on one side would put that side after the block's
// lines on the other.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::ScrollToBlockNow(void)
{
	STextDiffBlock*	psBlock;
	int32			x;

	//The diff may have been made again since it was asked for.
	mbScrollToBlock = false;
	if (muiScrollBlock >= mcDiff.NumBlocks())
	{
		return;
	}
	psBlock = mcDiff.GetBlock(muiScrollBlock);
	x = GetPane(TDS_Left)->GetScrollPosition().x;
	mpPanes->ScrollToRow(TDS_Left, x, psBlock->uiStartLine1);
	mpPanes->ScrollToRow(TDS_Right, x, psBlock->uiStartLine2);
}


//////////////////////////////////////////////////////////////////////////
//
// A side scrolled by the user (the panes leave out the scrolls the view
// gave them): the other side is scrolled to match.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::PaneScrolled(CDiffPanes*, size uiPane)
{
	//The next difference is found from where the sides are now.
	muiCurrentBlock = DIFF_VIEW_NO_BLOCK;
	ScrollToMatch((ETextDiffSide)uiPane);
}


//////////////////////////////////////////////////////////////////////////
//
// The other side is scrolled to put the line mapped from the middle of
// eFrom at its middle, and sideways as far as eFrom is.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::ScrollToMatch(ETextDiffSide eFrom)
{
	ETextDiffSide	eTo;

	eTo = (eFrom == TDS_Left) ? TDS_Right : TDS_Left;
	mpPanes->ScrollToMiddle(eTo, GetPane(eFrom)->GetScrollPosition().x, mcMapper.TransferLine(eFrom, GetMiddleLine(eFrom)));
}


//////////////////////////////////////////////////////////////////////////
//
// The fractional line at the vertical middle of the side's view.  Rows
// are all the font's height: the code isn't wrapped.
//
//////////////////////////////////////////////////////////////////////////
float64 CDiffView::GetMiddleLine(ETextDiffSide eSide)
{
	return mpPanes->GetMiddleRow(eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Each block is a shape joining its rows on the left to its rows on the
// right; the panes draw those that can be seen, as the sides are scrolled
// now.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::UpdateDivider(void)
{
	CArrayDiffDividerRows	asRows;
	STextDiffBlock*			psBlock;
	ETextDiffBlockType		eType;
	lsize					uiBlock;

	asRows.Init();
	for (uiBlock = 0; uiBlock < mcDiff.NumBlocks(); uiBlock++)
	{
		psBlock = mcDiff.GetBlock(uiBlock);
		eType = psBlock->GetType();
		asRows.Add()->Init(psBlock->uiStartLine1, psBlock->uiEndLine1, psBlock->uiStartLine2, psBlock->uiEndLine2, msColours.GetShape(eType), msColours.GetOutline(eType));
	}
	mpPanes->SetDividerRows(0, &asRows);
	asRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// New texts for the sides, as when one is edited: the titles stay, and
// the sides stay where they are scrolled.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::SetTexts(const char* szText1, const char* szText2)
{
	CChars	szTitle1;
	CChars	szTitle2;

	szTitle1.Init(mcDiff.GetContent1()->GetTitle());
	szTitle2.Init(mcDiff.GetContent2()->GetTitle());
	mcProducer.ProduceFromText(&mcDiff, szTitle1.Text(), szText1, szTitle2.Text(), szText2);
	szTitle2.Kill();
	szTitle1.Kill();
	Update();
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolls to the difference after the one scrolled to last, or after the
// line a quarter of the way down the left side once the user has
// scrolled.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffView::NextDifference(void)
{
	lsize	uiBlock;
	float64	fFocus;

	if (muiCurrentBlock != DIFF_VIEW_NO_BLOCK)
	{
		return ScrollToBlock(muiCurrentBlock + 1);
	}

	fFocus = mpPanes->GetFocusRow(TDS_Left);
	for (uiBlock = 0; uiBlock < mcDiff.NumBlocks(); uiBlock++)
	{
		if ((float64)mcDiff.GetBlock(uiBlock)->uiStartLine1 > fFocus)
		{
			return ScrollToBlock(uiBlock);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As NextDifference, the one before.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffView::PreviousDifference(void)
{
	lsize	uiBlock;
	float64	fFocus;

	if (muiCurrentBlock != DIFF_VIEW_NO_BLOCK)
	{
		if (muiCurrentBlock == 0)
		{
			return false;
		}
		return ScrollToBlock(muiCurrentBlock - 1);
	}

	fFocus = mpPanes->GetFocusRow(TDS_Left);
	for (uiBlock = mcDiff.NumBlocks(); uiBlock > 0; uiBlock--)
	{
		if ((float64)mcDiff.GetBlock(uiBlock - 1)->uiStartLine1 < fFocus)
		{
			return ScrollToBlock(uiBlock - 1);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar: previous and next difference, whitespace, highlighting,
// and (at the right) how many differences there are.  In a narrow view
// the space before the count and then the count give way (they are the
// weighted columns) before the buttons and combo boxes are squeezed; the
// count is in a container of its own so it is cut off, not drawn over
// the combo boxes.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CDiffView::CreateToolbar(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	Ptr<CGridContainer>		pToolbar;
	Ptr<CFillContainer>		pGap;
	Ptr<CFillContainer>		pSpace;

	pToolbar = OTMalloc<CGridContainer>(pWindow);
	pToolbar->SetDesiredSize(-1, DIFF_VIEW_TOOLBAR_HEIGHT);
	pToolbar->SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CButton>(mpPreviousButton, pWindow, pTheme, BL_Flat, pTheme->GetImage(TI_PreviousArrow), "");
	mpPreviousButton->SetAlignment(CSH_Left, CSV_Center);
	mpPreviousButton->GetClickEvent()->Add(this, &CDiffView::PreviousClicked);
	OTMallocHeld<CButton>(mpNextButton, pWindow, pTheme, BL_Flat, pTheme->GetImage(TI_NextArrow), "");
	mpNextButton->SetAlignment(CSH_Left, CSV_Center);
	mpNextButton->GetClickEvent()->Add(this, &CDiffView::NextClicked);

	OTMallocHeld<CComboBox>(mpWhitespaceBox, pWindow, pTheme);
	mpWhitespaceBox->AddItem("Do not ignore");
	mpWhitespaceBox->AddItem("Trim whitespaces");
	mpWhitespaceBox->AddItem("Ignore whitespaces");
	mpWhitespaceBox->Select(TDW_Default);
	mpWhitespaceBox->SetAlignment(CSH_Left, CSV_Center);
	mpWhitespaceBox->GetSelectionEvent()->Add(this, &CDiffView::WhitespaceChosen);
	OTMallocHeld<CComboBox>(mpHighlightBox, pWindow, pTheme);
	mpHighlightBox->AddItem("Highlight lines");
	mpHighlightBox->AddItem("Highlight words");
	mpHighlightBox->AddItem("Highlight characters");
	mpHighlightBox->Select(TDH_Words);
	mpHighlightBox->SetAlignment(CSH_Left, CSV_Center);
	mpHighlightBox->GetSelectionEvent()->Add(this, &CDiffView::HighlightChosen);

	OTMallocHeld<CLabel>(mpCountLabel, pWindow, pTheme->GetFont(), "No differences");
	mpCountLabel->SetAlignment(CSH_Right, CSV_Center);

	pToolbar->AddComponent(mpPreviousButton, 0, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpNextButton, 1, 0, 1, 1, 0, 1);
	pGap = OTMalloc<CFillContainer>(pWindow);
	pGap->SetDesiredSize(8, 1);
	pToolbar->AddComponent(pGap, 2, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpWhitespaceBox, 3, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpHighlightBox, 4, 0, 1, 1, 0, 1);
	pSpace = OTMalloc<CFillContainer>(pWindow);
	pSpace->SetDesiredSize(1, 1);
	pToolbar->AddComponent(pSpace, 5, 0, 1, 1, 1, 1);
	OTMallocHeld<CFillContainer>(mpCountBox, pWindow);
	mpCountBox->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpCountBox->AddComponent(mpCountLabel);
	mpCountBox->SetDesiredSize(mpCountLabel->GetDesiredSize().x, 1);
	pToolbar->AddComponent(mpCountBox, 6, 0, 1, 1, 1, 1);
	pGap = OTMalloc<CFillContainer>(pWindow);
	pGap->SetDesiredSize(8, 1);
	pToolbar->AddComponent(pGap, 7, 0, 1, 1, 0, 1);
	return pToolbar;
}


//////////////////////////////////////////////////////////////////////////
//
// How many differences, and the policies the diff was made with.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::UpdateToolbar(void)
{
	CChars	szCount;
	lsize	uiBlocks;

	uiBlocks = mcDiff.NumBlocks();
	szCount.Init();
	if (uiBlocks == 0)
	{
		szCount.Append("No differences");
	}
	else
	{
		szCount.Append((uint32)uiBlocks);
		szCount.Append((uiBlocks == 1) ? " difference" : " differences");
	}
	if (!szCount.Equals(mpCountLabel->GetText()))
	{
		mpCountLabel->SetText(szCount.Text());

		//A container in a grid has no size of its own.
		mpCountBox->SetDesiredSize(mpCountLabel->GetDesiredSize().x, 1);
	}
	szCount.Kill();

	mpWhitespaceBox->Select(mcDiff.GetWhitespace());
	mpHighlightBox->Select(mcDiff.GetHighlight());
}


//////////////////////////////////////////////////////////////////////////
//
// F7 and Shift+F7, from wherever the focus is in the view.
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::DifferenceAction(SComponentInputEvent* psEvent)
{
	if (psEvent->eCommand == CIC_NextDifference)
	{
		NextDifference();
	}
	else
	{
		PreviousDifference();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::WhitespaceChosen(void)
{
	if (mpWhitespaceBox->GetSelected() >= 0)
	{
		SetWhitespace((ETextDiffWhitespace)mpWhitespaceBox->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffView::HighlightChosen(void)
{
	if (mpHighlightBox->GetSelected() >= 0)
	{
		SetHighlight((ETextDiffHighlight)mpHighlightBox->GetSelected());
	}
}


void CDiffView::PreviousClicked(void) { PreviousDifference(); }
void CDiffView::NextClicked(void) { NextDifference(); }
lsize CDiffView::GetCurrentBlock(void) const { return muiCurrentBlock; }
Ptr<CButton> CDiffView::GetPreviousButton(void) const { return mpPreviousButton; }
Ptr<CButton> CDiffView::GetNextButton(void) const { return mpNextButton; }
Ptr<CComboBox> CDiffView::GetWhitespaceBox(void) const { return mpWhitespaceBox; }
Ptr<CComboBox> CDiffView::GetHighlightBox(void) const { return mpHighlightBox; }
Ptr<CLabel> CDiffView::GetCountLabel(void) const { return mpCountLabel; }
CSimpleTextDiff* CDiffView::GetDiff(void) { return &mcDiff; }
const CTextDiffProducer* CDiffView::GetProducer(void) const { return &mcProducer; }
CTextContent* CDiffView::GetContent(ETextDiffSide eSide) { return (eSide == TDS_Left) ? mcDiff.GetContent1() : mcDiff.GetContent2(); }
Ptr<CCodeEditor> CDiffView::GetEditor(ETextDiffSide eSide) { return mpPanes->GetEditor(eSide); }
Ptr<CScrollPane> CDiffView::GetPane(ETextDiffSide eSide) { return mpPanes->GetPane(eSide); }
Ptr<CLabel> CDiffView::GetTitle(ETextDiffSide eSide) { return mpPanes->GetTitle(eSide); }
Ptr<CDiffDividerDraw> CDiffView::GetDividerDraw(void) { return mpPanes->GetDividerDraw(0); }
Ptr<CDiffPanes> CDiffView::GetPanes(void) const { return mpPanes; }


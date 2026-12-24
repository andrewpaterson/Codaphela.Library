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
#include <math.h>
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "Window.h"
#include "JewelImageGenerator.h"
#include "MergeView.h"


//////////////////////////////////////////////////////////////////////////
//
// The pane of a view's three that shows a side.
//
//////////////////////////////////////////////////////////////////////////
size GetTextMergeSidePane(ETextMergeSide eSide)
{
	return (eSide == TMS_Left) ? TMP_Left : TMP_Right;
}


//////////////////////////////////////////////////////////////////////////
//
// The titles are in pTitleFont and the texts in pFamily.  psColours NULL
// is the theme's (SMergeViewColours::Init).
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, SMergeViewColours* psColours)
{
	PreInit();

	CGridContainer::Init(pWindow);
	if (psColours)
	{
		memcpy(&msColours, psColours, sizeof(SMergeViewColours));
	}
	else
	{
		msColours.Init(&pTheme);
	}
	mcMerge.Init();
	mcProducer.Init();
	mcEdit.Init();
	mcWords.Init(TDW_Default, TDH_Words);
	macWords.Init();
	mbMergesEdit = false;
	muiFirstUndoId = 0;
	mbScrollToChange = false;
	muiScrollChange = 0;
	muiCurrentChange = MERGE_VIEW_NO_CHANGE;
	muiMenuChange = MERGE_VIEW_NO_CHANGE;
	mcChanged.Init();

	OTMallocHeld<CDiffPanes>(mpPanes, pWindow, pTheme, pTitleFont, pFamily, 3, msColours.sDiff.sDivider);
	mpPanes->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpPanes->SetEditable(TMP_Result, true);
	mpPanes->GetScrollEvent()->Add(this, &CMergeView::PaneScrolled);
	GetResultArea()->AddDocumentListener(this);
	GetResultArea()->GetUndoEvent()->Add(this, &CMergeView::ResultUndoChanged);
	//A press goes to the component under the pointer only if it can have the focus.
	mpPanes->GetDivider(TMS_Left)->SetCanGetFocus(true);
	mpPanes->GetDivider(TMS_Left)->AddInputAction(CIC_ActivateComponent, this, &CMergeView::LeftDividerPressed);
	mpPanes->GetDivider(TMS_Right)->SetCanGetFocus(true);
	mpPanes->GetDivider(TMS_Right)->AddInputAction(CIC_ActivateComponent, this, &CMergeView::RightDividerPressed);
	mpLeftMenu = CreateConflictMenu(pTheme, TMS_Left);
	mpRightMenu = CreateConflictMenu(pTheme, TMS_Right);

	mpToolbar = CreateToolbar(pWindow, pTheme);
	AddComponent(mpToolbar, 0, 0, 1, 1, 1, 0);
	AddComponent(mpPanes, 0, 1, 1, 1, 1, 1);

	AddInputAction(CIC_NextDifference, this, &CMergeView::DifferenceAction);
	AddInputAction(CIC_PreviousDifference, this, &CMergeView::DifferenceAction);
	AddInputAction(CIC_AcceptLeftChange, this, &CMergeView::ChangeAction);
	AddInputAction(CIC_AcceptRightChange, this, &CMergeView::ChangeAction);
	AddInputAction(CIC_IgnoreLeftChange, this, &CMergeView::ChangeAction);
	AddInputAction(CIC_IgnoreRightChange, this, &CMergeView::ChangeAction);
	UpdateToolbar();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::Class(void)
{
	CGridContainer::Class();
	M_Pointer(mpPanes);
	U_Data(SMergeViewColours, msColours);
	U_Unknown(CTextMerge, mcMerge);
	U_Unknown(CTextMergeProducer, mcProducer);
	U_Unknown(CTextMergeEdit, mcEdit);
	U_Unknown(CTextComparison, mcWords);
	U_Unknown(CArrayDiffRange, macWords);
	U_Bool(mbMergesEdit);
	U_Size(muiFirstUndoId);
	U_Bool(mbScrollToChange);
	U_LSize(muiScrollChange);
	U_LSize(muiCurrentChange);
	U_LSize(muiMenuChange);
	M_Pointer(mpToolbar);
	M_Pointer(mpPreviousButton);
	M_Pointer(mpNextButton);
	M_Pointer(mpApplyLeftButton);
	M_Pointer(mpApplyAllButton);
	M_Pointer(mpApplyRightButton);
	M_Pointer(mpResolveSimpleButton);
	M_Pointer(mpCountLabel);
	M_Pointer(mpCountBox);
	M_Pointer(mpLeftMenu);
	M_Pointer(mpRightMenu);
	U_Unknown(CMergeViewChangeEvent, mcChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// The events of what the view holds don't hold the view, so it takes its
// functions off them, and stops listening to the result's text.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::Free(void)
{
	if (mpPanes.IsNotNull())
	{
		mpPanes->GetScrollEvent()->Remove(this);
		GetResultArea()->RemoveDocumentListener(this);
		GetResultArea()->GetUndoEvent()->Remove(this);
	}
	RemoveButtonClick(mpPreviousButton);
	RemoveButtonClick(mpNextButton);
	RemoveButtonClick(mpApplyLeftButton);
	RemoveButtonClick(mpApplyAllButton);
	RemoveButtonClick(mpApplyRightButton);
	RemoveButtonClick(mpResolveSimpleButton);
	RemoveMenuClicks(mpLeftMenu);
	RemoveMenuClicks(mpRightMenu);

	mcChanged.Kill();
	macWords.Kill();
	mcWords.Kill();
	mcEdit.Kill();
	mcProducer.Kill();
	mcMerge.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::RemoveButtonClick(Ptr<CButton> pButton)
{
	if (pButton.IsNotNull())
	{
		pButton->GetClickEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::RemoveMenuClicks(Ptr<CMenuContainer> pMenu)
{
	size	i;

	if (pMenu.IsNotNull())
	{
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			pMenu->GetItem(i)->GetClickEvent()->Remove(this);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the merge of the three texts and shows it: the left and the
// right in the panes either side of the result, which is the base.  A
// text is its bytes, as many as its length says: a text that is missing (a
// file both sides added has no base, and one a side deleted hasn't that
// side) is given as none.  The result's undo history starts here.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShowTexts(const char* szLeftTitle, const char* szLeft, lsize uiLeftLength, const char* szResultTitle, const char* szBase, lsize uiBaseLength, const char* szRightTitle, const char* szRight, lsize uiRightLength)
{
	mcProducer.Produce(&mcMerge, szLeft, uiLeftLength, szBase, uiBaseLength, szRight, uiRightLength);

	mbMergesEdit = true;
	ShowPane(TMP_Left, szLeftTitle, mcMerge.GetText(TMT_Left));
	ShowPane(TMP_Result, szResultTitle, mcMerge.GetText(TMT_Base));
	ShowPane(TMP_Right, szRightTitle, mcMerge.GetText(TMT_Right));
	mbMergesEdit = false;

	muiFirstUndoId = GetResultArea()->GetUndoId();
	mcMerge.KeepFirstState(muiFirstUndoId);
	mpPanes->ForgetScrolls();
	mbScrollToChange = false;
	muiCurrentChange = MERGE_VIEW_NO_CHANGE;
	muiMenuChange = MERGE_VIEW_NO_CHANGE;
	ShowChanges(true);
	ScrollToChange(FindUnresolved(0, true));
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's title and its text, every byte: a carriage return stays in
// its row.  Setting a text area's text starts its undo history again.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShowPane(ETextMergePane ePane, const char* szTitle, CTextRows* pcText)
{
	mpPanes->GetTitle(ePane)->SetText(szTitle);
	mpPanes->GetEditor(ePane)->GetTextArea()->SetText(pcText->Text());
	mpPanes->GetEditor(ePane)->ClearChangeBars();
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the changes as the merge has them now: every band, outline and
// shade is taken off the result, and off the sides too if bSides (typing
// in the result changes nothing of them), and put on again for each
// change.  The dividers follow when the view is laid out.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShowChanges(bool bSides)
{
	lsize				uiChange;
	STextMergeChange*	psChange;

	if (bSides)
	{
		mpPanes->ClearBands(TMP_Left);
		mpPanes->ClearBands(TMP_Right);
	}
	mpPanes->ClearBands(TMP_Result);
	for (uiChange = 0; uiChange < mcMerge.NumChanges(); uiChange++)
	{
		psChange = mcMerge.GetChange(uiChange);
		if (bSides)
		{
			ShowSide(psChange, TMS_Left);
			ShowSide(psChange, TMS_Right);
		}
		ShowResult(psChange);
	}
	UpdateToolbar();
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// A change's rows in the pane of a side that changed it.  While the
// side is waiting they have a band behind them, with the words the side
// changed shaded if it modified the rows.  Once it has been taken or
// ignored they have only a dotted line above and below, as IntelliJ
// IDEA's merge tool draws a side that is resolved.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShowSide(STextMergeChange* psChange, ETextMergeSide eSide)
{
	ETextMergeText	eText;

	if (psChange->aeState[eSide] == TMA_Nothing)
	{
		return;
	}
	eText = GetTextMergeText(eSide);
	if (!psChange->IsWaiting(eSide))
	{
		mpPanes->AddOutline(GetTextMergeSidePane(eSide), psChange->auiStart[eText], psChange->auiEnd[eText], msColours.GetOutline(psChange->aeKind[eSide], psChange->bConflict));
		return;
	}
	mpPanes->AddBand(GetTextMergeSidePane(eSide), psChange->auiStart[eText], psChange->auiEnd[eText], msColours.GetLines(psChange->aeKind[eSide], psChange->bConflict), msColours.GetChanges(psChange->aeKind[eSide], psChange->bConflict));
	if (psChange->aeKind[eSide] == TMK_Modified)
	{
		ShadeWords(psChange, eSide, msColours.GetChanges(psChange->aeKind[eSide], psChange->bConflict));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The words of a side's rows that aren't the base's get a background
// over the band.  Rows longer than a diff compares by word are left.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShadeWords(STextMergeChange* psChange, ETextMergeSide eSide, ARGB32 sColour)
{
	CTextRows*		pcBase;
	CTextRows*		pcSide;
	ETextMergeText	eText;
	lsize			uiBaseLength;
	lsize			uiSideStart;
	lsize			uiSideLength;
	lsize			ui;
	SDiffRange*		psWords;
	Ptr<CTextArea>	pText;

	eText = GetTextMergeText(eSide);
	if ((psChange->NumRows(TMT_Base) == 0) || (psChange->NumRows(eText) == 0))
	{
		return;
	}
	pcBase = mcMerge.GetText(TMT_Base);
	pcSide = mcMerge.GetText(eText);
	uiBaseLength = pcBase->GetRowEnd(psChange->auiEnd[TMT_Base] - 1) - pcBase->GetRowStart(psChange->auiStart[TMT_Base]);
	uiSideStart = pcSide->GetRowStart(psChange->auiStart[eText]);
	uiSideLength = pcSide->GetRowEnd(psChange->auiEnd[eText] - 1) - uiSideStart;
	if ((uiBaseLength > TEXT_DIFF_MAX_REFINE_LENGTH) || (uiSideLength > TEXT_DIFF_MAX_REFINE_LENGTH))
	{
		return;
	}

	macWords.ReInit();
	mcWords.CompareWords(pcBase->GetRow(psChange->auiStart[TMT_Base]), uiBaseLength, pcSide->GetRow(psChange->auiStart[eText]), uiSideLength, &macWords);
	pText = mpPanes->GetEditor(GetTextMergeSidePane(eSide))->GetTextArea();
	for (ui = 0; ui < macWords.NumElements(); ui++)
	{
		psWords = macWords.Get(ui);
		if (psWords->uiEnd2 > psWords->uiStart2)
		{
			pText->AddBackground((size)(uiSideStart + psWords->uiStart2), (size)(uiSideStart + psWords->uiEnd2), sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A band behind a change's rows in the result, or a thin line where it
// is a point: a conflict's colour, or that of what the side that changed
// it did.  A change that is resolved has a dotted line above its rows and
// one below them instead.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ShowResult(STextMergeChange* psChange)
{
	ETextMergeKind	eKind;

	eKind = (psChange->aeState[TMS_Left] != TMA_Nothing) ? psChange->aeKind[TMS_Left] : psChange->aeKind[TMS_Right];
	if (psChange->IsResolved())
	{
		mpPanes->AddOutline(TMP_Result, psChange->uiResultStart, psChange->uiResultEnd, msColours.GetOutline(eKind, psChange->bConflict));
		return;
	}
	mpPanes->AddBand(TMP_Result, psChange->uiResultStart, psChange->uiResultEnd, msColours.GetLines(eKind, psChange->bConflict), msColours.GetChanges(eKind, psChange->bConflict));
}


//////////////////////////////////////////////////////////////////////////
//
// A change that was scrolled to is, now the panes have heights, then the
// dividers' shapes and marks follow the panes as they are scrolled.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	CGridContainer::Layout(sPosition, sAreaSize);
	if (mbScrollToChange && mpPanes->IsLaidOut())
	{
		ScrollToChangeNow();
	}
	UpdateDivider(TMS_Left);
	UpdateDivider(TMS_Right);
}


//////////////////////////////////////////////////////////////////////////
//
// The divider between a side and the result.  Each change the side
// changed is a shape joining its rows in the side to its rows in the
// result: filled while the side is waiting, a dotted outline once it has
// been taken or ignored.  While the side is waiting it has two marks level
// with its first row there: a chevron, at the result's edge and pointing
// at it, and a cross at the side's edge.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::UpdateDivider(ETextMergeSide eSide)
{
	CArrayDiffDividerRows	asRows;
	CArrayDiffDividerMark	asMarks;
	STextMergeChange*		psChange;
	ETextMergeText			eText;
	lsize					uiChange;
	size					uiPane;
	ARGB32					sFill;
	ARGB32					sOutline;
	float64					fY;
	float64					fNear;
	float64					fFar;

	eText = GetTextMergeText(eSide);
	uiPane = GetTextMergeSidePane(eSide);
	fNear = MERGE_VIEW_MARK_INSET;
	fFar = DIFF_PANES_DIVIDER_WIDTH - MERGE_VIEW_MARK_INSET;
	asRows.Init();
	asMarks.Init();
	for (uiChange = 0; uiChange < mcMerge.NumChanges(); uiChange++)
	{
		psChange = mcMerge.GetChange(uiChange);
		if (psChange->aeState[eSide] == TMA_Nothing)
		{
			continue;
		}

		sFill = msColours.GetShape(psChange->aeKind[eSide], psChange->bConflict);
		sOutline = msColours.GetOutline(psChange->aeKind[eSide], psChange->bConflict);
		if (eSide == TMS_Left)
		{
			asRows.Add()->Init(psChange->auiStart[eText], psChange->auiEnd[eText], psChange->uiResultStart, psChange->uiResultEnd, sFill, sOutline, !psChange->IsWaiting(eSide));
		}
		else
		{
			asRows.Add()->Init(psChange->uiResultStart, psChange->uiResultEnd, psChange->auiStart[eText], psChange->auiEnd[eText], sFill, sOutline, !psChange->IsWaiting(eSide));
		}

		if (psChange->IsWaiting(eSide))
		{
			fY = mpPanes->GetDividerRowTop(eSide, uiPane, psChange->auiStart[eText]) + mpPanes->GetRowHeight(uiPane) / 2.0;
			asMarks.Add()->Init((eSide == TMS_Left) ? fNear : fFar, fY, DDM_Cross, uiChange, msColours.sMark);
			asMarks.Add()->Init((eSide == TMS_Left) ? fFar : fNear, fY, (eSide == TMS_Left) ? DDM_ChevronRight : DDM_ChevronLeft, uiChange, msColours.sMark);
		}
	}
	mpPanes->SetDividerRows(eSide, &asRows);
	mpPanes->SetDividerMarks(eSide, &asMarks);
	asMarks.Kill();
	asRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the result's text.  One the view is making for the merge
// isn't typing: the merge moved its changes when it gave the edit.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::DocumentChanged(STextDocumentChange* psChange)
{
	if (!mbMergesEdit)
	{
		mcMerge.Edited(psChange);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What happened to the result's undo history: the merge keeps its
// changes for the new state, or puts back those of the state gone back to
// (CTextMerge::UndoChanged).  Unless the view is in the middle of
// something of its own, which shows them when it is done, the changes are
// shown again, the sides' too after an undo or a redo.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ResultUndoChanged(CTextArea*, STextUndoChange* psChange)
{
	mcMerge.UndoChanged(psChange);
	if (!mbMergesEdit)
	{
		ShowChanges((psChange->eChange == TUC_Undone) || (psChange->eChange == TUC_Redone));
		mcChanged.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edit the merge gave (mcEdit) is made in the result's text, as one
// edit of its history that the merge isn't told of as typing.  Its bytes
// go in as they are, carriage returns too.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::MakeEdit(void)
{
	STextRange		sRange;
	CChars			szText;
	Ptr<CTextArea>	pText;

	pText = GetResultArea();
	szText.Init();
	if (mcEdit.GetReplacement(pText->GetDocument(), &sRange, &szText))
	{
		mbMergesEdit = true;
		pText->GetEditing()->ReplaceRanges(&sRange, 1, szText.Text());
		mbMergesEdit = false;
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The result's text becomes pcResult's, which several of the merge's
// edits were made in, as one edit of its history: what is between the
// bytes the two begin with alike and end with alike is replaced, on
// character boundaries.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ReplaceResult(CTextRows* pcResult)
{
	Ptr<CTextArea>	pText;
	const char*		szOld;
	char*			szNew;
	size			uiOldLength;
	size			uiNewLength;
	size			uiShorter;
	size			uiBegin;
	size			uiEnd;
	STextRange		sRange;
	CChars			szText;

	pText = GetResultArea();
	szOld = pText->GetText();
	uiOldLength = pText->GetTextLength();
	szNew = pcResult->Text();
	uiNewLength = (size)pcResult->Length();
	uiShorter = (uiOldLength < uiNewLength) ? uiOldLength : uiNewLength;

	uiBegin = 0;
	while ((uiBegin < uiShorter) && (szOld[uiBegin] == szNew[uiBegin]))
	{
		uiBegin++;
	}
	while ((uiBegin > 0) && (uiBegin < uiOldLength) && (((uint8)szOld[uiBegin] & 0xC0) == 0x80))
	{
		uiBegin--;
	}
	uiEnd = 0;
	while ((uiEnd < uiShorter - uiBegin) && (szOld[uiOldLength - uiEnd - 1] == szNew[uiNewLength - uiEnd - 1]))
	{
		uiEnd++;
	}
	while ((uiEnd > 0) && (((uint8)szOld[uiOldLength - uiEnd] & 0xC0) == 0x80))
	{
		uiEnd--;
	}
	if ((uiBegin + uiEnd == uiOldLength) && (uiOldLength == uiNewLength))
	{
		return;
	}

	sRange.uiStart = uiBegin;
	sRange.uiEnd = uiOldLength - uiEnd;
	szText.Init();
	if (uiNewLength - uiEnd > uiBegin)
	{
		szText.Append(&szNew[uiBegin], (size)(uiNewLength - uiEnd - uiBegin));
	}
	mbMergesEdit = true;
	pText->GetEditing()->ReplaceRanges(&sRange, 1, szText.Text());
	mbMergesEdit = false;
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Something was done with the change uiChange, and perhaps others after
// it.  If it changed no text (a side ignored, a side with no rows taken at
// a point) the result's history hasn't a state for it, so one is kept, for
// an undo to take it back by itself: with the caret on the change's first
// row in the result, as an undo that shows where it will change goes to
// the caret a state was kept with.  Then everything is shown again and the
// change event called.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ActionDone(size uiUndoIdBefore, lsize uiChange)
{
	Ptr<CTextArea>	pText;
	lsize			uiRow;

	pText = GetResultArea();
	if (pText->GetUndoId() == uiUndoIdBefore)
	{
		mbMergesEdit = true;
		uiRow = mcMerge.GetChange(uiChange)->uiResultStart;
		uiRow = (uiRow < pText->NumLines()) ? uiRow : pText->NumLines() - 1;
		pText->GetEditing()->SetCaretPosition(pText->GetLineStart((size)uiRow));
		pText->KeepUndoState();
		mbMergesEdit = false;
	}
	ShowChanges(true);
	mcChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a waiting side of a change (CTextMerge::Take), as its chevron
// does.  False if there is no such change or the side isn't waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::TakeChange(lsize uiChange, ETextMergeSide eSide)
{
	size	uiUndoId;

	uiUndoId = GetResultArea()->GetUndoId();
	return (uiChange < mcMerge.NumChanges()) && ChangeActed(mcMerge.Take(uiChange, eSide, &mcEdit), true, uiUndoId, uiChange);
}


//////////////////////////////////////////////////////////////////////////
//
// Ignores a waiting side of a change (CTextMerge::Ignore), as its cross
// does.  False if there is no such change or the side isn't waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::IgnoreChange(lsize uiChange, ETextMergeSide eSide)
{
	size	uiUndoId;

	uiUndoId = GetResultArea()->GetUndoId();
	return (uiChange < mcMerge.NumChanges()) && ChangeActed(mcMerge.Ignore(uiChange, eSide), false, uiUndoId, uiChange);
}


//////////////////////////////////////////////////////////////////////////
//
// Resolves a change using a side: takes it and ignores the other
// (CTextMerge::ResolveUsing), as Control with a press on a conflict's
// chevron and its menu's items do.  False if there is no such change or
// neither side was waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::ResolveChangeUsing(lsize uiChange, ETextMergeSide eSide)
{
	size	uiUndoId;

	uiUndoId = GetResultArea()->GetUndoId();
	return (uiChange < mcMerge.NumChanges()) && ChangeActed(mcMerge.ResolveUsing(uiChange, eSide, &mcEdit), true, uiUndoId, uiChange);
}


//////////////////////////////////////////////////////////////////////////
//
// What the merge did with a change, if it did anything (bActed), is
// done in the view: the edit it gave is made in the result (bEdit), and
// the step of the history is made sure of and everything shown again
// (ActionDone).  Returns bActed.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::ChangeActed(bool bActed, bool bEdit, size uiUndoIdBefore, lsize uiChange)
{
	if (bActed)
	{
		if (bEdit)
		{
			MakeEdit();
		}
		ActionDone(uiUndoIdBefore, uiChange);
	}
	return bActed;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes every change that isn't a conflict from the left, from the right
// or from both, as one edit of the result.  How many were taken.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::ApplyNonConflicting(bool bLeft, bool bRight)
{
	return ActOnEach(false, bLeft, bRight);
}


//////////////////////////////////////////////////////////////////////////
//
// Resolves every simple conflict (CTextMerge::ResolveSimple), as one
// edit of the result.  How many were resolved.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::ResolveSimpleConflicts(void)
{
	return ActOnEach(true, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Every simple conflict is resolved (bSimple), or every change that
// isn't a conflict taken from the sides asked for.  The merge's edits are
// made one after another in a copy of the result's rows, which the
// result's text then becomes as one edit of its history.  How many
// changes that was.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::ActOnEach(bool bSimple, bool bLeft, bool bRight)
{
	CTextRows	cResult;
	lsize		uiChange;
	lsize		uiFirst;
	lsize		uiCount;
	size		uiUndoId;

	uiUndoId = GetResultArea()->GetUndoId();
	cResult.Init(GetResultArea()->GetText(), GetResultArea()->GetTextLength());
	uiCount = 0;
	uiFirst = 0;
	uiChange = 0;
	while (ActOnNext(bSimple, bLeft, bRight, &uiChange))
	{
		mcEdit.Apply(&cResult);
		uiFirst = (uiCount == 0) ? uiChange : uiFirst;
		uiCount++;
	}
	if (uiCount > 0)
	{
		ReplaceResult(&cResult);
		ActionDone(uiUndoId, uiFirst);
	}
	cResult.Kill();
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The next change at or after *puiChange that ActOnEach is for is
// resolved or taken, the merge's edit for it left in mcEdit.  False if
// there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::ActOnNext(bool bSimple, bool bLeft, bool bRight, lsize* puiChange)
{
	ETextMergeSide	eSide;

	if (bSimple)
	{
		return mcMerge.FindSimple(*puiChange, puiChange) && mcMerge.ResolveSimple(*puiChange, &mcEdit);
	}
	return mcMerge.FindNonConflicting(*puiChange, bLeft, bRight, puiChange, &eSide) && mcMerge.Take(*puiChange, eSide, &mcEdit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::CanApplyNonConflicting(bool bLeft, bool bRight)
{
	lsize			uiChange;
	ETextMergeSide	eSide;

	return mcMerge.FindNonConflicting(0, bLeft, bRight, &uiChange, &eSide);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::CanResolveSimpleConflicts(void)
{
	lsize	uiChange;

	return mcMerge.FindSimple(0, &uiChange);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything has been done since the texts were shown: a change
// taken or ignored, or the result typed into.  Each is a state of the
// result's undo history (a side ignored too, though the text and its
// change count are the same), so undone back to the start nothing has.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::IsTouched(void)
{
	return GetResultArea()->GetUndoId() != muiFirstUndoId;
}


//////////////////////////////////////////////////////////////////////////
//
// A press on the divider beside a side.  On a chevron it takes the
// side, or with Control held on a conflict's resolves the conflict using
// it; on a cross it ignores the side.  Anywhere else it isn't the
// divider's.  The divider can have the focus, for the press to reach it,
// but doesn't keep it.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::DividerPressed(ETextMergeSide eSide, SComponentInputEvent* psEvent)
{
	SDiffDividerMark*	psMark;
	EDiffDividerMark	eMark;
	lsize				uiChange;

	psMark = mpPanes->GetDividerDraw(eSide)->FindMarkAt(psEvent->x, psEvent->y);
	if (psMark == NULL)
	{
		psEvent->bPass = true;
		return;
	}

	//The marks are made again by what the press does.  The keys go back to the result, which the press took them from.
	eMark = psMark->eMark;
	uiChange = psMark->uiData;
	GetWindow()->GetFocus()->SetFocus(GetResultArea());
	if (eMark == DDM_Cross)
	{
		IgnoreChange(uiChange, eSide);
	}
	else if (psEvent->bControl && mcMerge.GetChange(uiChange)->bConflict)
	{
		ResolveChangeUsing(uiChange, eSide);
	}
	else
	{
		TakeChange(uiChange, eSide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The right button on the divider beside a side, before its menu opens:
// the menu is for the conflict whose shape the pointer is level with, and
// its items can't be used if there is none.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::DividerMenuPressed(ETextMergeSide eSide, SComponentInputEvent* psEvent)
{
	Ptr<CMenuContainer>	pMenu;
	size				i;

	psEvent->bPass = true;
	muiMenuChange = FindConflictAt(eSide, psEvent->y);
	pMenu = GetConflictMenu(eSide);
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		pMenu->GetItem(i)->SetEnabled(muiMenuChange != MERGE_VIEW_NO_CHANGE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The conflict that isn't resolved whose rows, in the side or in the
// result, are level with y on the divider beside the side; a conflict with
// no rows in either is a row high.  MERGE_VIEW_NO_CHANGE if there is none.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::FindConflictAt(ETextMergeSide eSide, int32 y)
{
	STextMergeChange*	psChange;
	ETextMergeText		eText;
	lsize				uiChange;
	size				uiPane;
	float64				fTop;
	float64				fBottom;
	float64				fResult;

	eText = GetTextMergeText(eSide);
	uiPane = GetTextMergeSidePane(eSide);
	for (uiChange = 0; uiChange < mcMerge.NumChanges(); uiChange++)
	{
		psChange = mcMerge.GetChange(uiChange);
		if (!psChange->bConflict || psChange->IsResolved())
		{
			continue;
		}
		fTop = mpPanes->GetDividerRowTop(eSide, uiPane, psChange->auiStart[eText]);
		fResult = mpPanes->GetDividerRowTop(eSide, TMP_Result, psChange->uiResultStart);
		fTop = (fResult < fTop) ? fResult : fTop;
		fBottom = mpPanes->GetDividerRowTop(eSide, uiPane, psChange->auiEnd[eText]);
		fResult = mpPanes->GetDividerRowTop(eSide, TMP_Result, psChange->uiResultEnd);
		fBottom = (fResult > fBottom) ? fResult : fBottom;
		if (fBottom < fTop + mpPanes->GetRowHeight(uiPane))
		{
			fBottom = fTop + mpPanes->GetRowHeight(uiPane);
		}
		if ((y >= fTop) && (y < fBottom))
		{
			return uiChange;
		}
	}
	return MERGE_VIEW_NO_CHANGE;
}


//////////////////////////////////////////////////////////////////////////
//
// What the mark under the window's pointer does, if the pointer is on a
// divider's chevron or cross: "Accept" or "Ignore", a conflict's chevron
// saying too what Control with a press does.  Else the view's own tip.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::GetToolTip(CChars* pszDest)
{
	SDiffDividerMark*	psMark;
	Ptr<CCanvas>		pDivider;
	SInt32Vec2			sPointer;
	size				uiSide;

	if (CGridContainer::GetToolTip(pszDest))
	{
		return true;
	}
	if (mpPanes.IsNull() || mpWindow.IsNull() || mpWindow->GetFocus().IsNull())
	{
		return false;
	}
	for (uiSide = 0; uiSide < TEXT_MERGE_SIDES; uiSide++)
	{
		pDivider = mpPanes->GetDivider(uiSide);
		if (!mpWindow->GetFocus()->IsMouseOver(&pDivider))
		{
			continue;
		}
		sPointer = mpWindow->GetFocus()->GetPointer();
		psMark = mpPanes->GetDividerDraw(uiSide)->FindMarkAt(sPointer.x - pDivider->GetPosition().x, sPointer.y - pDivider->GetPosition().y);
		if (psMark == NULL)
		{
			return false;
		}
		if (psMark->eMark == DDM_Cross)
		{
			pszDest->Append("Ignore");
		}
		else if ((psMark->uiData < mcMerge.NumChanges()) && mcMerge.GetChange(psMark->uiData)->bConflict)
		{
			pszDest->Append((uiSide == TMS_Left) ? "Accept (Control+Click: Resolve Using Left)" : "Accept (Control+Click: Resolve Using Right)");
		}
		else
		{
			pszDest->Append("Accept");
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane whose text has the focus, the result if none has: its caret
// says which change a key is for.
//
//////////////////////////////////////////////////////////////////////////
ETextMergePane CMergeView::GetCaretPane(void)
{
	size	uiPane;

	for (uiPane = 0; uiPane < mpPanes->NumPanes(); uiPane++)
	{
		if (mpPanes->GetEditor(uiPane)->GetTextArea()->IsFocussed())
		{
			return (ETextMergePane)uiPane;
		}
	}
	return TMP_Result;
}


//////////////////////////////////////////////////////////////////////////
//
// The first change with eSide waiting that the caret is in: its rows in
// the pane with the focus (GetCaretPane) hold the caret's row, or, if it
// has no rows there, the caret is on the row they would be above (the
// pane's last row for a change at its end).  MERGE_VIEW_NO_CHANGE if there
// is none.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::FindChangeAtCaret(ETextMergeSide eSide)
{
	STextMergeChange*	psChange;
	Ptr<CTextArea>		pText;
	ETextMergePane		ePane;
	lsize				uiChange;
	lsize				uiRow;
	lsize				uiLastRow;
	lsize				uiStart;
	lsize				uiEnd;

	ePane = GetCaretPane();
	pText = mpPanes->GetEditor(ePane)->GetTextArea();
	uiRow = pText->FindLine(pText->GetCaretPosition());
	uiLastRow = pText->NumLines() - 1;
	for (uiChange = 0; uiChange < mcMerge.NumChanges(); uiChange++)
	{
		psChange = mcMerge.GetChange(uiChange);
		if (!psChange->IsWaiting(eSide))
		{
			continue;
		}
		mcMerge.GetPaneRows(psChange, ePane, &uiStart, &uiEnd);
		if (uiEnd > uiStart)
		{
			if ((uiRow >= uiStart) && (uiRow < uiEnd))
			{
				return uiChange;
			}
		}
		else if (uiRow == ((uiStart < uiLastRow) ? uiStart : uiLastRow))
		{
			return uiChange;
		}
	}
	return MERGE_VIEW_NO_CHANGE;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes eSide of the change the caret is in (FindChangeAtCaret), as
// Control+Alt+R does for the left and Control+Alt+A for the right.  False
// if the caret is in no change with that side waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::TakeChangeAtCaret(ETextMergeSide eSide)
{
	return TakeChange(FindChangeAtCaret(eSide), eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Ignores eSide of the change the caret is in, as Control+Alt+Shift+R
// does for the left and Control+Alt+Shift+A for the right.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::IgnoreChangeAtCaret(ETextMergeSide eSide)
{
	return IgnoreChange(FindChangeAtCaret(eSide), eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Each pane's caret goes to the start of the change's first row in it
// (the pane's last row for a change at its end), with nothing selected,
// so the keys that take and ignore are for this change.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::PutCaretsOnChange(lsize uiChange)
{
	STextMergeChange*	psChange;
	Ptr<CTextArea>		pText;
	size				uiPane;
	lsize				uiStart;
	lsize				uiEnd;

	psChange = mcMerge.GetChange(uiChange);
	for (uiPane = 0; uiPane < mpPanes->NumPanes(); uiPane++)
	{
		pText = mpPanes->GetEditor(uiPane)->GetTextArea();
		mcMerge.GetPaneRows(psChange, (ETextMergePane)uiPane, &uiStart, &uiEnd);
		uiStart = (uiStart < pText->NumLines()) ? uiStart : pText->NumLines() - 1;
		pText->SetCaretPosition(pText->GetLineStart((size)uiStart));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pane scrolled by the user (the panes leave out the scrolls the view
// gave them): the other two are scrolled to put the row its middle row
// maps to at their middles, and sideways as far as it is.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::PaneScrolled(CDiffPanes*, size uiPane)
{
	size	uiOther;
	float64	fRow;
	int32	x;

	//A pane showing its caret, which was put on the change about to be scrolled to.
	if (mbScrollToChange)
	{
		return;
	}

	//The next difference is found from where the panes are now.
	muiCurrentChange = MERGE_VIEW_NO_CHANGE;
	fRow = mpPanes->GetMiddleRow(uiPane);
	x = mpPanes->GetPane(uiPane)->GetScrollPosition().x;
	for (uiOther = 0; uiOther < mpPanes->NumPanes(); uiOther++)
	{
		if (uiOther != uiPane)
		{
			mpPanes->ScrollToMiddle(uiOther, x, mcMerge.TransferRow((ETextMergePane)uiPane, (ETextMergePane)uiOther, fRow));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolls the panes to the change uiChange when the view is next laid out
// (when the panes' heights are known): its first row in each a quarter of
// the way down it, with the pane's caret on that row.  False if there is no
// such change.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::ScrollToChange(lsize uiChange)
{
	if (uiChange >= mcMerge.NumChanges())
	{
		return false;
	}
	mbScrollToChange = true;
	muiScrollChange = uiChange;
	muiCurrentChange = uiChange;
	PutCaretsOnChange(uiChange);
	LayoutChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each pane is scrolled itself, to the change's rows in it, rather than
// two following one: a change with no rows in a pane would put the others
// after its rows.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ScrollToChangeNow(void)
{
	STextMergeChange*	psChange;
	size				uiPane;
	lsize				uiStart;
	lsize				uiEnd;
	int32				x;

	mbScrollToChange = false;
	if (muiScrollChange >= mcMerge.NumChanges())
	{
		return;
	}
	psChange = mcMerge.GetChange(muiScrollChange);
	x = mpPanes->GetPane(TMP_Result)->GetScrollPosition().x;
	for (uiPane = 0; uiPane < mpPanes->NumPanes(); uiPane++)
	{
		mcMerge.GetPaneRows(psChange, (ETextMergePane)uiPane, &uiStart, &uiEnd);
		mpPanes->ScrollToRow(uiPane, x, uiStart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first change that isn't resolved at or after uiFrom, or with
// bForwards false the last at or before it.  MERGE_VIEW_NO_CHANGE if there
// is none.
//
//////////////////////////////////////////////////////////////////////////
lsize CMergeView::FindUnresolved(lsize uiFrom, bool bForwards)
{
	lsize	uiChange;

	if (bForwards)
	{
		for (uiChange = uiFrom; uiChange < mcMerge.NumChanges(); uiChange++)
		{
			if (!mcMerge.GetChange(uiChange)->IsResolved())
			{
				return uiChange;
			}
		}
	}
	else
	{
		for (uiChange = (uiFrom < mcMerge.NumChanges()) ? uiFrom + 1 : mcMerge.NumChanges(); uiChange > 0; uiChange--)
		{
			if (!mcMerge.GetChange(uiChange - 1)->IsResolved())
			{
				return uiChange - 1;
			}
		}
	}
	return MERGE_VIEW_NO_CHANGE;
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolls to the change that isn't resolved after the one scrolled to
// last, or after the row a quarter of the way down the result once the
// user has scrolled.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::NextDifference(void)
{
	lsize	uiChange;
	float64	fFocus;

	if (muiCurrentChange != MERGE_VIEW_NO_CHANGE)
	{
		return ScrollToChange(FindUnresolved(muiCurrentChange + 1, true));
	}
	fFocus = mpPanes->GetFocusRow(TMP_Result);
	for (uiChange = FindUnresolved(0, true); uiChange != MERGE_VIEW_NO_CHANGE; uiChange = FindUnresolved(uiChange + 1, true))
	{
		if ((float64)mcMerge.GetChange(uiChange)->uiResultStart > fFocus)
		{
			return ScrollToChange(uiChange);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As NextDifference, the one before.
//
//////////////////////////////////////////////////////////////////////////
bool CMergeView::PreviousDifference(void)
{
	lsize	uiChange;
	float64	fFocus;

	if (muiCurrentChange != MERGE_VIEW_NO_CHANGE)
	{
		if (muiCurrentChange == 0)
		{
			return false;
		}
		return ScrollToChange(FindUnresolved(muiCurrentChange - 1, false));
	}
	fFocus = mpPanes->GetFocusRow(TMP_Result);
	uiChange = FindUnresolved(mcMerge.NumChanges(), false);
	while (uiChange != MERGE_VIEW_NO_CHANGE)
	{
		if ((float64)mcMerge.GetChange(uiChange)->uiResultStart < fFocus)
		{
			return ScrollToChange(uiChange);
		}
		uiChange = (uiChange > 0) ? FindUnresolved(uiChange - 1, false) : MERGE_VIEW_NO_CHANGE;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar, as IntelliJ's merge tool's: previous and next difference,
// the changes that aren't conflicts taken from the left, from both sides
// and from the right, the simple conflicts resolved, and (at the right)
// how many changes and conflicts are left (AddDiffToolbarCount).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CMergeView::CreateToolbar(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	Ptr<CGridContainer>		pToolbar;
	CColourFormatHelper		cFormat;
	ARGB32					sIcon;

	pToolbar = OTMalloc<CGridContainer>(pWindow);
	pToolbar->SetDesiredSize(-1, MERGE_VIEW_TOOLBAR_HEIGHT);
	pToolbar->SetAlignment(CSH_Stretch, CSV_Stretch);

	pWindow->GetColourFormat(&cFormat);
	sIcon = pTheme->GetColour(TC_Icon);
	mpPreviousButton = CreateToolButton(pWindow, pTheme, pTheme->GetImage(TI_PreviousArrow), "Previous Difference (Shift+F7)");
	mpPreviousButton->GetClickEvent()->Add(this, &CMergeView::PreviousClicked);
	mpNextButton = CreateToolButton(pWindow, pTheme, pTheme->GetImage(TI_NextArrow), "Next Difference (F7)");
	mpNextButton->GetClickEvent()->Add(this, &CMergeView::NextClicked);
	mpApplyLeftButton = CreateToolButton(pWindow, pTheme, CJewelImageGenerator::CreateMergeChevrons(sIcon, true, false, &cFormat), "Apply Non-Conflicting Changes from the Left Side");
	mpApplyLeftButton->GetClickEvent()->Add(this, &CMergeView::ApplyLeftClicked);
	mpApplyAllButton = CreateToolButton(pWindow, pTheme, CJewelImageGenerator::CreateMergeChevrons(sIcon, true, true, &cFormat), "Apply All Non-Conflicting Changes");
	mpApplyAllButton->GetClickEvent()->Add(this, &CMergeView::ApplyAllClicked);
	mpApplyRightButton = CreateToolButton(pWindow, pTheme, CJewelImageGenerator::CreateMergeChevrons(sIcon, false, true, &cFormat), "Apply Non-Conflicting Changes from the Right Side");
	mpApplyRightButton->GetClickEvent()->Add(this, &CMergeView::ApplyRightClicked);
	mpResolveSimpleButton = CreateToolButton(pWindow, pTheme, CJewelImageGenerator::CreateWand(sIcon, &cFormat), "Resolve Simple Conflicts");
	mpResolveSimpleButton->GetClickEvent()->Add(this, &CMergeView::ResolveSimpleClicked);

	OTMallocHeld<CLabel>(mpCountLabel, pWindow, pTheme->GetFont(), "No changes left");
	mpCountLabel->SetAlignment(CSH_Right, CSV_Center);

	pToolbar->AddComponent(mpPreviousButton, 0, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpNextButton, 1, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(CreateDiffToolbarGap(pWindow), 2, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpApplyLeftButton, 3, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpApplyAllButton, 4, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpApplyRightButton, 5, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(CreateDiffToolbarGap(pWindow), 6, 0, 1, 1, 0, 1);
	pToolbar->AddComponent(mpResolveSimpleButton, 7, 0, 1, 1, 0, 1);
	mpCountBox = AddDiffToolbarCount(pToolbar, pWindow, mpCountLabel, 8);
	return pToolbar;
}


//////////////////////////////////////////////////////////////////////////
//
// A flat button of the toolbar with an icon, saying what it does when
// the pointer rests on it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CMergeView::CreateToolButton(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CImageCel> pIcon, const char* szToolTip)
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(pWindow, pTheme, BL_Flat, pIcon, "");
	pButton->SetAlignment(CSH_Left, CSV_Center);
	pButton->SetToolTip(szToolTip);
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
// The menu of the divider beside a side, for the conflict the right
// button was pressed beside: Resolve Using Left and Resolve Using Right.
// The view's own action for the right button is added first, so it runs
// before the menu's and says which conflict the menu is for.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CMergeView::CreateConflictMenu(Ptr<CWindowTheme> pTheme, ETextMergeSide eSide)
{
	Ptr<CCanvas>		pDivider;
	Ptr<CMenuContainer>	pMenu;

	pDivider = mpPanes->GetDivider(eSide);
	if (eSide == TMS_Left)
	{
		pDivider->AddInputAction(CIC_ContextMenu, this, &CMergeView::LeftDividerMenuPressed);
	}
	else
	{
		pDivider->AddInputAction(CIC_ContextMenu, this, &CMergeView::RightDividerMenuPressed);
	}
	pMenu = pDivider->CreateContextMenu(pTheme);
	pMenu->AddItem("Resolve Using Left")->GetClickEvent()->Add(this, &CMergeView::ResolveUsingLeftClicked);
	pMenu->AddItem("Resolve Using Right")->GetClickEvent()->Add(this, &CMergeView::ResolveUsingRightClicked);
	return pMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// How many changes and conflicts aren't resolved, and which buttons have
// something to do.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::UpdateToolbar(void)
{
	CChars	szCount;
	lsize	uiConflicts;
	lsize	uiChanges;

	uiConflicts = mcMerge.NumUnresolvedConflicts();
	uiChanges = mcMerge.NumUnresolved() - uiConflicts;
	szCount.Init();
	if (uiChanges > 0)
	{
		szCount.Append((uint32)uiChanges);
		szCount.Append((uiChanges == 1) ? " change" : " changes");
	}
	if (uiConflicts > 0)
	{
		szCount.Append((uiChanges > 0) ? ", " : "");
		szCount.Append((uint32)uiConflicts);
		szCount.Append((uiConflicts == 1) ? " conflict" : " conflicts");
	}
	if (szCount.Empty())
	{
		szCount.Append("No changes left");
	}
	SetDiffToolbarCount(mpCountLabel, mpCountBox, szCount.Text());
	szCount.Kill();

	mpPreviousButton->SetEnabled(mcMerge.NumUnresolved() > 0);
	mpNextButton->SetEnabled(mcMerge.NumUnresolved() > 0);
	mpApplyLeftButton->SetEnabled(CanApplyNonConflicting(true, false));
	mpApplyAllButton->SetEnabled(CanApplyNonConflicting(true, true));
	mpApplyRightButton->SetEnabled(CanApplyNonConflicting(false, true));
	mpResolveSimpleButton->SetEnabled(CanResolveSimpleConflicts());
}


//////////////////////////////////////////////////////////////////////////
//
// F7 and Shift+F7, from wherever the focus is in the view.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::DifferenceAction(SComponentInputEvent* psEvent)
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
// Control+Alt+R and Control+Alt+A, and those with Shift, from wherever
// the focus is in the view: a side of the change at the caret is taken or
// ignored.
//
//////////////////////////////////////////////////////////////////////////
void CMergeView::ChangeAction(SComponentInputEvent* psEvent)
{
	ETextMergeSide	eSide;

	eSide = ((psEvent->eCommand == CIC_AcceptLeftChange) || (psEvent->eCommand == CIC_IgnoreLeftChange)) ? TMS_Left : TMS_Right;
	if ((psEvent->eCommand == CIC_AcceptLeftChange) || (psEvent->eCommand == CIC_AcceptRightChange))
	{
		TakeChangeAtCaret(eSide);
	}
	else
	{
		IgnoreChangeAtCaret(eSide);
	}
}


void CMergeView::LeftDividerPressed(SComponentInputEvent* psEvent) { DividerPressed(TMS_Left, psEvent); }
void CMergeView::RightDividerPressed(SComponentInputEvent* psEvent) { DividerPressed(TMS_Right, psEvent); }
void CMergeView::LeftDividerMenuPressed(SComponentInputEvent* psEvent) { DividerMenuPressed(TMS_Left, psEvent); }
void CMergeView::RightDividerMenuPressed(SComponentInputEvent* psEvent) { DividerMenuPressed(TMS_Right, psEvent); }
void CMergeView::PreviousClicked(void) { PreviousDifference(); }
void CMergeView::NextClicked(void) { NextDifference(); }
void CMergeView::ApplyLeftClicked(void) { ApplyNonConflicting(true, false); }
void CMergeView::ApplyAllClicked(void) { ApplyNonConflicting(true, true); }
void CMergeView::ApplyRightClicked(void) { ApplyNonConflicting(false, true); }
void CMergeView::ResolveSimpleClicked(void) { ResolveSimpleConflicts(); }
void CMergeView::ResolveUsingLeftClicked(void) { ResolveChangeUsing(muiMenuChange, TMS_Left); }
void CMergeView::ResolveUsingRightClicked(void) { ResolveChangeUsing(muiMenuChange, TMS_Right); }
lsize CMergeView::NumUnresolved(void) { return mcMerge.NumUnresolved(); }
lsize CMergeView::GetCurrentChange(void) const { return muiCurrentChange; }
CTextMerge* CMergeView::GetMerge(void) { return &mcMerge; }
Ptr<CDiffPanes> CMergeView::GetPanes(void) const { return mpPanes; }
Ptr<CCodeEditor> CMergeView::GetEditor(ETextMergePane ePane) { return mpPanes->GetEditor(ePane); }
Ptr<CTextArea> CMergeView::GetResultArea(void) { return mpPanes->GetEditor(TMP_Result)->GetTextArea(); }
CMergeViewChangeEvent* CMergeView::GetChangeEvent(void) { return &mcChanged; }
Ptr<CButton> CMergeView::GetPreviousButton(void) const { return mpPreviousButton; }
Ptr<CButton> CMergeView::GetNextButton(void) const { return mpNextButton; }
Ptr<CButton> CMergeView::GetApplyLeftButton(void) const { return mpApplyLeftButton; }
Ptr<CButton> CMergeView::GetApplyAllButton(void) const { return mpApplyAllButton; }
Ptr<CButton> CMergeView::GetApplyRightButton(void) const { return mpApplyRightButton; }
Ptr<CButton> CMergeView::GetResolveSimpleButton(void) const { return mpResolveSimpleButton; }
Ptr<CLabel> CMergeView::GetCountLabel(void) const { return mpCountLabel; }
Ptr<CMenuContainer> CMergeView::GetConflictMenu(ETextMergeSide eSide) const { return (eSide == TMS_Left) ? mpLeftMenu : mpRightMenu; }


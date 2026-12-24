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
#ifndef __MERGE_VIEW_H__
#define __MERGE_VIEW_H__
#include "StandardLib/TextMergeProducer.h"
#include "SupportLib/FontFamily.h"
#include "GridContainer.h"
#include "Label.h"
#include "Button.h"
#include "FillContainer.h"
#include "MenuContainer.h"
#include "WindowTheme.h"
#include "DiffPanes.h"
#include "MergeViewColours.h"


#define MERGE_VIEW_TOOLBAR_HEIGHT	32	//A grid in a grid has no height of its own.
#define MERGE_VIEW_MARK_INSET		11	//Pixels from a divider's edge to the centre of a mark beside it.
#define MERGE_VIEW_NO_CHANGE		((lsize)-1)


class CMergeView;
typedef CComponentEvent<CMergeView>	CMergeViewChangeEvent;


//A merge of three texts, as IntelliJ IDEA's merge tool shows one: the left and the right, which each changed a base,
//either side of the result, which is the base to begin with.  Each is a code editor in its own scroll pane under its
//title, with a divider between each two (CDiffPanes), under a toolbar.  The sides are read only; the result is an
//ordinary editable code editor.
//
//The view owns its merge (GetMerge, a CTextMerge).  ShowTexts makes it and shows it: each pane holds its text's bytes
//as they are.  Every change is shown.  One that is waiting has a band behind its rows in the result and in each side
//that changed it (a thin line where a pane has no rows of it), in the diff view's colours by what the side did and in
//red for a conflict, the words a side changed in a stronger shade; and on each divider a shape joining the side's rows
//to the result's.  What has been dealt with is outlined instead, as IntelliJ's is: a side that has been taken or
//ignored has a dotted line above its rows and one below them in place of its band, its shape on the divider a dotted
//outline, and so has the result once the change is resolved.
//
//Beside each side of a change that is still waiting the divider has a chevron, which takes the side (TakeChange), and
//a cross, which ignores it (IgnoreChange); the pointer resting on either says what it does (GetToolTip).  Control with
//a press on a conflict's chevron resolves the conflict using that side (ResolveChangeUsing), as the items of a
//conflict's menu do (the right button on a divider beside it).  Four keys do a chevron's or a cross's work for the
//change the caret is in (FindChangeAtCaret), from wherever the focus is in the view: Control+Alt+R and Control+Alt+A
//take the left and the right side, as IntelliJ's, and with Shift they ignore it.
//The toolbar, as IntelliJ's: previous and next difference (also Shift+F7 and F7), over the changes not yet resolved;
//the changes that aren't conflicts taken from the left, from both sides or from the right (ApplyNonConflicting);
//every simple conflict resolved (ResolveSimpleConflicts); and how many changes and conflicts are left.
//
//Each of those is one step of the result's undo history, and the result is typed into as well.  The view tells the
//merge each edit of the result that isn't the merge's own, and what happens to the result's undo history, so the
//changes follow the text and an undo puts back what had been done with them (see CTextMerge).  Everything shown is
//made again from the merge after each.  The change event (GetChangeEvent) is called after every change of the result
//or of what has been done with a change.
//
//Scrolling any pane scrolls the other two: the row at its middle is mapped to the others (CTextMerge::TransferRow).
//Showing texts scrolls to the first change, a quarter of the way down each pane.  Scrolling to a change puts each
//pane's caret on its first row there, so the keys act on the change gone to.
//Design page: Docs/libraries/windowlib/merge-view.md
class CMergeView : public CGridContainer, public CTextDocumentListener
{
CONSTRUCTABLE(CMergeView);
DESTRUCTABLE(CMergeView);
protected:
	Ptr<CDiffPanes>			mpPanes;
	SMergeViewColours		msColours;
	CTextMerge				mcMerge;
	CTextMergeProducer		mcProducer;
	CTextMergeEdit			mcEdit;
	CTextComparison			mcWords;			//Finds the words a side changed, to shade them.
	CArrayDiffRange			macWords;
	bool					mbMergesEdit;		//The result's text is being changed by the view, for the merge: not told to it as typing.
	size					muiFirstUndoId;		//The result's undo state as the texts were shown.
	bool					mbScrollToChange;	//Scroll to muiScrollChange when next laid out.
	lsize					muiScrollChange;
	lsize					muiCurrentChange;	//The change scrolled to last, MERGE_VIEW_NO_CHANGE once scrolled away.
	lsize					muiMenuChange;		//The conflict the menu that is open is for.

	Ptr<CGridContainer>		mpToolbar;
	Ptr<CButton>			mpPreviousButton;
	Ptr<CButton>			mpNextButton;
	Ptr<CButton>			mpApplyLeftButton;
	Ptr<CButton>			mpApplyAllButton;
	Ptr<CButton>			mpApplyRightButton;
	Ptr<CButton>			mpResolveSimpleButton;
	Ptr<CLabel>				mpCountLabel;
	Ptr<CFillContainer>		mpCountBox;			//Holds the count, cut off when the toolbar is too narrow for it.
	Ptr<CMenuContainer>		mpLeftMenu;			//A conflict's menu on the left divider.
	Ptr<CMenuContainer>		mpRightMenu;
	CMergeViewChangeEvent	mcChanged;

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, SMergeViewColours* psColours = NULL);
	void					Class(void) override;
	void					Free(void) override;

	void					ShowTexts(const char* szLeftTitle, const char* szLeft, lsize uiLeftLength, const char* szResultTitle, const char* szBase, lsize uiBaseLength, const char* szRightTitle, const char* szRight, lsize uiRightLength);

	bool					TakeChange(lsize uiChange, ETextMergeSide eSide);
	bool					IgnoreChange(lsize uiChange, ETextMergeSide eSide);
	bool					ResolveChangeUsing(lsize uiChange, ETextMergeSide eSide);
	lsize					FindChangeAtCaret(ETextMergeSide eSide);
	bool					TakeChangeAtCaret(ETextMergeSide eSide);
	bool					IgnoreChangeAtCaret(ETextMergeSide eSide);
	lsize					ApplyNonConflicting(bool bLeft, bool bRight);
	lsize					ResolveSimpleConflicts(void);
	bool					CanApplyNonConflicting(bool bLeft, bool bRight);
	bool					CanResolveSimpleConflicts(void);
	lsize					NumUnresolved(void);
	bool					IsTouched(void);

	bool					ScrollToChange(lsize uiChange);
	bool					NextDifference(void);
	bool					PreviousDifference(void);
	lsize					GetCurrentChange(void) const;

	CTextMerge*				GetMerge(void);
	Ptr<CDiffPanes>			GetPanes(void) const;
	Ptr<CCodeEditor>		GetEditor(ETextMergePane ePane);
	Ptr<CTextArea>			GetResultArea(void);
	CMergeViewChangeEvent*	GetChangeEvent(void);
	Ptr<CButton>			GetPreviousButton(void) const;
	Ptr<CButton>			GetNextButton(void) const;
	Ptr<CButton>			GetApplyLeftButton(void) const;
	Ptr<CButton>			GetApplyAllButton(void) const;
	Ptr<CButton>			GetApplyRightButton(void) const;
	Ptr<CButton>			GetResolveSimpleButton(void) const;
	Ptr<CLabel>				GetCountLabel(void) const;
	Ptr<CMenuContainer>		GetConflictMenu(ETextMergeSide eSide) const;

	void					Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	bool					GetToolTip(CChars* pszDest) override;
	void					DocumentChanged(STextDocumentChange* psChange) override;
	void					ResultUndoChanged(CTextArea* pcArea, STextUndoChange* psChange);
	void					PaneScrolled(CDiffPanes* pcPanes, size uiPane);
	void					DifferenceAction(SComponentInputEvent* psEvent);
	void					ChangeAction(SComponentInputEvent* psEvent);
	void					LeftDividerPressed(SComponentInputEvent* psEvent);
	void					RightDividerPressed(SComponentInputEvent* psEvent);
	void					LeftDividerMenuPressed(SComponentInputEvent* psEvent);
	void					RightDividerMenuPressed(SComponentInputEvent* psEvent);
	void					PreviousClicked(void);
	void					NextClicked(void);
	void					ApplyLeftClicked(void);
	void					ApplyAllClicked(void);
	void					ApplyRightClicked(void);
	void					ResolveSimpleClicked(void);
	void					ResolveUsingLeftClicked(void);
	void					ResolveUsingRightClicked(void);

protected:
	void					ShowPane(ETextMergePane ePane, const char* szTitle, CTextRows* pcText);
	void					ShowChanges(bool bSides);
	void					ShowSide(STextMergeChange* psChange, ETextMergeSide eSide);
	void					ShadeWords(STextMergeChange* psChange, ETextMergeSide eSide, ARGB32 sColour);
	void					ShowResult(STextMergeChange* psChange);
	void					UpdateDivider(ETextMergeSide eSide);
	void					UpdateToolbar(void);
	void					MakeEdit(void);
	void					ReplaceResult(CTextRows* pcResult);
	void					ActionDone(size uiUndoIdBefore, lsize uiChange);
	bool					ChangeActed(bool bActed, bool bEdit, size uiUndoIdBefore, lsize uiChange);
	lsize					ActOnEach(bool bSimple, bool bLeft, bool bRight);
	bool					ActOnNext(bool bSimple, bool bLeft, bool bRight, lsize* puiChange);
	void					DividerPressed(ETextMergeSide eSide, SComponentInputEvent* psEvent);
	void					DividerMenuPressed(ETextMergeSide eSide, SComponentInputEvent* psEvent);
	lsize					FindConflictAt(ETextMergeSide eSide, int32 y);
	void					ScrollToChangeNow(void);
	void					PutCaretsOnChange(lsize uiChange);
	ETextMergePane			GetCaretPane(void);
	lsize					FindUnresolved(lsize uiFrom, bool bForwards);
	Ptr<CGridContainer>		CreateToolbar(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme);
	Ptr<CButton>			CreateToolButton(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CImageCel> pIcon, const char* szToolTip);
	Ptr<CMenuContainer>		CreateConflictMenu(Ptr<CWindowTheme> pTheme, ETextMergeSide eSide);
	void					RemoveButtonClick(Ptr<CButton> pButton);
	void					RemoveMenuClicks(Ptr<CMenuContainer> pMenu);
};


size	GetTextMergeSidePane(ETextMergeSide eSide);


#endif // __MERGE_VIEW_H__


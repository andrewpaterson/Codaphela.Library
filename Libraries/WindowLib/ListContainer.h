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
#ifndef __LIST_CONTAINER_H__
#define __LIST_CONTAINER_H__
#include "BaseLib/ArrayBit.h"
#include "SupportLib/ColourARGB32.h"
#include "GridContainer.h"
#include "FillContainer.h"
#include "Label.h"
#include "Canvas.h"
#include "ClearCanvasDraw.h"
#include "BandsCanvasDraw.h"
#include "DoubleClick.h"
#include "WindowTheme.h"
#include "ComponentEvent.h"


class CScrollPane;


//Rows one below the other that one row at a time can be selected in; what menus, combo boxes and list boxes are made
//of.  The list is a grid and each row is one of its rows, holding one or more components in its columns, so that the
//parts of every row line up (a menu's captions and shortcuts say).  A disabled row, like a separator, can't be selected.
//
//The list is hit as a whole, like a button, so it has the pointer over it and takes focus, not the components in its
//rows.  A list whose rows hold controls (SetControlsInRows), as a modifier stack's on/off boxes, gives a press on a
//control that can take focus to the control, and anywhere else in its row selects the row as before.  The selected row is drawn over the selected highlight and the row under the pointer, unless it is selected or
//disabled, over the hover highlight.  Each highlight covers its row across the whole width of the list.
//
//Pressing a row selects it and releasing over the selected row activates it.  Up, down, home, end, page up and page
//down move the selection over the enabled rows, and a scroll pane the list is in scrolls to show it; enter or space
//activates the selected row.  When the selection follows the pointer, as in a menu, moving over a row selects it so
//pressing, dragging to a row and releasing activates that row.  A list can instead be activated by a double click,
//pressing and releasing the same row twice quickly, as a file chooser's is; enter and space still activate the selected
//row.
//
//A list can let several rows be selected (SetMultiSelect), as a list box does.  One row is still the selected row,
//the one the keys move from (GetSelected); the rows selected with it are asked for one by one (IsRowSelected).  Shift
//with up, down, page up, page down, home and end, or with a press, selects the rows from where the selection started
//to the row moved to; Control with a press selects or unselects that row and keeps the others; Control+A selects them
//all.  A plain move or press selects one row again, but the right button on a selected row keeps them, as the context menu is of
//them all.
//
//Like a button, a list keeps the size its rows need unless a desired size is set on an axis, so in a scroll pane it is
//its rows' height.
//
//A list can find a row by what is typed while it has the keys (SetTypeToFind), as IntelliJ IDEA's speed search: the
//characters typed are a pattern, shown in a note over the corner of the scroll pane the list is in, and the first row
//from the selected one whose text it matches is selected and shown.  A row matches as a name matches in Go to
//(CNameMatcher: "sexp" finds "Solution Explorer"), or with the pattern anywhere in it, ignoring case.  Up and down go
//to the previous and the next row that matches, round the ends; backspace takes the last character back; escape, a
//press, enter, any other move or the keys going elsewhere end it.  While nothing matches the note's border is the
//theme's failure colour and the selection stays where it was.  A row's text is its first component with any, the
//labels in it joined (GetRowText); what derives from the list can say otherwise, as a tree does.
//
//Where its rows are the list asks itself (GetRowBounds, FindRowAtY): the grid's rows, unless what derives from it has
//rows that aren't the grid's, as a tree's, which only has components for the rows in view.
class CListContainer : public CGridContainer
{
CONSTRUCTABLE(CListContainer);
DESTRUCTABLE(CListContainer);
protected:
	Ptr<CClearCanvasDraw>			mpSelectedDraw;
	Ptr<CCanvas>					mpSelectedHighlight;
	Ptr<CClearCanvasDraw>			mpHoverDraw;
	Ptr<CCanvas>					mpHoverHighlight;
	CArrayBit						mabEnabled;  //One for each row.
	CComponentEvent<CListContainer>	mcSelectionChanged;
	CComponentEvent<CListContainer>	mcActivated;
	int32							miSelected;  //-1 if no row is selected.
	int32							miHover;  //The row under the pointer, -1 if the pointer isn't over a row.
	int32							miPageRows;  //How far page up and page down move the selection when no scroll pane shows the list.
	bool							mbPressed;  //Pressed on a row and not yet released.
	bool							mbSelectOnHover;
	bool							mbDoubleClickActivates;
	bool							mbWrapAround;
	SDoubleClick					msDoubleClick;  //Keyed by row, positions relative to the list.
	bool							mbWantsEscape;  //Escape is the list's, not the window's cancel button's (SetWantsEscape).
	bool							mbMultiSelect;  //Several rows can be selected.
	CArrayBit						mabSelected;  //One for each row, used when several can be selected.
	int32							miAnchor;  //The row a selection of several started at, -1 for none.
	Ptr<CBandsCanvasDraw>			mpSelectedBands;  //Draws the selected rows when several can be; NULL until then.
	Ptr<CWindowTheme>				mpTheme;
	bool							mbTypeToFind;  //Typed characters find a row.
	bool							mbFindActions;  //The actions that take them have been added.
	bool							mbFindMatched;  //A row matches what has been typed.
	CChars							mszFind;  //What has been typed to find a row, empty when none is being found.
	Ptr<CFillContainer>				mpFindNote;  //Shows it: the scroll pane's note while a row is being found.
	Ptr<CClearCanvasDraw>			mpFindBorder;
	Ptr<CLabel>						mpFindLabel;
	bool							mbControlsInRows;  //A control in a row is hit, not the list (SetControlsInRows).

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme);
	void			Class(void) override;
	void			Free(void) override;

	int32			AddRow(bool bEnabled = true);
	bool			AddToRow(int32 iRow, Ptr<CComponent> pComponent, int iColumn = 0, int iColumnSpan = 1, int iWidthWeight = 0);
	int32			AddItem(Ptr<CComponent> pItem, bool bEnabled = true);
	bool			RemoveAllComponents(void) override;  //Removes every row.
	int32			NumRows(void) const;
	virtual void	SetRowEnabled(int32 iRow, bool bEnabled);
	bool			IsRowEnabled(int32 iRow);

	bool			Select(int32 iRow);
	int32			GetSelected(void) const;
	void			SetMultiSelect(bool bMultiSelect);
	bool			IsMultiSelect(void) const;
	bool			IsRowSelected(int32 iRow);
	virtual int32	NumSelected(void);
	void			SelectRange(int32 iFrom, int32 iTo);
	void			ToggleRow(int32 iRow);
	void			SelectAll(void);
	int32			GetHover(void) const;
	void			Activate(void);
	int32			FindRowAt(int x, int y);
	virtual bool	GetRowBounds(int32 iRow, int32* piTop, int32* piHeight);
	void			ShowRow(int32 iRow);

	void			SetTypeToFind(bool bTypeToFind);
	bool			IsTypeToFind(void) const;
	bool			IsFinding(void) const;
	bool			IsFindMatched(void) const;
	const char*		GetFindText(void);
	bool			FindType(char c);
	bool			FindBackspace(void);
	bool			FindNext(int32 iStep);
	void			StopFinding(void);
	virtual bool	GetRowText(int32 iRow, CChars* pszDest);
	Ptr<CComponent>	GetFindNote(void) const;

	void			SetSelectOnHover(bool bSelectOnHover);
	bool			IsSelectOnHover(void) const;
	void			SetDoubleClickActivates(bool bDoubleClickActivates);
	bool			IsDoubleClickActivates(void) const;
	void			SetPageRows(int32 iPageRows);
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	void			SetControlsInRows(bool bControlsInRows);
	//noinspection UnusedLibraryFunction: TestWindowLib's TestList asks it, which the analysed solutions don't build.
	bool			IsControlsInRows(void) const;
	void			SetWrapAround(bool bWrapAround);
	void			SetHighlightColours(ARGB32 sSelected, ARGB32 sHover);
	void			SetHighlightDraws(Ptr<CCanvasDraw> pSelected, Ptr<CCanvasDraw> pHover);
	Ptr<CCanvas>	GetSelectedHighlight(void) const;
	Ptr<CCanvas>	GetHoverHighlight(void) const;

	CComponentEvent<CListContainer>*	GetSelectionEvent(void);
	CComponentEvent<CListContainer>*	GetActivationEvent(void);

	void			Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	Ptr<CComponent>	FindComponentAt(int x, int y) override;
	bool			IsChildDrawn(CComponent* pcChild) override;
	bool			WantsEnter(void) override;
	bool			WantsEscape(void) override;
	void			SetWantsEscape(bool bWantsEscape);

	void			FocusLost(void) override;
	void			MovedOutof(void) override;
	void			MovedOver(int x, int y) override;
	virtual void	ActivateComponent(int x, int y);
	virtual void	ExecuteComponent(int x, int y);
	void			ContextMenuClick(SComponentInputEvent* psEvent);
	SInt32Vec2		GetContextMenuPosition(void) override;
	void			Up(void);
	void			Down(void);
	void			Home(void);
	void			End(void);
	void			DocumentHome(void);
	void			DocumentEnd(void);
	void			PageUp(void);
	void			PageDown(void);
	void			SelectMove(SComponentInputEvent* psEvent);
	virtual void	SelectPress(SComponentInputEvent* psEvent);
	void			SelectAllAction(SComponentInputEvent* psEvent);
	void			Space(void);
	void			FindPrintableAction(SComponentInputEvent* psEvent);
	void			FindBackspaceAction(SComponentInputEvent* psEvent);
	void			FindEscapeAction(SComponentInputEvent* psEvent);

protected:
	virtual void	RowSelected(int32 iRow);  //Called before the listeners are told, iRow is -1 when the selection is cleared.
	virtual void	RowActivated(int32 iRow);  //Called before the listeners are told.
	virtual bool	TakeSpace(void);  //Space does this instead of activating the row, if it answers true (a tree's check box).
	virtual int32	FindRowAtY(int32 y);
	void			SetNumRows(int32 iNumRows);

	void			AddHighlights(void);
	Ptr<CCanvas>	CreateHighlight(Ptr<CClearCanvasDraw> pDraw);
	bool			IsHoverShown(void);
	void			UpdateHighlights(void);
	void			LayoutHighlight(Ptr<CCanvas> pHighlight, int32 iRow);
	int32			FindEnabled(int32 iFrom, int32 iStep);
	void			SelectEnabled(int32 iRow);
	int32			FindMove(EComponentInputCommand eMove);
	void			SelectionChanged(void);
	virtual void	ClearSelected(void);
	int32			GetPageRows(void);
	void			SetHover(int32 iRow);
	bool			IsRowFound(int32 iRow);
	int32			FindMatch(int32 iFrom, int32 iStep);
	void			ShowFindNote(void);
	Ptr<CScrollPane>	FindScrollPane(void);
};


#endif // __LIST_CONTAINER_H__


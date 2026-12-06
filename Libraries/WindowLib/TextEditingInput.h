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
#ifndef __TEXT_EDITING_INPUT_H__
#define __TEXT_EDITING_INPUT_H__
#include "BaseLib/TextEditing.h"
#include "ComponentInputEvent.h"
#include "DoubleClick.h"
#include "NativeCursor.h"


class CComponent;


#define TEXT_DRAG_DISTANCE	4	//Pixels a press in the selection moves before it drags the selected text.


//What the pointer is dragging, from button one's press to its release.
enum ETextEditingDrag
{
	TED_None,
	TED_Characters,		//Selecting by characters, after a single press or a shift press.
	TED_Words,			//Selecting by whole words, after a double click.
	TED_Lines,			//Selecting by whole lines, after a triple click or a press beside the text (StartLineDrag).
	TED_TextPressed,	//Pressed in the selection; not moved far enough to drag the selected text yet.
	TED_Text,			//The selected text is being dragged, a drop caret where it would go.
	TED_Box,			//A box selection, from where it was pressed (StartDragBox).
};


//What undo and redo keys go to instead of the editing, if it's set (CTextEditingInput::SetUndoPresser): a text area
//that shows a change out of view before undoing it (see CRevealingUndo), or an application whose undo goes across its
//texts.  It says when there's something to undo, for the keys and Edit's Undo to be on.
class CTextUndoPresser
{
public:
	virtual void	PressUndo(bool bRedo) = 0;
	virtual bool	CanPressUndo(bool bRedo) = 0;
};


//What enter goes to instead of the editing, if it's set (CTextEditingInput::SetEnterPresser): a text whose enter sends
//what was typed, as a request's box does, rather than starting a line.
class CTextEnterPresser
{
public:
	virtual void	PressEnter(void) = 0;
};


//What a control press on the text goes to instead of extending the selection, if it's set (CTextEditingInput::
//SetLinkPresser): a text whose names can be gone from, as IntelliJ IDEA's Control+click goes to a declaration.  x and
//y are where the press was, relative to the text.
class CTextLinkPresser
{
public:
	virtual void	PressLink(int x, int y) = 0;
};


//What a double click on the text goes to instead of selecting the word under it, if it's set (CTextEditingInput::
//SetDoubleClickPresser): a list of lines that each go somewhere, as IntelliJ IDEA's Build window's messages.  The caret
//is put at x, y (relative to the text) first.
class CTextDoubleClickPresser
{
public:
	virtual void	PressDoubleClick(int x, int y) = 0;
};


//The input actions that edit a text (CTextArea, CTextField): the keys, given as commands, go to the text's
//CTextEditing; the pointer puts the caret and selects; cut, copy and paste use the window's clipboard.  Paste from
//History (Control+Shift+V, as IntelliJ IDEA's) asks the clipboard's history's chooser which of the texts copied
//before to paste, at the next tick as that shows a dialog; what is chosen is the clipboard's text after.  What a box
//selection cuts or copies is put on the clipboard as a block, and a block pasted goes in as a column
//(CTextEditing::PasteBlock).  A double click
//selects the word under the pointer and a triple click its line (with its line feed); dragging on from either selects
//by whole words or lines, keeping the first selected.  A shift press extends the selection by characters.  A line drag
//(StartLineDrag, from a code editor's gutter) selects by whole lines from a press beside the text.  With text drags
//enabled (SetTextDragEnabled), a press in the selection of an editable text that moves more than TEXT_DRAG_DISTANCE
//pixels drags the selected text: the pointer is NC_Move, a drop caret follows it (GetDropPosition) and the release moves the text
//there, or with control held copies it, as one undo step.  Dropped in the selection or at its ends nothing changes,
//and a press in the selection released without dragging puts the caret there.  Escape ends a drag: the text being
//dragged stays where it is, selected; any other drag's selection is cleared.  Shift+Alt (or Alt)
//and button one drag a box selection (StartDragBox); Shift+Alt and the arrows, Home and End move its corner.  A single
//line text has no up and down, pages, tabs, line feeds or line commands.  The pointer's actions can be turned off (a
//text that can't be selected), so its presses go on to the parent.  With an enter presser (SetEnterPresser) Enter
//goes to it, and Enter at Line End (Shift+Enter) is the line feed at the caret that Enter was.  With a link presser
//(SetLinkPresser) a press with control held, and not shift or alt, goes to it and selects nothing; with plain links as
//well (SetPlainLinks) a press and a release without dragging goes to it too, as a link in a page does.  With a double click
//presser (SetDoubleClickPresser) a double click puts the caret where it is and goes to it, and selects nothing.
class CTextEditingInput
{
protected:
	CComponent*				mpcComponent;  //Not held: the text area or field the input reaches.
	CTextEditing*			mpcEditing;  //Not held.
	ETextEditingDrag		meDrag;  //What is being dragged, TED_None when button one isn't held on the text.
	ETextEditingDrag		meStarting;  //What the press that is starting a drag drags (StartDrag); TED_None for a shift press.
	SClickCount				msClicks;
	size					muiOriginStart;  //What the double or triple click selected, kept as a drag goes on.
	size					muiOriginEnd;
	bool					mbTextDragEnabled;
	SInt32Vec2				msPress;  //Where the press in the selection was.
	ENativeCursor			meCursor;  //The component's pointer shape, put back when the selected text stops being dragged.
	size					muiDrop;  //Where the dragged text would be dropped.
	bool					mbDropRowEnd;
	CTextUndoPresser*		mpcUndoPresser;  //Not held, NULL for undo straight to the editing.
	CTextEnterPresser*		mpcEnterPresser;  //Not held, NULL for enter as a line feed.
	CTextLinkPresser*		mpcLinkPresser;  //Not held, NULL for a control press that extends the selection.
	CTextDoubleClickPresser*	mpcDoubleClickPresser;  //Not held, NULL for a double click that selects a word.
	bool					mbPlainLinks;  //A press and release without a drag goes to the link presser too.
	bool					mbPlainPress;  //Button one went down once, on no selection, and hasn't dragged off since.
	SInt32Vec2				msPlainPress;  //Where.

public:
	void	Init(CComponent* pcComponent, CTextEditing* pcEditing, bool bMultiLine);
	void	Kill(void);

	void	SetPointerEnabled(bool bEnabled);
	void	SetTextDragEnabled(bool bEnabled);
	void	SetUndoPresser(CTextUndoPresser* pcPresser);
	void	SetEnterPresser(CTextEnterPresser* pcPresser);
	void	SetLinkPresser(CTextLinkPresser* pcPresser);
	void	SetPlainLinks(bool bPlainLinks);
	void	SetDoubleClickPresser(CTextDoubleClickPresser* pcPresser);
	bool	GetDropPosition(size* puiPosition, bool* pbRowEnd);
	void	FocusLost(void);

	void	PrintableAction(SComponentInputEvent* psEvent);
	void	SpaceAction(SComponentInputEvent* psEvent);
	void	TabAction(SComponentInputEvent* psEvent);
	void	UndoAction(void);
	void	RedoAction(void);
	void	EnterAction(void);
	void	EndEnterAction(void);
	void	MoveLinesUpAction(void);
	void	MoveLinesDownAction(void);
	void	CommentLinesAction(void);
	void	UncommentLinesAction(void);
	void	CutToClipboard(void);
	void	CopyToClipboard(void);
	void	PasteFromClipboard(void);
	void	PasteFromHistory(void);
	void	ChooseAndPaste(void);
	bool	CanPasteFromHistory(void);

protected:
	void	TakeToClipboard(void (CTextEditing::*fTake)(CChars* pszDest));
	void	PasteText(char* szText);

public:

	void	ActivateComponent(int x, int y);
	void	ExecuteComponent(int x, int y);
	void	ContextMenuClick(SComponentInputEvent* psEvent);
	void	StartDragSelect(int x, int y);
	void	StartDragSelectAction(SComponentInputEvent* psEvent);
	void	ContDragSelect(int x, int y);
	void	StopDragSelect(SComponentInputEvent* psEvent);
	void	StartLineDrag(int x, int y, bool bExtend);
	void	StartDragBox(int x, int y);
	void	ClearSelectionAction(void);

protected:
	void	AddActions(CComponent* pcComponent, CTextEditing* pcEditing, bool bMultiLine);
	void	StartDrag(ETextEditingDrag eDrag, int x, int y);
	void	SetDrag(ETextEditingDrag eDrag);
	void	CancelDrag(void);
	bool	IsTextDrag(void) const;
	bool	FindUnitAt(ETextEditingDrag eUnit, int x, int y, size* puiStart, size* puiEnd);
	void	DragByUnit(int x, int y);
	bool	IsInSelection(int x, int y);
	void	DragText(int x, int y);
	void	DropText(int x, int y, bool bCopy);
	void	DragBox(int x, int y);
	int32	FindBoxX(size uiRow, int x);
};


#endif // __TEXT_EDITING_INPUT_H__


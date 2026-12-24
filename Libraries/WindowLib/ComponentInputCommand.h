/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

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
#ifndef __COMPONENT_INPUT_COMMAND_H__
#define __COMPONENT_INPUT_COMMAND_H__
#include "BaseLib/ArrayTemplate.h"


//What a key, chord or pointer button means to a component.  CFocus gives each one to the input actions (IAF_Command) of
//the focussed component and its parents.
enum EComponentInputCommand
{
	CIC_Ignored,

	//Navigation
	CIC_Up,
	CIC_Down,
	CIC_Left,
	CIC_Right,
	CIC_WordLeft,
	CIC_WordRight,
	CIC_Home,
	CIC_End,
	CIC_DocumentHome,
	CIC_DocumentEnd,
	CIC_PageUp,
	CIC_PageDown,
	CIC_LineUp,
	CIC_LineDown,

	//Selection
	CIC_SelectUp,
	CIC_SelectDown,
	CIC_SelectLeft,
	CIC_SelectRight,
	CIC_SelectWordLeft,
	CIC_SelectWordRight,
	CIC_SelectHome,
	CIC_SelectEnd,
	CIC_SelectDocumentHome,
	CIC_SelectDocumentEnd,
	CIC_SelectPageUp,
	CIC_SelectPageDown,
	CIC_ExtendSelection,
	CIC_ShrinkSelection,
	CIC_MatchingBracket,	//The caret to the bracket that pairs with the one it is beside.
	CIC_BlockStart,			//The caret to the start of the block it is in,
	CIC_BlockEnd,			//or its end,
	CIC_SelectBlockStart,	//and those selecting to there.
	CIC_SelectBlockEnd,
	CIC_BoxSelectUp,
	CIC_BoxSelectDown,
	CIC_BoxSelectLeft,
	CIC_BoxSelectRight,
	CIC_BoxSelectHome,
	CIC_BoxSelectEnd,
	CIC_SelectAll,
	CIC_ClearSelection,

	//Typing
	CIC_Space,
	CIC_Tab,
	CIC_BackTab,
	CIC_Enter,
	CIC_HomeEnter,
	CIC_EndEnter,

	//Modification
	CIC_Delete,
	CIC_Backspace,
	CIC_Cut,
	CIC_Copy,
	CIC_Paste,
	CIC_PasteFromHistory,	//Choose what to paste from the clipboard's history (CClipboardHistory).
	CIC_Duplicate,
	CIC_DeleteWordRemainingLeft,
	CIC_DeleteWordRemainingRight,
	CIC_DeleteLine,  //Control+Y, as IntelliJ's.
	CIC_MoveLinesUp,  //The caret's line or the selected lines change places with the line before them,
	CIC_MoveLinesDown,  //or after them: Control+Shift+Up and Down.
	CIC_CommentLines,  //Comment out the caret's line or the selected lines: Control+K then C, as Visual Studio's.
	CIC_UncommentLines,  //Uncomment them: Control+K then U.
	CIC_CommentBlock,  //Make the selection a block comment, or stop it being one: Control+Shift+/.
	CIC_Undo,
	CIC_Redo,  //Control+Shift+Z, as IntelliJ's.
	CIC_ToggleInsert,  //An editor's keys for insert and overwrite (bound in the Editor context); the insert key does it itself elsewhere.

	//Differences
	CIC_NextDifference,  //F7.
	CIC_PreviousDifference,  //Shift+F7.
	CIC_AcceptLeftChange,  //A merge's change at the caret, its left side taken: Control+Alt+R, as IntelliJ's.
	CIC_AcceptRightChange,  //Its right side taken: Control+Alt+A, as IntelliJ's.
	CIC_IgnoreLeftChange,  //Its left side left out: Control+Alt+Shift+R.
	CIC_IgnoreRightChange,  //Its right side left out: Control+Alt+Shift+A.

	//Components
	CIC_Command,  //Keys bound to an application's command (CCommand); the event's szName is the keys.
	CIC_CommandReleased,  //Those keys let go, with the same szName and szContext: a held command's (CCommand::IsHeld) ends.
	CIC_ActivateComponent,
	CIC_ExecuteComponent,
	CIC_ContextMenu,  //The right button: a click, so the component under the pointer is focussed first.
	CIC_ContextMenuKey,  //The Menu key or Shift+F10: for the focussed component.
	CIC_CloseDocument,  //Control+F4: the active document closes.
	CIC_HideToolWindow,  //Shift+Escape: the active tool window is hidden.
	CIC_ToggleFullscreen,  //No standard keys (a game binds Alt+Enter): the window goes fullscreen or back, if nothing takes it.
	CIC_JumpToSource,  //F4, as IntelliJ IDEA's: what is selected is gone to, as double clicking a list's or tree's row does.
	CIC_Include,  //Insert outside an editor, as IntelliJ IDEA's results: what Delete excluded is included again.
	CIC_StartDragScroll,
	CIC_ContDragScroll,  //The pointer moved during a drag; only CFocus gives these, to the drag component.
	CIC_StopDragScroll,
	CIC_StartDragSelect,
	CIC_StartDragBox,		//A press that drags a box selection (stopped as CIC_StopDragSelect).
	CIC_ContDragSelect,
	CIC_StopDragSelect,
	CIC_Hover,
	CIC_WheelUp,  //The wheel goes to the component under the pointer, not the focussed one.
	CIC_WheelDown,
	CIC_WheelLeft,
	CIC_WheelRight,
};


//The command a source gives when it is pressed, or when it is released; a device keeps them apart.
class CInputSourceDesc;
class CComponentInputCommand
{
public:
	EComponentInputCommand		meCommand;
	CInputSourceDesc*			mpcSource;

	void	Init(EComponentInputCommand eCommand, CInputSourceDesc* pcSource);
	void	Kill(void);
};


typedef CArrayTemplate<CComponentInputCommand>	CArrayComponentInputCommand;


#endif // __COMPONENT_INPUT_COMMAND_H__


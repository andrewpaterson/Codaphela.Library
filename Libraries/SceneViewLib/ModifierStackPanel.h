/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MODIFIER_STACK_PANEL_H__
#define __MODIFIER_STACK_PANEL_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Array.h"
#include "SupportLib/MeshEditor.h"
#include "WindowLib/Button.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/ListContainer.h"
#include "WindowLib/ScrollPane.h"
#include "ModifierParameterRows.h"


#define MODIFIER_STACK_PANEL_WIDTH			280		//Pixels across, the rollout's fields included.
#define MODIFIER_STACK_PANEL_SPARE_ROWS		3		//Empty rows below the stack list's last, for modifiers to come.
#define MODIFIER_STACK_PANEL_MAX_ROWS		10		//The stack list's rows shown, spare ones included, before it scrolls.
#define MODIFIER_STACK_PANEL_LIST_RADIUS	4		//Of the stack list's box's corners and its rows' highlights, as the buttons' corners.
#define MODIFIER_STACK_PANEL_LIST_INSET		2		//Pixels between the stack list's box and its rows, and its highlights and their sides.
#define MODIFIER_STACK_PANEL_BUTTON_SPACER	12		//Pixels between Remove and Up, more than between Up and Down, so that Remove stands apart.


typedef CArray<CMeshModifier>	CArrayMeshModifier;


//A modifier stack as 3ds Max shows one, beside a view: the modifiers its editors share, a list to add one from and the
//selected one's parameters in a rollout under them.  From the top: the "Modifier list" combo box, which adds the modifier
//chosen above the selected one (above the mesh when the mesh is selected); the stack, the last modifier at the top and
//"Mesh", the editors' own meshes, at the bottom, each modifier's row with its on/off box (as 3ds Max's light bulb: a
//click on it doesn't select the row, CListContainer::SetControlsInRows); Remove, Up and Down for the selected modifier;
//"Show end result", which off shows each editor's output only up to the selected modifier
//(CMeshModifierStack::SetShown); then the rollout: the selected modifier's parameters (CMeshModifier::GetParameter), or
//the meshes' faces, corners, UV layers and skins when the mesh is selected; and under it the faces before and after the
//stacks, and how long they took.  They're packed at the top, the height they don't need left empty under them.
//
//It acts on every editor it's given (SetEditors).  The rows are the modifiers all of their stacks have, in the same
//order: one object in several stacks (an instanced modifier), or one in each of the same class.  A row shows the first
//editor's, and a change to it is the same change to each.  What it adds is one object in all of the stacks, or one in
//each (SetInstanced), above the selected modifier in each stack, or on top of each stack if the top row's selected.
//Given none it's empty: no rows and no rollout.  A program that changes the stacks itself (an undo of a change made here) says so
//(StacksChanged): the rows are made again from them, the same row selected if there are as many and the top one if
//not, and "Show end result" applied as it is; it isn't a change of the panel's, so there's no changed event.
//
//A program whose stacks start and end with modifiers of its own says so (SetFixed), as HCP65-Sculpt's mesh a shape at the
//bottom and unwrap and bake at the top.  The ones at the bottom are shown as one row in the Mesh row's place, named as the
//program says (SetBaseName), as 3ds Max shows a base object: it can't be removed, moved or turned off, nothing is added
//under it, and its rollout is their parameters, numbered on from one modifier's to the next, with a note over them if the
//program gives one (SetBaseNote).  If the editors' aren't of the same classes it has no parameters.  The ones at the top aren't shown at all, and are always shown in the stacks
//(CMeshModifierStack::SetAlwaysShown): "Show end result" off passes over the modifiers above the selected one and still runs
//those.  A program whose outputs are made elsewhere, whose stacks the counts would make them again, turns the counts off
//(SetCountsShown).  One that shows something modifiers do nothing to turns the "Modifier list" off (SetAddable) and its settings are
//still there.  The rows of the rollout are CModifierParameterRows'.  After each change the stacks are touched and the
//changed event is called, for whoever draws them; the counts are made after the event that changed them, posted to the
//window, so changes that come together (a number field dragged) make the outputs once.  A page that picks a mesh gives it
//the one editor picked (CSceneCanvasDraw::PickAt). Design page: Docs/libraries/supportlib/scenes.md
class CModifierStackPanel : public CGridContainer
{
CONSTRUCTABLE(CModifierStackPanel);
DESTRUCTABLE(CModifierStackPanel);
protected:
	SDialogLook*							mpsLook;  //Not held.
	Ptr<CComboBox>							mpAdd;
	Ptr<CListContainer>						mpList;
	Ptr<CScrollPane>						mpListPane;
	Ptr<CButton>							mpRemove;
	Ptr<CButton>							mpUp;
	Ptr<CButton>							mpDown;
	Ptr<CCheckBox>							mpEndResult;
	Ptr<CForm>								mpRollout;
	Ptr<CLabel>								mpCounts;
	CArray<CMeshEditor>						mapEditors;
	CArray<CArrayMeshModifier>				mapModifiers;  //The panel's, in their stacks' order: the first is at the bottom of the list.  Each has every editor's own, in mapEditors' order.
	bool									mbSameBases;  //The modifiers of each stack's base row are of the same classes.
	bool									mbInstanced;  //A modifier added is one object in every stack.
	Ptr<CModifierParameterRows>				mpRows;  //The rollout's parameter fields.
	CArray<CCheckBox>						mapEnabled;  //Each modifier's on/off box, in its row of the list, in mapModifiers' order,
	CArray<CLabel>							mapNames;  //and its name beside it.
	int32									miFixedBelow;  //The modifiers at the bottom of each stack shown as its base row,
	int32									miHiddenAbove;  //and those at the top not shown.
	CChars									mszBase;  //The base row's name: "Mesh" unless the program says.
	CChars									mszBaseNote;  //Over its parameters, empty for none.
	int32									miSelected;  //The selected modifier's index in mapModifiers, -1 for the base row.
	bool									mbCountsPosted;
	bool									mbCountsShown;  //The faces line is shown, and kept up to date.
	CComponentEvent<CModifierStackPanel>	mcChanged;

public:
	void									Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void									Class(void) override;
	void									Free(void) override;

	void									SetFixed(int32 iBelow, int32 iAbove);  //Before SetEditors.
	void									SetBaseName(const char* szName);
	void									SetBaseNote(const char* szNote);
	void									SetInstanced(bool bInstanced);
	void									SetCountsShown(bool bShown);
	void									SetAddable(bool bAddable);
	void									SetSize(float64 fSize);
	const char*								GetBaseName(void);
	const char*								GetBaseNote(void);
	void									SetEditors(CArray<CMeshEditor>* papEditors, float64 fSize);
	void									StacksChanged(void);  //The program changed its editors' stacks (an undo): no change event.
	int32									NumModifiers(void);
	Ptr<CMeshModifier>						GetModifier(int32 iIndex);
	int32									GetSelected(void) const;
	int32									GetSelectedIn(size uiEditor);  //Where the selected row's modifier is in the stack of the uiEditor'th of SetEditors', -1 for the base row.
	Ptr<CMenuContainer>						CreateListMenu(void);  //The list's context menu, empty, for the program to fill: the right button selects the row it's pressed on first.
	bool									AddModifier(int32 iListed);
	void									Select(int32 iModifier);
	bool									RemoveSelected(void);
	bool									MoveSelected(bool bUp);
	void									SetModifierEnabled(int32 iModifier, bool bEnabled);
	bool									IsModifierEnabled(int32 iModifier);
	void									SetShowEndResult(bool bEndResult);
	void									SetParameter(int32 iParameter, float64 fValue);  //The selected row's.
	CComponentEvent<CModifierStackPanel>*	GetChangeEvent(void);
	void									UpdateCounts(void);
	Ptr<CComponent>							GetParameterField(int32 iParameter);  //The rollout's field for the selected row's parameter, NULL if none.
	const char*								GetCounts(void);  //The counts line, under the rollout.
	Ptr<CCheckBox>							GetEnabledBox(int32 iModifier);  //The on/off box in its row, NULL if none.

	void									AddChosen(CComboBox* pcAdd);
	void									ListSelected(CListContainer* pcList);
	void									RemoveClicked(CButton* pcButton);
	void									UpClicked(CButton* pcButton);
	void									DownClicked(CButton* pcButton);
	void									EndResultChanged(CCheckBox* pcBox);
	void									EnabledChanged(CCheckBox* pcBox);
	void									ParameterChanged(CModifierParameterRows* pcRows);

protected:
	void									ListModifiers(void);
	bool									HaveSameBases(void);
	int										FindLike(size uiEditor, Ptr<CMeshModifier> pModifier, int iBelow);
	Ptr<CMeshModifier>						GetModifierOf(int32 iModifier, size uiEditor);
	int										IndexIn(int32 iModifier, size uiEditor);
	int32									RowOf(int32 iModifier);
	void									FillList(void);
	void									SizeListPane(void);
	void									FillRollout(void);
	void									FillMeshRollout(void);
	void									FillBaseRollout(void);
	Ptr<CMeshModifier>						FindRowParameter(int32 iParameter, int32* piModifierParameter);
	void									ParameterSet(Ptr<CMeshModifier> pModifier, int32 iParameter);
	void									ApplyShown(void);
	void									Changed(void);
	void									ShowEnabled(int32 iModifier);
};


#endif // __MODIFIER_STACK_PANEL_H__

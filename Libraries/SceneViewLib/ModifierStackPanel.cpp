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
#include "BaseLib/Chars.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshModifierList.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/RoundedBoxCanvasDraw.h"
#include "WindowLib/Window.h"
#include "ModifierStackPanel.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	Ptr<CGridContainer>	pButtons;
	Ptr<CFillContainer>	pSpare;
	Ptr<CFillContainer>	pListBox;
	Ptr<CFillContainer>	pListInside;
	Ptr<CCanvas>		pListBorder;
	Ptr<CCanvas>		pListFace;
	Ptr<CWindowTheme>	pTheme;
	SInsets				sInsets;
	int32				iGap;
	int32				i;

	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	SetDesiredSize(MODIFIER_STACK_PANEL_WIDTH, -1);
	mpsLook = psLook;
	mapEditors.Init();
	mapModifiers.Init();
	maFields.Init();
	mapFieldModifiers.Init();
	maiFieldParameters.Init();
	mapEnabled.Init();
	mapNames.Init();
	mfSize = 1;
	miFixedBelow = 0;
	miHiddenAbove = 0;
	mszBase.Init("Mesh");
	mbCountsShown = true;
	miSelected = -1;
	mbCountsPosted = false;
	mcChanged.Init();

	pTheme = psLook->pcTheme;
	iGap = pTheme->GetMetric(TM_DialogRowGap);

	OLMallocHeld<CComboBox>(Lifetime(), mpAdd, pWindow, pTheme);
	mpAdd->AddItem("Modifier list");
	for (i = 0; i < NumListedMeshModifiers(); i++)
	{
		mpAdd->AddItem(GetListedMeshModifier(i)->szName);
	}
	mpAdd->Select(0);
	mpAdd->SetAlignment(CSH_Stretch, CSV_Center);
	mpAdd->GetSelectionEvent()->Add(this, &CModifierStackPanel::AddChosen);

	sInsets.Init(MODIFIER_STACK_PANEL_LIST_INSET, 0);
	OLMallocHeld<CListContainer>(Lifetime(), mpList, pWindow, pTheme);
	mpList->SetAlignment(CSH_Stretch, CSV_Top);
	mpList->SetControlsInRows(true);
	mpList->SetHighlightDraws(OLMalloc<CRoundedBoxCanvasDraw>(Lifetime(), pTheme->GetColour(TC_ListSelected), MODIFIER_STACK_PANEL_LIST_RADIUS, &sInsets), OLMalloc<CRoundedBoxCanvasDraw>(Lifetime(), pTheme->GetColour(TC_ListHover), MODIFIER_STACK_PANEL_LIST_RADIUS, &sInsets));
	OLMallocHeld<CScrollPane>(Lifetime(), mpListPane, pWindow, pTheme);
	mpListPane->SetContent(mpList);
	mpListPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	//The list in a box like a text area's: a line of the border colour round the editor colour, its corners rounded as
	//the buttons' are.
	sInsets.Init(0, 0);
	pListBorder = OLMalloc<CCanvas>(Lifetime(), pWindow, OLMalloc<CRoundedBoxCanvasDraw>(Lifetime(), pTheme->GetColour(TC_Border), MODIFIER_STACK_PANEL_LIST_RADIUS, &sInsets));
	pListBorder->SetTransparent(true);
	pListBorder->SetAlignment(CSH_Stretch, CSV_Stretch);
	sInsets.Init(1, 1);
	pListFace = OLMalloc<CCanvas>(Lifetime(), pWindow, OLMalloc<CRoundedBoxCanvasDraw>(Lifetime(), pTheme->GetColour(TC_Editor), MODIFIER_STACK_PANEL_LIST_RADIUS - 1, &sInsets));
	pListFace->SetTransparent(true);
	pListFace->SetAlignment(CSH_Stretch, CSV_Stretch);
	pListInside = OLMalloc<CFillContainer>(Lifetime(), pWindow);
	pListInside->SetInsets(MODIFIER_STACK_PANEL_LIST_INSET, MODIFIER_STACK_PANEL_LIST_INSET, MODIFIER_STACK_PANEL_LIST_INSET, MODIFIER_STACK_PANEL_LIST_INSET);
	pListInside->SetAlignment(CSH_Stretch, CSV_Stretch);
	pListInside->AddComponent(mpListPane);
	pListBox = OLMalloc<CFillContainer>(Lifetime(), pWindow);
	pListBox->SetAlignment(CSH_Stretch, CSV_Stretch);
	pListBox->AddComponent(pListBorder);
	pListBox->AddComponent(pListFace);
	pListBox->AddComponent(pListInside);

	OLMallocHeld<CButton>(Lifetime(), mpRemove, pWindow, pTheme, "Remove");
	mpRemove->GetClickEvent()->Add(this, &CModifierStackPanel::RemoveClicked);
	OLMallocHeld<CButton>(Lifetime(), mpUp, pWindow, pTheme, "Up");
	mpUp->GetClickEvent()->Add(this, &CModifierStackPanel::UpClicked);
	OLMallocHeld<CButton>(Lifetime(), mpDown, pWindow, pTheme, "Down");
	mpDown->GetClickEvent()->Add(this, &CModifierStackPanel::DownClicked);
	//No width of their own, so the row is shared out equally rather than each starting at its caption's width.
	mpRemove->SetDesiredSize(0, -1);
	mpUp->SetDesiredSize(0, -1);
	mpDown->SetDesiredSize(0, -1);
	mpRemove->SetAlignment(CSH_Stretch, CSV_Center);
	mpUp->SetAlignment(CSH_Stretch, CSV_Center);
	mpDown->SetAlignment(CSH_Stretch, CSV_Center);
	pButtons = OLMalloc<CGridContainer>(Lifetime(), pWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	pButtons->AddComponent(mpRemove, 0, 0, 1, 1, 1, 0);
	pButtons->AddGap(1, 0, MODIFIER_STACK_PANEL_BUTTON_SPACER, 1);
	pButtons->AddComponent(mpUp, 2, 0, 1, 1, 1, 0);
	pButtons->AddGap(3, 0, iGap, 1);
	pButtons->AddComponent(mpDown, 4, 0, 1, 1, 1, 0);

	OLMallocHeld<CCheckBox>(Lifetime(), mpEndResult, pWindow, pTheme, "Show end result", true);
	mpEndResult->SetAlignment(CSH_Left, CSV_Center);
	mpEndResult->GetChangeEvent()->Add(this, &CModifierStackPanel::EndResultChanged);

	OLMallocHeld<CForm>(Lifetime(), mpRollout, pWindow, psLook);
	OLMallocHeld<CLabel>(Lifetime(), mpCounts, pWindow, psLook->pcDimFont, "No meshes.");
	mpCounts->SetAlignment(CSH_Left, CSV_Center);

	AddComponent(mpAdd, 0, 0, 1, 1, 1, 0);
	AddGap(0, 1, 1, iGap);
	AddComponent(pListBox, 0, 2, 1, 1, 1, 0);
	AddGap(0, 3, 1, iGap);
	AddComponent(pButtons, 0, 4, 1, 1, 1, 0);
	AddGap(0, 5, 1, iGap);
	AddComponent(mpEndResult, 0, 6, 1, 1, 1, 0);
	AddGap(0, 7, 1, iGap);
	AddComponent(mpRollout, 0, 8, 1, 1, 1, 0);
	AddGap(0, 9, 1, iGap);
	AddComponent(mpCounts, 0, 10, 1, 1, 1, 0);

	//Takes the height the parts above don't need, so they're packed at the top.
	pSpare = OLMalloc<CFillContainer>(Lifetime(), pWindow);
	pSpare->SetDesiredSize(0, 0);
	AddComponent(pSpare, 0, 11, 1, 1, 0, 1);

	FillList();
	FillRollout();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::Class(void)
{
	CGridContainer::Class();

	U_Pointer(mpsLook);
	M_Pointer(mpAdd);
	M_Pointer(mpList);
	M_Pointer(mpListPane);
	M_Pointer(mpRemove);
	M_Pointer(mpUp);
	M_Pointer(mpDown);
	M_Pointer(mpEndResult);
	M_Pointer(mpRollout);
	M_Pointer(mpCounts);
	M_Pointer(mpBaseComponent);
	M_Embedded(mapEditors);
	M_Embedded(mapModifiers);
	M_Embedded(maFields);
	M_Embedded(mapFieldModifiers);
	U_Unknown(CArrayInt, maiFieldParameters);
	M_Embedded(mapEnabled);
	M_Embedded(mapNames);
	U_Float64(mfSize);
	U_Int32(miFixedBelow);
	U_Int32(miHiddenAbove);
	U_Unknown(CChars, mszBase);
	U_Int32(miSelected);
	U_Bool(mbCountsPosted);
	U_Bool(mbCountsShown);
	U_Unknown(CComponentEvent<CModifierStackPanel>, mcChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::Free(void)
{
	if (mbCountsPosted && mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	mcChanged.Kill();
	maiFieldParameters.Kill();
	mszBase.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The editors' stacks start with iBelow modifiers of the program's own,
// shown as the base row, and end with iAbove not shown.  For the editors
// it's given next.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetFixed(int32 iBelow, int32 iAbove)
{
	miFixedBelow = (iBelow > 0) ? iBelow : 0;
	miHiddenAbove = (iAbove > 0) ? iAbove : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The base row's name, shown at once.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetBaseName(const char* szName)
{
	mszBase.Set(szName);
	FillList();
	if (miSelected < 0)
	{
		FillRollout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent is at the top of the base row's rollout, over its
// parameters, until another is or NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetBaseComponent(Ptr<CComponent> pComponent)
{
	if (pComponent == mpBaseComponent)
	{
		return;
	}
	mpBaseComponent = pComponent;
	if (miSelected < 0)
	{
		FillRollout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The faces line under the rollout, shown by default.  Off, it's taken
// away and the outputs aren't asked for: for a program whose stacks would
// make them again, which another thread makes.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetCountsShown(bool bShown)
{
	if (bShown == mbCountsShown)
	{
		return;
	}
	mbCountsShown = bShown;
	if (mbCountsShown)
	{
		AddComponent(mpCounts, 0, 10, 1, 1, 1, 0);
	}
	else
	{
		RemoveComponent(mpCounts);
		if (mbCountsPosted && mpWindow.IsNotNull())
		{
			mpWindow->CancelPosted(this);
			mbCountsPosted = false;
		}
	}
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// The size a distance is a share of, for a scene whose size changes: the
// rollout's distances are shown as shares of it from now, and what's
// added is made for it.  The modifiers' own distances aren't changed.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetSize(float64 fSize)
{
	if (fSize == mfSize)
	{
		return;
	}
	mfSize = fSize;
	FillRollout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CModifierStackPanel::GetBaseName(void)
{
	return mszBase.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The editors it acts on, and the size a distance is a share of (a
// scene's radius).  Its modifiers are the first editor's, but for the
// fixed ones (SetFixed), the top one selected.  Each stack's top fixed
// modifiers are made always shown.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetEditors(CArray<CMeshEditor>* papEditors, float64 fSize)
{
	Ptr<CMeshEditor>	pEditor;
	size				i;
	int					j;
	int					iNumModifiers;

	mapEditors.RemoveAll();
	for (i = 0; i < papEditors->NumElements(); i++)
	{
		pEditor = papEditors->Get(i);
		mapEditors.Add(pEditor);
		iNumModifiers = pEditor->mcModifiers.NumModifiers();
		for (j = iNumModifiers - miHiddenAbove; j < iNumModifiers; j++)
		{
			pEditor->mcModifiers.SetAlwaysShown(j, true);
		}
	}
	ListModifiers();

	mfSize = (fSize > 0) ? fSize : 1;
	miSelected = NumModifiers() - 1;
	mpEndResult->SetTicked(true);
	ApplyShown();
	FillList();
	FillRollout();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The program changed the stacks itself, as an undo does: the rows are
// made again from the first editor's.  As many as there were, the same
// row is selected (an undo of a parameter shows the same rollout);
// otherwise the top one, as SetEditors selects it (a modifier added
// again).  "Show end result" is applied to them as it is.  Not a change
// of the panel's, so the changed event isn't called: whoever changed
// them knows.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::StacksChanged(void)
{
	int32	iNumModifiers;

	iNumModifiers = NumModifiers();
	ListModifiers();
	if (iNumModifiers != NumModifiers())
	{
		miSelected = NumModifiers() - 1;
	}
	ApplyShown();
	FillList();
	FillRollout();
}


//////////////////////////////////////////////////////////////////////////
//
// The panel's modifiers are the first editor's but for the fixed ones.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::ListModifiers(void)
{
	Ptr<CMeshEditor>	pEditor;
	int					j;
	int					iNumModifiers;

	mapModifiers.RemoveAll();
	if (mapEditors.NumElements() > 0)
	{
		pEditor = mapEditors.Get(0);
		iNumModifiers = pEditor->mcModifiers.NumModifiers();
		for (j = miFixedBelow; j < iNumModifiers - miHiddenAbove; j++)
		{
			mapModifiers.Add(pEditor->mcModifiers.GetModifier(j));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CModifierStackPanel::NumModifiers(void)
{
	return (int32)mapModifiers.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// In their stacks' order, the first at the bottom of the list.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CModifierStackPanel::GetModifier(int32 iIndex)
{
	if ((iIndex < 0) || (iIndex >= NumModifiers()))
	{
		return NULL;
	}
	return mapModifiers.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected modifier's index, -1 for the mesh.
//
//////////////////////////////////////////////////////////////////////////
int32 CModifierStackPanel::GetSelected(void) const
{
	return miSelected;
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier listed at iListed (MeshModifierList.h), made with its
// defaults and put above the selected one in every editor's stack (above
// the fixed ones at the bottom, below those at the top), then selected.
// False if there's no such modifier or no editor.
//
//////////////////////////////////////////////////////////////////////////
bool CModifierStackPanel::AddModifier(int32 iListed)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshModifier>	pSelected;
	Ptr<CMeshEditor>	pEditor;
	CMeshModifierStack*	pcStack;
	size				i;
	int					iIndex;

	if (mapEditors.NumElements() == 0)
	{
		return false;
	}
	pModifier = MakeListedMeshModifier(Lifetime(), iListed, mfSize);
	if (pModifier.IsNull())
	{
		return false;
	}

	pSelected = GetModifier(miSelected);
	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		pcStack = &pEditor->mcModifiers;
		if (pSelected.IsNull())
		{
			iIndex = miFixedBelow;
		}
		else
		{
			iIndex = pcStack->IndexOf(pSelected);
			iIndex = (iIndex >= 0) ? iIndex + 1 : pcStack->NumModifiers() - miHiddenAbove;
		}
		pcStack->InsertModifier(iIndex, pModifier);
	}

	miSelected++;
	mapModifiers.Insert(miSelected, pModifier);
	ApplyShown();
	FillList();
	FillRollout();
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// iModifier's index in mapModifiers, -1 for the base row.  With "Show
// end result" off the editors' outputs are made up to it.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::Select(int32 iModifier)
{
	int32	iRow;

	if ((iModifier < -1) || (iModifier >= NumModifiers()))
	{
		return;
	}

	miSelected = iModifier;
	iRow = (miSelected >= 0) ? NumModifiers() - 1 - miSelected : NumModifiers();
	mpList->GetSelectionEvent()->Remove(this);
	mpList->Select(iRow);
	mpList->GetSelectionEvent()->Add(this, &CModifierStackPanel::ListSelected);
	ApplyShown();
	FillRollout();
	if (!mpEndResult->IsTicked())
	{
		Changed();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selected modifier taken out of every stack, the one below it
// selected.  False if the base row is selected.
//
//////////////////////////////////////////////////////////////////////////
bool CModifierStackPanel::RemoveSelected(void)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshEditor>	pEditor;
	size				i;

	pModifier = GetModifier(miSelected);
	if (pModifier.IsNull())
	{
		return false;
	}

	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		pEditor->mcModifiers.RemoveModifier(pEditor->mcModifiers.IndexOf(pModifier));
	}
	mapModifiers.RemoveAt(miSelected);
	miSelected--;
	ApplyShown();
	FillList();
	FillRollout();
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The selected modifier moved up the list (later in the stacks) or down
// it, past the next modifier, in every stack that has both.  False if it
// can't go that way.
//
//////////////////////////////////////////////////////////////////////////
bool CModifierStackPanel::MoveSelected(bool bUp)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshModifier>	pOther;
	Ptr<CMeshEditor>	pEditor;
	size				i;
	int32				iTo;
	int					iFrom;
	int					iPast;

	iTo = bUp ? miSelected + 1 : miSelected - 1;
	pModifier = GetModifier(miSelected);
	pOther = GetModifier(iTo);
	if (pModifier.IsNull() || pOther.IsNull())
	{
		return false;
	}

	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		iFrom = pEditor->mcModifiers.IndexOf(pModifier);
		iPast = pEditor->mcModifiers.IndexOf(pOther);
		if ((iFrom >= 0) && (iPast >= 0))
		{
			pEditor->mcModifiers.MoveModifier(iFrom, iPast);
		}
	}
	mapModifiers.RemoveAt(miSelected);
	mapModifiers.Insert(iTo, pModifier);
	miSelected = iTo;
	ApplyShown();
	FillList();
	FillRollout();
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier on or off in every stack, its row's box ticked to say so and
// its name dimmed when it's off.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetModifierEnabled(int32 iModifier, bool bEnabled)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshEditor>	pEditor;
	size				i;

	pModifier = GetModifier(iModifier);
	if (pModifier.IsNull())
	{
		return;
	}

	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		pEditor->mcModifiers.SetEnabled(pEditor->mcModifiers.IndexOf(pModifier), bEnabled);
	}
	ShowEnabled(iModifier);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// As the first editor's stack says, which the others' match.  True for a
// modifier that isn't in it.
//
//////////////////////////////////////////////////////////////////////////
bool CModifierStackPanel::IsModifierEnabled(int32 iModifier)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshEditor>	pEditor;
	int					iIndex;

	pModifier = GetModifier(iModifier);
	if (pModifier.IsNull() || (mapEditors.NumElements() == 0))
	{
		return true;
	}
	pEditor = mapEditors.Get(0);
	iIndex = pEditor->mcModifiers.IndexOf(pModifier);
	return (iIndex < 0) || pEditor->mcModifiers.IsEnabled(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetShowEndResult(bool bEndResult)
{
	mpEndResult->SetTicked(bEndResult);
	ApplyShown();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The selected row's parameter (FindRowParameter), in its modifier's own
// units (a distance in the mesh's).
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetParameter(int32 iParameter, float64 fValue)
{
	Ptr<CMeshModifier>	pModifier;
	int32				iModifierParameter;

	pModifier = FindRowParameter(iParameter, &iModifierParameter);
	if (pModifier.IsNotNull())
	{
		SetModifierParameter(pModifier, iModifierParameter, fValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier whose parameter the selected row's iParameter'th is, and
// which of its parameters: the selected modifier's, or the base row's
// fixed modifiers', numbered on from one to the next, of the first
// editor's stack.  NULL if there's no such parameter.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CModifierStackPanel::FindRowParameter(int32 iParameter, int32* piModifierParameter)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshEditor>	pEditor;
	int32				i;
	int32				iNumParameters;

	if (iParameter < 0)
	{
		return NULL;
	}
	pModifier = GetModifier(miSelected);
	if (pModifier.IsNotNull())
	{
		*piModifierParameter = iParameter;
		return (iParameter < pModifier->NumParameters()) ? pModifier : NULL;
	}

	if (mapEditors.NumElements() == 0)
	{
		return NULL;
	}
	pEditor = mapEditors.Get(0);
	for (i = 0; (i < miFixedBelow) && (i < pEditor->mcModifiers.NumModifiers()); i++)
	{
		pModifier = pEditor->mcModifiers.GetModifier(i);
		iNumParameters = pModifier->NumParameters();
		if (iParameter < iNumParameters)
		{
			*piModifierParameter = iParameter;
			return pModifier;
		}
		iParameter -= iNumParameters;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pModifier's parameter, and every stack it's in touched.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SetModifierParameter(Ptr<CMeshModifier> pModifier, int32 iParameter, float64 fValue)
{
	Ptr<CMeshEditor>	pEditor;
	size				i;

	pModifier->SetParameterValue(iParameter, fValue);
	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		if (pEditor->mcModifiers.IndexOf(pModifier) >= 0)
		{
			pEditor->mcModifiers.Touch();
		}
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Called after each change, for whoever draws the editors.
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CModifierStackPanel>* CModifierStackPanel::GetChangeEvent(void)
{
	return &mcChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The faces of the editors' meshes and of their outputs, and how long the
// outputs took to make.  Posted after a change, so the outputs are made
// once for changes that come together; whoever draws them then has them.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::UpdateCounts(void)
{
	Ptr<CMeshEditor>	pEditor;
	CChars				szCounts;
	size				i;
	int64				iStart;
	int64				iMilliseconds;
	int64				iBefore;
	int64				iAfter;

	mbCountsPosted = false;
	if (mapEditors.NumElements() == 0)
	{
		mpCounts->SetText("No meshes.");
		return;
	}

	iBefore = 0;
	iAfter = 0;
	iStart = GetDebugTickCount();
	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		iBefore += pEditor->mcModifiers.GetSource()->NumFaces();
		iAfter += pEditor->GetOutput()->NumFaces();
	}
	iMilliseconds = GetDebugTickCount() - iStart;

	szCounts.Init("Faces: ");
	szCounts.Append(iBefore);
	szCounts.Append(" -> ");
	szCounts.Append(iAfter);
	szCounts.Append(" in ");
	szCounts.Append(iMilliseconds);
	szCounts.Append(" ms");
	mpCounts->SetText(szCounts.Text());
	szCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A number field, a check box or a combo box, as the parameter's kind
// says.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CModifierStackPanel::GetParameterField(int32 iParameter)
{
	if ((iParameter < 0) || ((size)iParameter >= maFields.NumElements()))
	{
		return NULL;
	}
	return maFields.Get(iParameter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CModifierStackPanel::GetCounts(void)
{
	return mpCounts->GetText();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCheckBox> CModifierStackPanel::GetEnabledBox(int32 iModifier)
{
	if ((iModifier < 0) || ((size)iModifier >= mapEnabled.NumElements()))
	{
		return NULL;
	}
	return mapEnabled.Get(iModifier);
}


//////////////////////////////////////////////////////////////////////////
//
// The first item is the list's title, "Modifier list": choosing another
// adds that modifier and shows the title again.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::AddChosen(CComboBox* pcAdd)
{
	int32	iChosen;

	iChosen = pcAdd->GetSelected();
	pcAdd->Select(0);
	if (iChosen > 0)
	{
		AddModifier(iChosen - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The list's rows are the modifiers top first, then the mesh.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::ListSelected(CListContainer* pcList)
{
	int32	iRow;
	int32	iModifier;

	iRow = pcList->GetSelected();
	if (iRow < 0)
	{
		return;
	}
	iModifier = NumModifiers() - 1 - iRow;
	Select((iModifier >= 0) ? iModifier : -1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::RemoveClicked(CButton* pcButton)
{
	RemoveSelected();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::UpClicked(CButton* pcButton)
{
	MoveSelected(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::DownClicked(CButton* pcButton)
{
	MoveSelected(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::EndResultChanged(CCheckBox* pcBox)
{
	SetShowEndResult(pcBox->IsTicked());
}


//////////////////////////////////////////////////////////////////////////
//
// A row's box, which turns its modifier on or off without selecting it.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::EnabledChanged(CCheckBox* pcBox)
{
	size	i;

	for (i = 0; i < mapEnabled.NumElements(); i++)
	{
		if (&mapEnabled.Get(i) == pcBox)
		{
			SetModifierEnabled((int32)i, pcBox->IsTicked());
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A number field's value is shown in its parameter's shown units.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::NumberChanged(CNumberField* pcField)
{
	Ptr<CMeshModifier>	pModifier;
	int32				iField;
	int32				iParameter;

	iField = FindField(pcField);
	if (iField < 0)
	{
		return;
	}
	pModifier = mapFieldModifiers.Get(iField);
	iParameter = maiFieldParameters.GetValue(iField);
	SetModifierParameter(pModifier, iParameter, pcField->GetValue() / ShownScale(pModifier->GetParameter(iParameter)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::BoxChanged(CCheckBox* pcBox)
{
	int32	iField;

	iField = FindField(pcBox);
	if (iField >= 0)
	{
		SetModifierParameter(mapFieldModifiers.Get(iField), maiFieldParameters.GetValue(iField), pcBox->IsTicked() ? 1 : 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::ChoiceChanged(CComboBox* pcChoice)
{
	int32	iField;

	iField = FindField(pcChoice);
	if (iField >= 0)
	{
		SetModifierParameter(mapFieldModifiers.Get(iField), maiFieldParameters.GetValue(iField), pcChoice->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each modifier, top first, its on/off box then its name, then
// the base row; the selected one's row selected.  No rows with no
// editors.  The list's own selecting isn't heard.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::FillList(void)
{
	Ptr<CCheckBox>	pBox;
	Ptr<CLabel>		pLabel;
	int32			i;
	int32			iRow;

	mpList->GetSelectionEvent()->Remove(this);
	mpList->RemoveAllComponents();
	mapEnabled.RemoveAll();
	mapNames.RemoveAll();
	for (i = NumModifiers() - 1; i >= 0; i--)
	{
		iRow = mpList->AddRow();
		pBox = OLMalloc<CCheckBox>(Lifetime(), mpWindow, mpsLook->pcTheme, "", true);
		pBox->SetAlignment(CSH_Left, CSV_Center);
		pBox->GetChangeEvent()->Add(this, &CModifierStackPanel::EnabledChanged);
		pLabel = OLMalloc<CLabel>(Lifetime(), mpWindow, mpsLook->pcTheme->GetFont(), "");
		pLabel->SetAlignment(CSH_Left, CSV_Center);
		mpList->AddToRow(iRow, pBox, 0);
		mpList->AddToRow(iRow, pLabel, 1, 1, 1);
		mapEnabled.Insert(0, pBox);
		mapNames.Insert(0, pLabel);
	}
	for (i = 0; i < NumModifiers(); i++)
	{
		ShowEnabled(i);
	}
	if (mapEditors.NumElements() == 0)
	{
		mpList->GetSelectionEvent()->Add(this, &CModifierStackPanel::ListSelected);
		mpList->InvalidateLayout();
		return;  //The pane stays the size it was.
	}
	iRow = mpList->AddRow();
	pLabel = OLMalloc<CLabel>(Lifetime(), mpWindow, mpsLook->pcTheme->GetFont(), mszBase.Text());
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	mpList->AddToRow(iRow, pLabel, 1, 1, 1);

	mpList->Select((miSelected >= 0) ? NumModifiers() - 1 - miSelected : NumModifiers());
	mpList->GetSelectionEvent()->Add(this, &CModifierStackPanel::ListSelected);
	mpList->InvalidateLayout();
	SizeListPane();
}


//////////////////////////////////////////////////////////////////////////
//
// The list's pane shows its rows and MODIFIER_STACK_PANEL_SPARE_ROWS more,
// but no more than MODIFIER_STACK_PANEL_MAX_ROWS: a longer stack scrolls.
// A row is the list's height over its rows, which are never none when
// this is called: the base row is always there.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::SizeListPane(void)
{
	int32	iNumRows;
	int32	iHeight;
	int32	iShown;

	iNumRows = mpList->NumRows();
	iHeight = mpList->GetDesiredSize().y;
	iShown = iNumRows + MODIFIER_STACK_PANEL_SPARE_ROWS;
	if (iShown > MODIFIER_STACK_PANEL_MAX_ROWS)
	{
		iShown = MODIFIER_STACK_PANEL_MAX_ROWS;
	}
	mpListPane->SetDesiredSize(-1, (iHeight * iShown) / iNumRows);
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier's row as it is: its box ticked if it's on, its name dim and
// marked if it's off.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::ShowEnabled(int32 iModifier)
{
	Ptr<CMeshModifier>	pModifier;
	CChars				szName;
	bool				bEnabled;

	pModifier = GetModifier(iModifier);
	if (pModifier.IsNull() || ((size)iModifier >= mapEnabled.NumElements()))
	{
		return;
	}

	bEnabled = IsModifierEnabled(iModifier);
	mapEnabled.Get(iModifier)->SetTicked(bEnabled);
	szName.Init(GetMeshModifierName(&pModifier));
	if (bEnabled)
	{
		mapNames.Get(iModifier)->SetFontAndText(mpsLook->pcTheme->GetFont(), szName.Text());
	}
	else
	{
		szName.Append(" (off)");
		mapNames.Get(iModifier)->SetFontAndText(mpsLook->pcDimFont, szName.Text());
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selected modifier's parameters, or the base row's: its fixed
// modifiers' parameters, or the meshes' counts with none fixed.  Nothing
// with no editors.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::FillRollout(void)
{
	Ptr<CMeshModifier>	pModifier;
	int32				i;
	int32				iNumParameters;

	mpRollout->RemoveAllRows();
	maFields.RemoveAll();
	mapFieldModifiers.RemoveAll();
	maiFieldParameters.RemoveAll();
	if (mapEditors.NumElements() == 0)
	{
		mpRollout->InvalidateLayout();
		return;
	}

	pModifier = GetModifier(miSelected);
	if (pModifier.IsNull() && (miFixedBelow > 0))
	{
		FillBaseRollout();
	}
	else if (pModifier.IsNull())
	{
		FillMeshRollout();
	}
	else
	{
		mpRollout->AddDivider(GetMeshModifierName(&pModifier));
		iNumParameters = pModifier->NumParameters();
		for (i = 0; i < iNumParameters; i++)
		{
			AddParameterField(pModifier, i);
		}
		if (iNumParameters == 0)
		{
			mpRollout->AddText("It has no settings.", true);
		}
	}
	mpRollout->InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// The base row's name, and the parameters of the fixed modifiers at the
// bottom of the first editor's stack.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::FillBaseRollout(void)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMeshEditor>	pEditor;
	int32				i;
	int32				j;
	int32				iNumParameters;

	mpRollout->AddDivider(mszBase.Text());
	if (mpBaseComponent.IsNotNull())
	{
		mpRollout->AddRow(NULL, mpBaseComponent);
	}
	if (mapEditors.NumElements() > 0)
	{
		pEditor = mapEditors.Get(0);
		for (i = 0; (i < miFixedBelow) && (i < pEditor->mcModifiers.NumModifiers()); i++)
		{
			pModifier = pEditor->mcModifiers.GetModifier(i);
			iNumParameters = pModifier->NumParameters();
			for (j = 0; j < iNumParameters; j++)
			{
				AddParameterField(pModifier, j);
			}
		}
	}
	if ((maFields.NumElements() == 0) && mpBaseComponent.IsNull())
	{
		mpRollout->AddText("It has no settings.", true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many meshes, their faces and corners, the most UV layers one has
// and how many are skinned.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::FillMeshRollout(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	CChars				szLine;
	size				i;
	int64				iFaces;
	int64				iCorners;
	size				uiLayers;
	size				uiSkinned;

	mpRollout->AddDivider("Mesh");
	iFaces = 0;
	iCorners = 0;
	uiLayers = 0;
	uiSkinned = 0;
	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		pMesh = pEditor->mcModifiers.GetSource();
		if (pMesh.IsNotNull())
		{
			iFaces += pMesh->NumFaces();
			iCorners += pMesh->NumCorners();
			if (pMesh->mcUVs.mcLayers.NumElements() > uiLayers)
			{
				uiLayers = pMesh->mcUVs.mcLayers.NumElements();
			}
			if (pMesh->mcSkin.InUse())
			{
				uiSkinned++;
			}
		}
	}

	szLine.Init("Meshes: ");
	szLine.Append(mapEditors.NumElements());
	mpRollout->AddText(szLine.Text(), false);
	szLine.Set("Faces: ");
	szLine.Append(iFaces);
	mpRollout->AddText(szLine.Text(), false);
	szLine.Set("Corners: ");
	szLine.Append(iCorners);
	mpRollout->AddText(szLine.Text(), false);
	szLine.Set("UV layers: ");
	szLine.Append(uiLayers);
	mpRollout->AddText(szLine.Text(), false);
	szLine.Set("Skinned: ");
	szLine.Append(uiSkinned);
	mpRollout->AddText(szLine.Text(), false);
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A number field for a float or a whole number, its name saying its
// units; a check box for a bool; a combo box for a choice.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::AddParameterField(Ptr<CMeshModifier> pModifier, int32 iParameter)
{
	const SMeshModifierParameter*	psParameter;
	Ptr<CNumberField>				pNumber;
	Ptr<CCheckBox>					pBox;
	Ptr<CComboBox>					pChoice;
	CChars							szName;
	float64							fValue;
	float64							fScale;
	int32							i;

	psParameter = pModifier->GetParameter(iParameter);
	fValue = pModifier->GetParameterValue(iParameter);
	if (psParameter->eKind == MMPK_Bool)
	{
		pBox = OLMalloc<CCheckBox>(Lifetime(), mpWindow, mpsLook->pcTheme, psParameter->szName, fValue != 0);
		pBox->SetAlignment(CSH_Left, CSV_Center);
		pBox->GetChangeEvent()->Add(this, &CModifierStackPanel::BoxChanged);
		mpRollout->AddRow(NULL, pBox);
		maFields.Add(pBox);
	}
	else if (psParameter->eKind == MMPK_Choice)
	{
		pChoice = OLMalloc<CComboBox>(Lifetime(), mpWindow, mpsLook->pcTheme);
		for (i = 0; i < psParameter->iNumChoices; i++)
		{
			pChoice->AddItem(psParameter->paszChoices[i]);
		}
		pChoice->Select((int32)fValue);
		pChoice->SetAlignment(CSH_Stretch, CSV_Center);
		pChoice->GetSelectionEvent()->Add(this, &CModifierStackPanel::ChoiceChanged);
		mpRollout->AddRow(psParameter->szName, pChoice);
		maFields.Add(pChoice);
	}
	else
	{
		fScale = ShownScale(psParameter);
		szName.Init(psParameter->szName);
		if (psParameter->eUnits == MMPU_Distance)
		{
			szName.Append(" (%)");
		}
		else if (psParameter->eUnits == MMPU_Degrees)
		{
			szName.Append(" (degrees)");
		}
		pNumber = OLMalloc<CNumberField>(Lifetime(), mpWindow, mpsLook->pcTheme, szName.Text(), fValue * fScale);
		szName.Kill();
		pNumber->SetWhole(psParameter->eKind == MMPK_Whole);
		if (psParameter->eUnits == MMPU_Distance)
		{
			pNumber->SetRange(psParameter->fMinimum * 100.0, psParameter->fMaximum * 100.0);
		}
		else
		{
			pNumber->SetRange(psParameter->fMinimum, psParameter->fMaximum);
		}
		pNumber->SetValue(fValue * fScale);
		pNumber->SetAlignment(CSH_Stretch, CSV_Center);
		pNumber->GetChangeEvent()->Add(this, &CModifierStackPanel::NumberChanged);
		mpRollout->AddRow(NULL, pNumber);
		maFields.Add(pNumber);
	}
	mapFieldModifiers.Add(pModifier);
	maiFieldParameters.Add(iParameter);
}


//////////////////////////////////////////////////////////////////////////
//
// The index of a rollout field in maFields, -1 if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
int32 CModifierStackPanel::FindField(CComponent* pcField)
{
	size	i;

	for (i = 0; i < maFields.NumElements(); i++)
	{
		if (&maFields.Get(i) == pcField)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// What a parameter's value is multiplied by to show it: a distance as a
// percentage of the size.
//
//////////////////////////////////////////////////////////////////////////
float64 CModifierStackPanel::ShownScale(const SMeshModifierParameter* psParameter)
{
	if ((psParameter != NULL) && (psParameter->eUnits == MMPU_Distance))
	{
		return 100.0 / mfSize;
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Every stack's output made of all its modifiers, or with "Show end
// result" off of those up to the selected one (the base row's for the
// base row), and of those always shown.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::ApplyShown(void)
{
	Ptr<CMeshModifier>	pSelected;
	Ptr<CMeshEditor>	pEditor;
	size				i;
	int					iIndex;

	pSelected = GetModifier(miSelected);
	for (i = 0; i < mapEditors.NumElements(); i++)
	{
		pEditor = mapEditors.Get(i);
		if (mpEndResult->IsTicked())
		{
			pEditor->mcModifiers.SetShown(MESH_MODIFIER_STACK_ALL);
		}
		else if (pSelected.IsNull())
		{
			pEditor->mcModifiers.SetShown(miFixedBelow);
		}
		else
		{
			iIndex = pEditor->mcModifiers.IndexOf(pSelected);
			pEditor->mcModifiers.SetShown((iIndex >= 0) ? iIndex + 1 : MESH_MODIFIER_STACK_ALL);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever draws the editors is told, and the counts are posted.
//
//////////////////////////////////////////////////////////////////////////
void CModifierStackPanel::Changed(void)
{
	mcChanged.Call(this);
	if (mbCountsShown && !mbCountsPosted && mpWindow.IsNotNull())
	{
		mbCountsPosted = true;
		mpWindow->Post(this, &CModifierStackPanel::UpdateCounts);
	}
}

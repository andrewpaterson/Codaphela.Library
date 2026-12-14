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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "Window.h"
#include "ComboBox.h"




//////////////////////////////////////////////////////////////////////////
//
// The list is a menu in the theme's combo box menu style and the theme's
// chevron is drawn on the right of the face.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	PreInit();

	CImageBorderContainer::Init(pWindow, pTheme->GetButtonImages(BL_Normal), pTheme->GetMetric(TM_FieldPaddingX), pTheme->GetMetric(TM_FieldPaddingY));
	mpStyle = pTheme->GetComboMenuStyle();
	mpFont = pTheme->GetFont();
	mcSelectionChanged.Init();
	miSelected = -1;
	miChevronGap = pTheme->GetMetric(TM_ComboChevronGap);
	mbEnabled = true;
	SetCanGetFocus(true);

	OMallocHeld<CGridContainer>(mpContent, pWindow);
	mpContent->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpPadded->AddComponent(mpContent);

	//The text stretches across its cell, the chevron's column keeping its width: given less room than it needs, the
	//text is shortened with an ellipsis rather than pushing the chevron out.
	OMallocHeld<CLabel>(mpText, pWindow, mpFont, "");
	mpText->SetAlignment(CSH_Stretch, CSV_Center);
	mpText->SetShortens(true);
	mpContent->AddComponent(mpText, 0, 0, 1, 1, 1, 0);
	OMallocHeld<CIconComponent>(mpChevron, pWindow, pTheme->GetImage(TI_DownChevron), pTheme->GetMetric(TM_ComboChevronWidth));
	mpChevron->SetCelAlignment(CSH_Right, CSV_Center);
	mpChevron->SetAlignment(CSH_Right, CSV_Center);
	mpContent->AddComponent(mpChevron, 1, 0);

	OMallocHeld<CMenuContainer>(mpMenu, pWindow, pTheme, mpStyle);

	UpdateFaceSize();
	AddInputAction(CIC_ActivateComponent, this, &CComboBox::ActivateComponent);
	AddInputAction(CIC_Space, this, &CComboBox::Open);
	AddInputAction(CIC_Up, this, &CComboBox::Up);
	AddInputAction(CIC_Down, this, &CComboBox::Down);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Class(void)
{
	CImageBorderContainer::Class();

	M_Pointer(mpStyle);
	M_Pointer(mpFont);
	M_Pointer(mpContent);
	M_Pointer(mpText);
	M_Pointer(mpChevron);
	M_Pointer(mpMenu);
	U_Unknown(CComponentEvent<CComboBox>, mcSelectionChanged);
	U_Int32(miSelected);
	U_Bool(mbEnabled);
	U_Int32(miChevronGap);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Free(void)
{
	mcSelectionChanged.Kill();
	CImageBorderContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComboBox::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComboBox::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The first item added is chosen.
//
//////////////////////////////////////////////////////////////////////////
size CComboBox::AddItem(const char* szText)
{
	mpMenu->AddItem(szText);
	if (miSelected == -1)
	{
		Select(0);
	}
	UpdateFaceSize();
	return mpMenu->NumItems() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of paszTexts added as an item, in order (AddItem).
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::AddItems(CArrayChars* paszTexts)
{
	size	i;

	for (i = 0; i < paszTexts->NumElements(); i++)
	{
		AddItem(paszTexts->GetText(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves nothing chosen.  The selection event isn't called.  It can be
// called from the selection event, to show other items.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::RemoveAllItems(void)
{
	mpMenu->RemoveAllItems();
	Select(-1);
	UpdateFaceSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CComboBox::NumItems(void)
{
	return mpMenu->NumItems();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CComboBox::GetItemText(size uiIndex)
{
	if (uiIndex >= mpMenu->NumItems())
	{
		return NULL;
	}
	return mpMenu->GetItem(uiIndex)->GetText();
}


//////////////////////////////////////////////////////////////////////////
//
// -1 chooses nothing.  The selection event isn't called.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Select(int32 iIndex)
{
	if ((iIndex < -1) || (iIndex >= (int32)mpMenu->NumItems()))
	{
		return;
	}
	miSelected = iIndex;
	mpText->SetText(iIndex == -1 ? "" : GetItemText(iIndex));

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The first item whose text is szText chosen, as Select chooses it (the
// selection event isn't called).  False, and the choice left as it was,
// if no item's is.
//
//////////////////////////////////////////////////////////////////////////
bool CComboBox::SelectText(const char* szText, bool bCaseSensitive)
{
	size	i;
	int		iCompare;

	for (i = 0; i < mpMenu->NumItems(); i++)
	{
		iCompare = bCaseSensitive ? StringCompare(GetItemText(i), szText) : StringInsensitiveCompare(GetItemText(i), szText);
		if (iCompare == 0)
		{
			Select((int32)i);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Chooses the item and calls the selection event if it is another one.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Choose(int32 iIndex)
{
	if (iIndex != miSelected)
	{
		Select(iIndex);
		mcSelectionChanged.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CComboBox::GetSelectedText(void)
{
	if (miSelected == -1)
	{
		return NULL;
	}
	return GetItemText(miSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// The face is wide enough for the widest item, a gap and the chevron, and
// a line high, plus the padding.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CComboBox::GetContentSize(void)
{
	size		i;
	int32		iWidth;
	int32		iMaxWidth;

	iMaxWidth = 0;
	for (i = 0; i < mpMenu->NumItems(); i++)
	{
		iWidth = (int32)mpFont->CalculateWidth(GetItemText(i));
		if (iWidth > iMaxWidth)
		{
			iMaxWidth = iWidth;
		}
	}
	return SInt32Vec2(iMaxWidth + miChevronGap + mpChevron->GetDesiredSize().x, mpFont->GetLineHeight());
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the list below the combo box, as wide as it, with the chosen item
// selected.  The list takes the keys.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Open(void)
{
	SInt32Vec2	sPosition;
	int32		iWidth;

	if (!mbEnabled || IsOpen() || (mpMenu->NumItems() == 0))
	{
		return;
	}

	iWidth = GetActualSize().x - mpStyle->GetMenuInsets()->GetLeftAndRight();
	mpMenu->SetDesiredSize(iWidth, -1);
	sPosition.Init(GetPosition().x, GetPosition().y + GetActualSize().y);
	mpMenu->Open(sPosition, this, true);
	if (miSelected != -1)
	{
		mpMenu->Select(mpMenu->GetItemRow(mpMenu->GetItem(miSelected)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Close(void)
{
	if (IsOpen())
	{
		mpMenu->Close();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComboBox::IsOpen(void)
{
	return mpMenu->IsOpen();
}


//////////////////////////////////////////////////////////////////////////
//
// An item in the list was clicked, the list has already closed.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::PopupItemClicked(Ptr<CComponent> pContent, Ptr<CComponent> pItem)
{
	size	i;

	if (pContent != mpMenu)
	{
		return;
	}

	for (i = 0; i < mpMenu->NumItems(); i++)
	{
		if (&mpMenu->GetItem(i) == &pItem)
		{
			Choose((int32)i);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The keys come back to the combo box when its list closes.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::PopupClosed(Ptr<CComponent> pContent)
{
	CImageBorderContainer::PopupClosed(pContent);
	if (pContent == mpMenu)
	{
		mpWindow->GetFocus()->SetFocus(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Called when another item is chosen, from the list or with up and down,
// with the combo box: pCombo->GetSelectionEvent()->Add(this,
// &CMyContent::TypeChosen).  Select doesn't call it.
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CComboBox>* CComboBox::GetSelectionEvent(void)
{
	return &mcSelectionChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Focus goes to the list while it is open.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::FocusOrMouseOverChanged(void)
{
	UpdateLook();
}


//////////////////////////////////////////////////////////////////////////
//
// Enter clicks the window's default button.
//
//////////////////////////////////////////////////////////////////////////
bool CComboBox::WantsEnter(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Focussed, while the list is open too, has the focus ring.  Otherwise
// mouse over or normal.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::UpdateLook(void)
{
	UpdateBorderState(HasFocus() || IsOpen());
}


//////////////////////////////////////////////////////////////////////////
//
// A press on the combo box, its owner, doesn't close its list so it does
// that itself.
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::ActivateComponent(int x, int y)
{
	if (IsOpen())
	{
		Close();
	}
	else
	{
		Open();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Disabled, the combo box shows its choice in the dim font, can't be
// opened or have its choice changed by the keys, and doesn't take the
// focus (the HCP65 IDE's run configuration while it is debugging).  Its
// choice can still be set by its owner (Select).
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::SetEnabled(bool bEnabled)
{
	if (mbEnabled == bEnabled)
	{
		return;
	}
	mbEnabled = bEnabled;
	if (!bEnabled && IsOpen())
	{
		Close();
	}
	mpText->SetFont(bEnabled ? mpFont : mpStyle->GetDimFont());
	SetCanGetFocus(bEnabled);
	Invalidate();
}


bool CComboBox::IsEnabled(void) const { return mbEnabled; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Up(void)
{
	if (mbEnabled && (miSelected > 0))
	{
		Choose(miSelected - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComboBox::Down(void)
{
	if (mbEnabled && (miSelected + 1 < (int32)mpMenu->NumItems()))
	{
		Choose(miSelected + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CComboBox::GetSelected(void) const { return miSelected; }
Ptr<CMenuContainer> CComboBox::GetMenu(void) const { return mpMenu; }
Ptr<CLabel> CComboBox::GetTextLabel(void) const { return mpText; }
Ptr<CIconComponent> CComboBox::GetChevron(void) const { return mpChevron; }


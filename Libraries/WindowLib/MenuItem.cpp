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
#include "MenuContainer.h"
#include "MenuItem.h"
#include "ComponentInput.h"
#include "Window.h"
#include "RoundedBoxCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// pIcon and pSubMenu can be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::Init(Ptr<CWindow> pWindow, Ptr<CMenuStyle> pStyle, const char* szText, Ptr<CImageCel> pIcon, Ptr<CMenuContainer> pSubMenu)
{
	int32	iLabelHeight;

	PreInit();

	CGridContainer::Init(pWindow);
	mcClicked.Init();
	SetSizedByContent(true);
	mpStyle = pStyle;
	mpSubMenu = pSubMenu;
	mpMenu = NULL;
	miTag = -1;
	mbEnabled = true;
	meShortcut = CIC_Ignored;
	mpCommand = NULL;
	mpOwnIcon = pIcon;
	mpFrame = NULL;
	mbChecked = false;

	//The label is a line of the font high, the icon column is as tall as that with the padding above and below it, so
	//every item is the same height whether or not it has an icon.
	OMallocHeld<CLabel>(mpLabel, pWindow, pStyle->GetFont(), szText == NULL ? "" : szText);
	mpLabel->SetAlignment(CSH_Left, CSV_Center);
	iLabelHeight = mpLabel->GetDesiredSize().y;

	OMallocHeld<CIconComponent>(mpIcon, pWindow, pIcon, pStyle->GetIconWidth(), iLabelHeight + pStyle->GetItemPadding() * 2);
	mpIcon->SetAlignment(CSH_Left, CSV_Center);

	OMallocHeld<CLabel>(mpShortcut, pWindow, pStyle->GetDimFont(), "");
	mpShortcut->SetAlignment(CSH_Right, CSV_Center);

	OMallocHeld<CIconComponent>(mpChevron, pWindow, pSubMenu.IsNotNull() ? pStyle->GetChevron() : Ptr<CImageCel>(), pStyle->GetChevronWidth(), -1);
	mpChevron->SetAlignment(CSH_Right, CSV_Center);

	CGridContainer::AddComponent(mpIcon, 0, 0);
	CGridContainer::AddComponent(mpLabel, 1, 0, 1, 1, 1, 0);
	CGridContainer::AddComponent(mpShortcut, 2, 0);
	CGridContainer::AddComponent(mpChevron, 3, 0);

	SetAlignment(CSH_Stretch, CSV_Stretch);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpStyle);
	M_Pointer(mpIcon);
	M_Pointer(mpOwnIcon);
	M_Pointer(mpFrame);
	U_Bool(mbChecked);
	M_Pointer(mpLabel);
	M_Pointer(mpShortcut);
	M_Pointer(mpChevron);
	M_Pointer(mpSubMenu);
	M_Pointer(mpMenu);
	U_Int32(miTag);
	U_Bool(mbEnabled);
	U_Enum(meShortcut);
	M_Pointer(mpCommand);
	U_Unknown(CComponentEvent<CMenuItem>, mcClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::Free(void)
{
	if (mpMenu.IsNotNull())
	{
		mpMenu->GetOpeningEvent()->Remove(this);
	}
	mcClicked.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuItem::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuItem::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetText(const char* szText)
{
	mpLabel->SetText(szText == NULL ? "" : szText);

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL takes the icon away, leaving its column empty.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetIcon(Ptr<CImageCel> pIcon)
{
	mpOwnIcon = pIcon;
	mpFrame = NULL;
	ShowChecked();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMenuItem::GetText(void) { return mpLabel->GetText(); }
Ptr<CImageCel> CMenuItem::GetIcon(void) { return mpOwnIcon; }
Ptr<CMenuContainer> CMenuItem::GetSubMenu(void) const { return mpSubMenu; }
bool CMenuItem::HasSubMenu(void) const { return mpSubMenu.IsNotNull(); }
Ptr<CIconComponent> CMenuItem::GetIconComponent(void) const { return mpIcon; }
Ptr<CLabel> CMenuItem::GetLabel(void) const { return mpLabel; }
Ptr<CLabel> CMenuItem::GetShortcutLabel(void) const { return mpShortcut; }
bool CMenuItem::IsEnabled(void) const { return mbEnabled; }
bool CMenuItem::IsChecked(void) const { return mbChecked; }


//////////////////////////////////////////////////////////////////////////
//
// The keys that do what the item does, "Ctrl+Z" say, shown on its right.
// It's only shown: the keys are the component input's.  NULL or "" shows
// none.  Prefer SetShortcut(eCommand), which can't show other keys than
// the window's.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetShortcut(const char* szShortcut)
{
	SetShortcutCommand(CIC_Ignored);
	ShowShortcut(szShortcut);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys that give eCommand in the window are shown on the item's right
// (CComponentInput::GetShortcutText), none if no key does.  They are
// looked up again each time the item's menu opens: the window's keys may
// be given after its menus are made.  CIC_Ignored shows none.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetShortcut(EComponentInputCommand eCommand)
{
	SetShortcutCommand(eCommand);
	MenuOpening();
}


//////////////////////////////////////////////////////////////////////////
//
// The command whose keys are shown, and the item listens for its menu
// opening only while there is one.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetShortcutCommand(EComponentInputCommand eCommand)
{
	meShortcut = eCommand;
	UpdateOpeningListener();
}


//////////////////////////////////////////////////////////////////////////
//
// The item is brought up to date as its menu opens when it shows a
// command's keys or runs an application command: its keys, whether it is
// enabled and whether it is on.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::UpdateOpeningListener(void)
{
	if (mpMenu.IsNotNull())
	{
		mpMenu->GetOpeningEvent()->Remove(this);
		if ((meShortcut != CIC_Ignored) || mpCommand.IsNotNull())
		{
			mpMenu->GetOpeningEvent()->Add(this, &CMenuItem::MenuOpening);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The item runs pCommand when it is clicked, and as its menu opens shows
// the command's keys and is enabled as the command can run.  NULL for
// none.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetCommand(Ptr<CCommand> pCommand)
{
	mpCommand = pCommand;
	UpdateOpeningListener();
	MenuOpening();
}


//////////////////////////////////////////////////////////////////////////
//
// The keys of the item's command shown, as the window has them now.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::MenuOpening(void)
{
	CChars				szKeys;
	CComponentInput*	pcInput;

	szKeys.Init();
	pcInput = mpWindow->GetComponentInput();
	if (mpCommand.IsNotNull())
	{
		SetEnabled(mpCommand->IsEnabled());
		SetChecked(mpCommand->IsChecked());
		mpCommand->AppendKeysText(&szKeys, pcInput);
	}
	else if ((meShortcut != CIC_Ignored) && (pcInput != NULL))
	{
		pcInput->GetShortcutText(meShortcut, &szKeys);
	}
	ShowShortcut(szKeys.Text());
	szKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szShortcut shown on the item's right, a gap apart from the longest
// label; NULL or "" shows none.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::ShowShortcut(const char* szShortcut)
{
	CChars	szText;

	szText.Init();
	if ((szShortcut != NULL) && (szShortcut[0] != '\0'))
	{
		szText.Append(MENU_ITEM_SHORTCUT_GAP);
		szText.Append(szShortcut);
	}
	mpShortcut->SetText(szText.Text());
	szText.Kill();

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Without the gap.
//
//////////////////////////////////////////////////////////////////////////
const char* CMenuItem::GetShortcut(void)
{
	const char*	szText;

	szText = mpShortcut->GetText();
	if (szText[0] == '\0')
	{
		return szText;
	}
	return &szText[StrLen(MENU_ITEM_SHORTCUT_GAP)];
}


//////////////////////////////////////////////////////////////////////////
//
// A disabled item's text is drawn in the style's dim font and, in its
// menu, its row can't be selected, moved over or clicked: it is the
// menu's SetRowEnabled for the item's row.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetEnabled(bool bEnabled)
{
	if (mpMenu.IsNotNull())
	{
		mpMenu->SetRowEnabled(mpMenu->GetItemRow(this), bEnabled);
	}
	else
	{
		ShowEnabled(bEnabled);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An item that is on shows it, as IntelliJ's menus do: a tick in its icon
// column if it has no icon, else its icon in a rounded frame of the menu
// bar's hover colour, the look of a toolbar button whose command is on.
// An item made from a command is set from the command's IsChecked as its
// menu opens.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetChecked(bool bChecked)
{
	if (mbChecked != bChecked)
	{
		mbChecked = bChecked;
		ShowChecked();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The icon column as the item's icon and on state say.  The frame is a
// square round the icon, MENU_ITEM_FRAME_PADDING wider on each side,
// centred in the column as the icon is.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::ShowChecked(void)
{
	SInt32Vec2	sColumn;
	SInt32Vec2	sCel;
	SInsets		sInsets;
	int32		iLeft;
	int32		iTop;

	if (mbChecked && mpOwnIcon.IsNull())
	{
		mpIcon->SetCel(mpStyle->GetTick());
		mpIcon->SetBacking(NULL);
	}
	else
	{
		mpIcon->SetCel(mpOwnIcon);
		if (mbChecked)
		{
			if (mpFrame.IsNull())
			{
				sColumn = mpIcon->GetDesiredSize();
				sCel.x = mpOwnIcon->GetSubImage()->GetFullWidth() + MENU_ITEM_FRAME_PADDING * 2;
				sCel.y = mpOwnIcon->GetSubImage()->GetFullHeight() + MENU_ITEM_FRAME_PADDING * 2;
				sCel.x = (sCel.x < sColumn.x) ? sCel.x : sColumn.x;
				sCel.y = (sCel.y < sColumn.y) ? sCel.y : sColumn.y;
				iLeft = (sColumn.x - sCel.x) / 2;
				iTop = (sColumn.y - sCel.y) / 2;
				sInsets.Init(iTop, sColumn.x - sCel.x - iLeft, sColumn.y - sCel.y - iTop, iLeft);
				OMallocHeld<CRoundedBoxCanvasDraw>(mpFrame, mpStyle->GetHover(), mpStyle->GetSelectionRadius(), &sInsets);
			}
			mpIcon->SetBacking(mpFrame);
		}
		else
		{
			mpIcon->SetBacking(NULL);
		}
	}

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The item is drawn enabled or, in the dim font, disabled.  Its menu
// calls this as its row is enabled or disabled.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::ShowEnabled(bool bEnabled)
{
	if (mbEnabled != bEnabled)
	{
		mbEnabled = bEnabled;
		mpLabel->SetFont(bEnabled ? mpStyle->GetFont() : mpStyle->GetDimFont());
	}
}
Ptr<CIconComponent> CMenuItem::GetChevronComponent(void) const { return mpChevron; }


//////////////////////////////////////////////////////////////////////////
//
// A number of the menu's maker's own, so a click is known by what the
// item does rather than by its text.
//
//////////////////////////////////////////////////////////////////////////
void CMenuItem::SetTag(int32 iTag) { miTag = iTag; }
int32 CMenuItem::GetTag(void) const { return miTag; }
Ptr<CCommand> CMenuItem::GetCommand(void) const { return mpCommand; }


//////////////////////////////////////////////////////////////////////////
//
// Called with the item when it is clicked, before the item click events
// of the menus it was reached from: whoever added the item can handle it
// without a menu wide event, in a menu others add items to too.
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CMenuItem>* CMenuItem::GetClickEvent(void) { return &mcClicked; }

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
#include "RoundedBoxCanvasDraw.h"
#include "MenuBar.h"
#include "MenuContainer.h"



//////////////////////////////////////////////////////////////////////////
//
// A menu in the theme's menu style.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	Init(pWindow, pTheme, pTheme->GetMenuStyle());
}


//////////////////////////////////////////////////////////////////////////
//
// The row under the pointer is selected, a rounded block of the style's
// selection colour inset from the menu's sides.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CMenuStyle> pStyle)
{
	SInsets		sInsets;

	PreInit();

	CListContainer::Init(pWindow, pTheme);
	mcItemClicked.Init();
	mcOpening.Init();
	mpStyle = pStyle;
	maItems.Init();
	maiItemRows.Init();
	mpOpener = NULL;
	mpParentMenu = NULL;
	mpMenuBar = NULL;
	mpOpenSubMenu = NULL;
	miOpenSubMenuRow = -1;
	SetSelectOnHover(true);

	sInsets.Init(pStyle->GetSelectionInset(), 0);
	SetHighlightDraws(OMalloc<CRoundedBoxCanvasDraw>(pStyle->GetSelected(), pStyle->GetSelectionRadius(), &sInsets),
					  OMalloc<CRoundedBoxCanvasDraw>(pStyle->GetHover(), pStyle->GetSelectionRadius(), &sInsets));
	AddInputAction(CIC_Left, this, &CMenuContainer::Left);
	AddInputAction(CIC_Right, this, &CMenuContainer::Right);
	AddInputAction(IAF_Wheel, NULL, this, &CMenuContainer::WheelAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Class(void)
{
	CListContainer::Class();

	U_Unknown(CComponentEvent<CMenuItem>, mcItemClicked);
	U_Unknown(CComponentEvent<CMenuContainer>, mcOpening);
	M_Pointer(mpStyle);
	M_Embedded(maItems);
	U_Unknown(CArrayInt, maiItemRows);
	M_Pointer(mpParentMenu);
	M_Pointer(mpMenuBar);
	M_Pointer(mpOpenSubMenu);
	U_Int32(miOpenSubMenuRow);
	M_Pointer(mpOpener);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Free(void)
{
	mcOpening.Kill();
	mcItemClicked.Kill();
	maiItemRows.Kill();
	CListContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuContainer::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuContainer::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pIcon and pSubMenu can be NULL.  A sub menu can only be in one item.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuItem> CMenuContainer::AddItem(const char* szText, Ptr<CImageCel> pIcon, Ptr<CMenuContainer> pSubMenu)
{
	Ptr<CMenuItem>	pItem;
	int32			iRow;

	pItem = OMalloc<CMenuItem>(mpWindow, mpStyle, szText, pIcon, pSubMenu);
	if (pSubMenu.IsNotNull())
	{
		pSubMenu->mpParentMenu = this;
	}
	pItem->mpMenu = this;
	iRow = CListContainer::AddItem(pItem);
	maItems.Add(pItem);
	maiItemRows.Add(iRow);
	return pItem;
}


//////////////////////////////////////////////////////////////////////////
//
// An item that opens a new empty sub menu, in this menu's theme and
// style, returned to add items to; the item is the last (GetItem).  The
// sub menu is made held by its item, so it and its items are built
// attached (RootedBuildPlan.txt).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CMenuContainer::AddSubMenu(const char* szText, Ptr<CImageCel> pIcon)
{
	Ptr<CMenuItem>	pItem;

	pItem = AddItem(szText, pIcon);
	OMallocHeld<CMenuContainer>(pItem->mpSubMenu, mpWindow, mpTheme, mpStyle);
	pItem->mpSubMenu->mpParentMenu = this;
	pItem->mpChevron->SetCel(mpStyle->GetChevron());
	return pItem->mpSubMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// A menu closing is let go of by its popup, but what owns it (its bar's
// item, its item, its context menu or a field) keeps it for the next
// time, so the window needn't hold it (CComponent::LetGo).
//
//////////////////////////////////////////////////////////////////////////
bool CMenuContainer::IsKeptWhenLetGo(CComponent* pcParent)
{
	return IsHeldBesidesChildrenOf(pcParent);
}


//////////////////////////////////////////////////////////////////////////
//
// An item that runs pCommand, with its caption and icon, showing its keys
// and enabled as it can run (see CMenuItem::SetCommand).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuItem> CMenuContainer::AddItem(Ptr<CCommand> pCommand)
{
	Ptr<CMenuItem>	pItem;

	pItem = AddItem(pCommand->GetCaption(), pCommand->GetIcon());
	pItem->SetCommand(pCommand);
	return pItem;
}


//////////////////////////////////////////////////////////////////////////
//
// The item in a disabled row is drawn in the dim font, and the row can't
// be selected, as any list row.  CMenuItem::SetEnabled comes here.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::SetRowEnabled(int32 iRow, bool bEnabled)
{
	Ptr<CMenuItem>	pItem;

	CListContainer::SetRowEnabled(iRow, bEnabled);
	pItem = GetItemInRow(iRow);
	if (pItem.IsNotNull())
	{
		pItem->ShowEnabled(bEnabled);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line across the menu between groups of items.  Its row can't be
// selected.  Returns the row.
//
//////////////////////////////////////////////////////////////////////////
int32 CMenuContainer::AddSeparator(void)
{
	int32						iRow;
	Ptr<CIconComponent>			pSpace;
	Ptr<CRoundedBoxCanvasDraw>	pDraw;
	Ptr<CCanvas>				pLine;
	SInsets						sInsets;

	iRow = AddRow(false);

	//An empty canvas makes the row the separator's height and the line is drawn across the middle of it, stopping short
	//of the menu's sides.
	pSpace = OMalloc<CIconComponent>(mpWindow, Ptr<CImageCel>(), 0, mpStyle->GetSeparatorHeight());
	AddToRow(iRow, pSpace, 0, 1, 1);
	sInsets.Init(mpStyle->GetSeparatorInset(), 0);
	pDraw = OMalloc<CRoundedBoxCanvasDraw>(mpStyle->GetSeparator(), 0, &sInsets);
	pLine = OMalloc<CCanvas>(mpWindow, pDraw);
	pLine->SetTransparent(true);
	pLine->SetDesiredSize(-1, 1);
	pLine->SetAlignment(CSH_Stretch, CSV_Center);
	AddToRow(iRow, pLine, 0, 1, 1);
	return iRow;
}


//////////////////////////////////////////////////////////////////////////
//
// Every row goes, so a combo box can show other items.  An open sub menu
// is closed first.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::RemoveAllItems(void)
{
	CloseSubMenu();
	RemoveAllComponents();
	maItems.RemoveAll();
	maiItemRows.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The item in iRow, or NULL if the row is a separator or doesn't exist.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuItem> CMenuContainer::GetItemInRow(int32 iRow)
{
	size	i;

	for (i = 0; i < maiItemRows.NumElements(); i++)
	{
		if (maiItemRows.GetValue(i) == iRow)
		{
			return maItems.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// -1 if the item isn't in this menu.
//
//////////////////////////////////////////////////////////////////////////
int32 CMenuContainer::GetItemRow(Ptr<CMenuItem> pItem)
{
	size	i;

	for (i = 0; i < maItems.NumElements(); i++)
	{
		if (maItems.Get(i) == pItem)
		{
			return maiItemRows.GetValue(i);
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the menu in a popup with its top left at sPosition, in window
// client space.  pOwner is told when it closes, and is the menu's opener
// (GetOpener) while its opening event is called.  With bFocus the menu
// takes the keys.  Nothing is selected until the pointer or a key picks
// a row.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPopup> CMenuContainer::Open(SInt32Vec2 sPosition, Ptr<CComponent> pOwner, bool bFocus)
{
	Ptr<CPopup>	pPopup;

	Close();
	Reset();
	mpOpener = pOwner;
	mcOpening.Call(this);
	mpOpener = NULL;
	pPopup = mpWindow->OpenPopup(this, sPosition, pOwner);
	pPopup->SetLook(mpStyle->GetMenuBackground(), mpStyle->GetMenuBorder(), mpStyle->GetMenuInsets());
	//Taller than the window, it scrolls rather than squashing its rows, if its theme can draw a scroll bar.
	if (mpTheme->GetScrollBarImages().IsNotNull())
	{
		pPopup->SetScrolls(mpTheme);
	}
	pPopup->Layout(mpWindow->GetPosition(), mpWindow->GetActualSize());
	if (bFocus)
	{
		mpWindow->GetFocus()->SetFocus(this);
	}
	return pPopup;
}


//////////////////////////////////////////////////////////////////////////
//
// A wheel turned over a menu that scrolls closes its open sub menu, which
// would be left beside a row that has moved, and goes on to the scroll
// pane.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::WheelAction(SComponentInputEvent* psEvent)
{
	Ptr<CPopup>	pPopup;

	pPopup = mpWindow->GetPopup(this);
	if (pPopup.IsNotNull() && pPopup->GetScrollPane().IsNotNull() && (pPopup->GetScrollPane()->GetMaximumScrollPosition().y > 0))
	{
		CloseSubMenu();
	}
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the menu and any menu opened from it.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Close(void)
{
	mpWindow->ClosePopup(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuContainer::IsOpen(void)
{
	return mpWindow->IsPopupOpen(this);
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the sub menu of the item in iRow beside this menu, its first
// item level with the item.  With bFocus the sub menu takes the keys with
// its first item selected.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::OpenSubMenu(int32 iRow, bool bFocus)
{
	Ptr<CMenuItem>		pItem;
	Ptr<CMenuContainer>	pSubMenu;
	Ptr<CPopup>			pPopup;
	SInt32Vec2			sPosition;
	int32				iTop;
	int32				iHeight;

	pItem = GetItemInRow(iRow);
	if (pItem.IsNull() || !pItem->HasSubMenu())
	{
		return;
	}
	pPopup = mpWindow->GetPopup(this);
	if (pPopup.IsNull() || !GetTrackBounds(false, (size)iRow, &iTop, &iHeight))
	{
		return;
	}

	pSubMenu = pItem->GetSubMenu();
	if (pSubMenu != mpOpenSubMenu)
	{
		CloseSubMenu();
		sPosition.x = pPopup->GetPosition().x + pPopup->GetActualSize().x;
		sPosition.y = iTop - mpStyle->GetMenuInsets()->aiWidths[BEI_Top];
		pSubMenu->Open(sPosition, this, false);
		mpOpenSubMenu = pSubMenu;
		miOpenSubMenuRow = iRow;
	}

	if (bFocus)
	{
		mpWindow->GetFocus()->SetFocus(pSubMenu);
		pSubMenu->Home();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If the keys were in the sub menu, or a menu opened from it, they come
// back to this menu.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::CloseSubMenu(void)
{
	Ptr<CComponent>		pFocussed;
	Ptr<CMenuContainer>	pSubMenu;

	if (mpOpenSubMenu.IsNull())
	{
		return;
	}

	pFocussed = mpWindow->GetFocus()->GetFocussedComponent();
	if (pFocussed.IsNotNull())
	{
		pSubMenu = mpOpenSubMenu;
		while (pSubMenu.IsNotNull())
		{
			if (pFocussed->IsWithin(pSubMenu))
			{
				mpWindow->GetFocus()->SetFocus(this);
				break;
			}
			pSubMenu = pSubMenu->mpOpenSubMenu;
		}
	}
	mpOpenSubMenu->Close();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::SetMenuBar(Ptr<CMenuBar> pMenuBar)
{
	mpMenuBar = pMenuBar;
}


//////////////////////////////////////////////////////////////////////////
//
// Called when an item in the menu, or in a menu opened from it, is
// clicked, with the item, if the menu wasn't itself opened from another.
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CMenuItem>* CMenuContainer::GetItemClickEvent(void)
{
	return &mcItemClicked;
}


//////////////////////////////////////////////////////////////////////////
//
// The row moved over is selected by the list.  If its item opens a menu
// that menu opens too.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::MovedOver(int x, int y)
{
	Ptr<CMenuItem>	pItem;

	CListContainer::MovedOver(x, y);
	if ((miHover >= 0) && (miHover != miOpenSubMenuRow))
	{
		pItem = GetItemInRow(miHover);
		if (pItem.IsNotNull() && pItem->HasSubMenu())
		{
			OpenSubMenu(miHover, false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Goes back to the menu this one was opened from, or to the menu bar's
// menu on the left.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Left(void)
{
	if (mpParentMenu.IsNotNull())
	{
		mpParentMenu->CloseSubMenu();
	}
	else if (mpMenuBar.IsNotNull())
	{
		mpMenuBar->OpenAdjacentMenu(-1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Goes into the selected item's menu, or to the menu bar's menu on the
// right.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Right(void)
{
	Ptr<CMenuItem>	pItem;

	pItem = GetItemInRow(miSelected);
	if (pItem.IsNotNull() && pItem->HasSubMenu())
	{
		OpenSubMenu(miSelected, true);
	}
	else if (mpMenuBar.IsNotNull() && mpParentMenu.IsNull())
	{
		mpMenuBar->OpenAdjacentMenu(1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::PopupClosed(Ptr<CComponent> pContent)
{
	CListContainer::PopupClosed(pContent);
	if (pContent == mpOpenSubMenu)
	{
		mpOpenSubMenu = NULL;
		miOpenSubMenuRow = -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Selecting another row closes the menu opened from the row before.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::RowSelected(int32 iRow)
{
	if (mpOpenSubMenu.IsNotNull() && (iRow != miOpenSubMenuRow))
	{
		CloseSubMenu();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::RowActivated(int32 iRow)
{
	Ptr<CMenuItem>	pItem;

	pItem = GetItemInRow(iRow);
	if (pItem.IsNull())
	{
		return;
	}

	if (pItem->HasSubMenu())
	{
		OpenSubMenu(iRow, true);
	}
	else
	{
		ItemClicked(pItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A menu starts each opening with nothing selected and nothing under the
// pointer.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Reset(void)
{
	CloseSubMenu();
	Select(-1);
	miHover = -1;
	mbPressed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every menu from the first one the item was reached from closes before
// that menu's item click event is called.  The component that opened the
// first menu, a combo box say, is told too.  It is found through the
// object graph, not an event, so it needs nothing removed when it is
// freed.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::ItemClicked(Ptr<CMenuItem> pItem)
{
	Ptr<CMenuContainer>	pRoot;
	Ptr<CPopup>			pPopup;
	Ptr<CComponent>		pOwner;

	pRoot = this;
	while (pRoot->mpParentMenu.IsNotNull() && pRoot->mpParentMenu->IsOpen())
	{
		pRoot = pRoot->mpParentMenu;
	}

	//The owner is only known while the menu's popup is open.
	pPopup = mpWindow->GetPopup(pRoot);
	if (pPopup.IsNotNull())
	{
		pOwner = pPopup->GetOwner();
	}
	pPopup = NULL;

	pRoot->Close();
	if (pItem->GetCommand().IsNotNull())
	{
		pItem->GetCommand()->Run();
	}
	pItem->GetClickEvent()->Call(&pItem);
	pRoot->mcItemClicked.Call(&pItem);
	if (pRoot->mpMenuBar.IsNotNull())
	{
		pRoot->mpMenuBar->MenuItemClicked(pItem);
	}
	if (pOwner.IsNotNull())
	{
		pOwner->PopupItemClicked(pRoot, pItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMenuContainer::NumItems(void) { return maItems.NumElements(); }
Ptr<CMenuItem> CMenuContainer::GetItem(size uiIndex) { return maItems.Get(uiIndex); }
Ptr<CMenuContainer> CMenuContainer::GetOpenSubMenu(void) const { return mpOpenSubMenu; }
CComponentEvent<CMenuContainer>* CMenuContainer::GetOpeningEvent(void) { return &mcOpening; }


//////////////////////////////////////////////////////////////////////////
//
// What the menu is opening for, the owner given to Open: a component's
// context menu is opened for the component.  Only while the opening event
// is called; NULL otherwise.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CMenuContainer::GetOpener(void) const
{
	return mpOpener;
}


//////////////////////////////////////////////////////////////////////////
//
// pItem (one of this menu's) clicked, as the pointer or Enter clicks it:
// for scripts and checks.  A disabled item or one with a sub menu does
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void CMenuContainer::Click(Ptr<CMenuItem> pItem)
{
	if (pItem.IsNotNull() && pItem->IsEnabled() && !pItem->HasSubMenu())
	{
		ItemClicked(pItem);
	}
}
Ptr<CMenuBar> CMenuContainer::GetMenuBar(void) const { return mpMenuBar; }
Ptr<CMenuStyle> CMenuContainer::GetStyle(void) const { return mpStyle; }


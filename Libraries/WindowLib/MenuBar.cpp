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
#include "MenuBar.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	PreInit();

	CGridContainer::Init(pWindow);
	//As tall as its buttons need, unless a desired height is set; it is usually stretched across its parent.
	SetSizedByContent(true);
	mpTheme = pTheme;
	mpStyle = pTheme->GetMenuStyle();
	maItems.Init();
	mpOpenItem = NULL;
	mcItemClicked.Init();

	//Like a list's highlights the background is the first component, so the buttons are drawn over it, in the top left
	//cell with no size of its own.  It is moved over the whole bar after the bar is laid out.
	OMallocHeld<CClearCanvasDraw>(mpBackgroundDraw, mpStyle->GetBarBackground());
	OMallocHeld<CCanvas>(mpBackground, pWindow, mpBackgroundDraw);
	mpBackground->SetDesiredSize(-1, -1);
	CGridContainer::AddComponent(mpBackground, 0, 0);

	//The buttons' row takes the bar's width.  It doesn't squash them when there's too little: they go on past its
	//right edge, where it cuts them off.
	OMallocHeld<CFlowContainer>(mpButtons, pWindow);
	mpButtons->SetFlowStyle(CSD_Right, CSW_Continue, CSV_Top);
	mpButtons->SetAlignment(CSH_Stretch, CSV_Stretch);
	CGridContainer::AddComponent(mpButtons, 0, 0, 1, 1, 1, 0);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpStyle);
	M_Pointer(mpBackgroundDraw);
	M_Pointer(mpBackground);
	M_Pointer(mpButtons);
	M_Embedded(maItems);
	M_Pointer(mpOpenItem);
	U_Unknown(CComponentEvent<CMenuItem>, mcItemClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::Free(void)
{
	mcItemClicked.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuBar::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMenuBar::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a button to the right of the others that opens pMenu.  pIcon can
// be NULL, and szText NULL or empty for a button with only an icon.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuBarItem> CMenuBar::AddMenu(const char* szText, Ptr<CMenuContainer> pMenu, Ptr<CImageCel> pIcon)
{
	Ptr<CMenuBarItem>	pItem;

	pItem = OMalloc<CMenuBarItem>(mpWindow, this, mpStyle, pMenu, szText, pIcon);
	pMenu->SetMenuBar(this);
	mpButtons->AddComponent(pItem);
	maItems.Add(pItem);
	return pItem;
}


//////////////////////////////////////////////////////////////////////////
//
// A new empty menu after the others, in the bar's theme, to add items
// to.  It is made held by its item, so it and what is added to it are
// built attached (RootedBuildPlan.txt): a menu made first and given to
// AddMenu is held by its window until then, and letting go of it works
// out again the distances of all in it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CMenuBar::CreateMenu(const char* szText, Ptr<CImageCel> pIcon)
{
	Ptr<CMenuBarItem>	pItem;

	pItem = OMallocHeldIn<CMenuBarItem>(&maItems, mpWindow, Ptr<CMenuBar>(this), mpStyle, Ptr<CMenuContainer>(), szText, pIcon);
	OMallocHeld<CMenuContainer>(pItem->mpMenu, mpWindow, mpTheme, mpStyle);
	pItem->mpMenu->SetMenuBar(this);
	mpButtons->AddComponent(pItem);
	return pItem->mpMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// Opens pItem's menu below it, closing any other menu from the bar.  The
// menu takes the keys.  With bSelectFirst its first item is selected, as
// when it is opened from the keyboard.
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::OpenMenu(Ptr<CMenuBarItem> pItem, bool bSelectFirst)
{
	Ptr<CMenuContainer>	pMenu;
	Ptr<CPopup>			pPopup;
	SInt32Vec2			sPosition;

	if (mpOpenItem != pItem)
	{
		CloseMenu();

		sPosition = pItem->GetPosition();
		sPosition.y += pItem->GetActualSize().y;
		pMenu = pItem->GetMenu();
		pPopup = pMenu->Open(sPosition, pItem, true);
		//It stays below the bar: too tall for the space there it is made shorter, and scrolls.
		pPopup->SetKeepsTop(true);
		pPopup->Layout(mpWindow->GetPosition(), mpWindow->GetActualSize());
		pItem->SetHighlighted(true);
		mpOpenItem = pItem;
	}

	if (bSelectFirst)
	{
		pItem->GetMenu()->Home();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The button whose menu it was keeps the keys.
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::CloseMenu(void)
{
	Ptr<CMenuBarItem>	pItem;

	pItem = mpOpenItem;
	if (pItem.IsNotNull())
	{
		mpWindow->GetFocus()->SetFocus(pItem);
		pItem->GetMenu()->Close();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the menu iStep buttons along from the open one, going round from
// one end of the bar to the other, with its first item selected.
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::OpenAdjacentMenu(int32 iStep)
{
	int32	iIndex;
	int32	iNumItems;

	iIndex = IndexOf(mpOpenItem);
	iNumItems = (int32)maItems.NumElements();
	if ((iIndex < 0) || (iNumItems == 0))
	{
		return;
	}

	iIndex = (((iIndex + iStep) % iNumItems) + iNumItems) % iNumItems;
	OpenMenu(maItems.Get(iIndex), true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::FocusAdjacentItem(Ptr<CMenuBarItem> pItem, int32 iStep)
{
	int32	iIndex;
	int32	iNumItems;

	iIndex = IndexOf(pItem);
	iNumItems = (int32)maItems.NumElements();
	if ((iIndex < 0) || (iNumItems == 0))
	{
		return;
	}

	iIndex = (((iIndex + iStep) % iNumItems) + iNumItems) % iNumItems;
	mpWindow->GetFocus()->SetFocus(maItems.Get(iIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// Called by a button once its menu has closed, however it was closed.
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::MenuClosed(Ptr<CMenuBarItem> pItem)
{
	pItem->SetHighlighted(false);
	if (mpOpenItem == pItem)
	{
		mpOpenItem = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Called by the menu the item was reached from, once it has closed.
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::MenuItemClicked(Ptr<CMenuItem> pItem)
{
	mcItemClicked.Call(&pItem);
}


//////////////////////////////////////////////////////////////////////////
//
// Called when an item in any of the bar's menus is clicked, with the item:
// pMenuBar->GetItemClickEvent()->Add(this, &CMyContent::MenuItemClicked).
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CMenuItem>* CMenuBar::GetItemClickEvent(void)
{
	return &mcItemClicked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMenuBar::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	CGridContainer::Layout(sPosition, sAreaSize);
	LayoutComponentInArea(mpBackground, sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
// -1 if pItem isn't on the bar.
//
//////////////////////////////////////////////////////////////////////////
int32 CMenuBar::IndexOf(Ptr<CMenuBarItem> pItem)
{
	size	i;

	for (i = 0; i < maItems.NumElements(); i++)
	{
		if (maItems.Get(i) == pItem)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMenuBar::NumMenus(void) { return maItems.NumElements(); }
Ptr<CMenuBarItem> CMenuBar::GetItem(size uiIndex) { return maItems.Get(uiIndex); }
Ptr<CMenuBarItem> CMenuBar::GetOpenItem(void) const { return mpOpenItem; }
Ptr<CMenuStyle> CMenuBar::GetStyle(void) const { return mpStyle; }


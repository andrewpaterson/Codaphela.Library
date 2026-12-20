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
#include "MenuContainer.h"
#include "MenuItem.h"
#include "MenuItem.h"
#include "ContextMenu.h"


//////////////////////////////////////////////////////////////////////////
//
// pMenu becomes pComponent's context menu: its actions for the right
// button and the menu keys are added to pComponent.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::Init(Ptr<CComponent> pComponent, Ptr<CMenuContainer> pMenu, bool bText)
{
	PreInit();

	mpMenu = pMenu;
	InitActions(pComponent, bText);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// With a new empty menu in pTheme, for GetMenu's caller to add items to.
// The menu is made held by this, so it and its items are built attached.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::Init(Ptr<CComponent> pComponent, Ptr<CWindowTheme> pTheme, bool bText)
{
	PreInit();

	OMallocHeld<CMenuContainer>(mpMenu, pComponent->GetWindow(), pTheme);
	InitActions(pComponent, bText);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::InitActions(Ptr<CComponent> pComponent, bool bText)
{
	mpComponent = pComponent;
	mbText = bText;
	if (mbText)
	{
		mpMenu->GetItemClickEvent()->Add(this, &CContextMenu::TextItemClicked);
	}
	mpClickAction = pComponent->AddInputAction(CIC_ContextMenu, this, &CContextMenu::ClickAction);
	mpKeyAction = pComponent->AddInputAction(CIC_ContextMenuKey, this, &CContextMenu::KeyAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpComponent);
	M_Pointer(mpMenu);
	M_Pointer(mpClickAction);
	M_Pointer(mpKeyAction);
	M_Pointer(mpFocusBefore);
	U_Bool(mbText);
	M_Pointer(mpTextTarget);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CContextMenu::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CContextMenu::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The component's actions for the menu go, and the menu closes, when it
// is no longer the component's context menu.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::RemoveActions(void)
{
	if (IsOpen())
	{
		mpMenu->Close();
	}
	if (mbText)
	{
		mpMenu->GetItemClickEvent()->Remove(this);
		mbText = false;
	}
	if (mpClickAction.IsNotNull())
	{
		mpComponent->RemoveInputAction(mpClickAction);
		mpClickAction = NULL;
	}
	if (mpKeyAction.IsNotNull())
	{
		mpComponent->RemoveInputAction(mpKeyAction);
		mpKeyAction = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the menu with its top left at sPosition, in window client space,
// the keys in it.  The component that had them gets them back when it
// closes.  False if the menu has no items.
//
//////////////////////////////////////////////////////////////////////////
bool CContextMenu::Open(SInt32Vec2 sPosition)
{
	Ptr<CWindow>	pWindow;
	Ptr<CComponent>	pFocus;
	Ptr<CPopup>		pPopup;
	Ptr<CMenuItem>	pItem;
	size			i;

	if (mpMenu->NumItems() == 0)
	{
		return false;
	}

	//The menu opens in its component's window, at a position there.  One of another window (made in the main window for
	//a pane floated since, which CComponent::MoveToWindow doesn't find behind this context menu; or one menu shared by
	//components of several windows) moves there first, closed: it was drawn in its own window at the component's
	//window's position.
	pWindow = mpComponent->GetWindow();
	if (mpMenu->GetWindow() != pWindow)
	{
		mpMenu->Close();
		mpMenu->MoveToWindow(pWindow);
	}

	//Opened again while open, the keys still go back to where they were before it first opened.  Opening it closes it
	//first, which gives them back and forgets them.
	pFocus = IsOpen() ? mpFocusBefore : pWindow->GetFocus()->GetFocussedComponent();
	if (mbText)
	{
		//Its items are what the text with the keys can do now: Cut and Paste are greyed out in text that can't be edited.
		mpTextTarget = pFocus;
		for (i = 0; i < mpMenu->NumItems(); i++)
		{
			pItem = mpMenu->GetItem(i);
			if (pItem.IsNotNull())
			{
				pItem->SetEnabled(pFocus.IsNotNull() && pFocus->CanDoCommand((EComponentInputCommand)pItem->GetTag()));
			}
		}
	}
	pPopup = mpMenu->Open(sPosition, mpComponent, true);
	mpFocusBefore = pFocus;
	pPopup->SetOwnerPressKeepsOpen(false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The component's popup pContent has closed.  If it is the menu the keys
// go back where they were.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::PopupClosed(Ptr<CComponent> pContent)
{
	Ptr<CComponent>	pFocus;

	if (pContent != mpMenu)
	{
		return;
	}

	pFocus = mpFocusBefore;
	mpFocusBefore = NULL;
	if (pFocus.IsNotNull())
	{
		mpComponent->GetWindow()->GetFocus()->SetFocus(pFocus);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The right button: the menu opens with its top left at the pointer.
// The event's x and y are relative to the component.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::ClickAction(SComponentInputEvent* psEvent)
{
	SInt32Vec2		sPosition;
	Ptr<CComponent>	pUnder;

	//A text menu is for the text pressed on: the right button over a label leaves the keys where they were.
	pUnder = mpComponent->GetWindow()->GetFocus()->GetMouseOverComponent();
	if (mbText && (!IsTextTarget(mpComponent->GetWindow()->GetFocus()->GetFocussedComponent()) || pUnder.IsNull() || !pUnder->IsWithin(mpComponent->GetWindow()->GetFocus()->GetFocussedComponent())))
	{
		psEvent->bPass = true;
		return;
	}

	sPosition = mpComponent->GetPosition();
	sPosition.x += psEvent->x;
	sPosition.y += psEvent->y;
	Open(sPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// The Menu key or Shift+F10: the menu opens where the focussed component
// says, such as under a text area's caret.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::KeyAction(SComponentInputEvent* psEvent)
{
	Ptr<CComponent>	pFocus;
	SInt32Vec2		sPosition;

	if (mbText && !IsTextTarget(mpComponent->GetWindow()->GetFocus()->GetFocussedComponent()))
	{
		psEvent->bPass = true;
		return;
	}

	pFocus = mpComponent->GetWindow()->GetFocus()->GetFocussedComponent();
	if (pFocus.IsNull() || !pFocus->IsWithin(mpComponent))
	{
		pFocus = mpComponent;
	}
	sPosition = pFocus->GetContextMenuPosition();
	Open(sPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a text menu opens for pFocus, the component with the keys: it
// has a copy action, as a text area or field has.
//
//////////////////////////////////////////////////////////////////////////
bool CContextMenu::IsTextTarget(Ptr<CComponent> pFocus)
{
	return pFocus.IsNotNull() && pFocus->CComponent::CanDoCommand(CIC_Copy);
}


//////////////////////////////////////////////////////////////////////////
//
// A text menu's item: its command (its tag) is run on what had the keys
// when the menu opened, which has them again, as its keys would run it.
//
//////////////////////////////////////////////////////////////////////////
void CContextMenu::TextItemClicked(CMenuItem* pcItem)
{
	Ptr<CComponent>	pTarget;
	Ptr<CWindow>	pWindow;

	pTarget = mpTextTarget;
	if (pTarget.IsNull() || pTarget->GetWindow().IsNull())
	{
		return;
	}
	pWindow = pTarget->GetWindow();
	pWindow->GetFocus()->SetFocus(pTarget);
	pWindow->GetFocus()->Command((EComponentInputCommand)pcItem->GetTag(), true);
}


Ptr<CMenuContainer> CContextMenu::GetMenu(void) const { return mpMenu; }
bool CContextMenu::IsOpen(void) { return mpMenu->IsOpen(); }


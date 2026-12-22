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
#include "ThemeImage.h"
#include "Toolbar.h"


//////////////////////////////////////////////////////////////////////////
//
// An empty toolbar, along the top of a window, or down its side if
// bVertical.  Its inset is at both ends.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, bool bVertical)
{
	PreInit();

	CBarContainer::Init(pWindow, bVertical, pTheme->GetMetric(TM_ToolbarThickness), pTheme->GetMetric(TM_ToolbarInset));
	mpTheme = pTheme;
	maButtons.Init();
	maDisabledIcons.Init();
	maSeparators.Init();
	AddGap(pTheme->GetMetric(TM_ToolbarInset));

	//The more button, flat with its double chevron, or ">>" in a theme without one.
	if (pTheme->GetImage(bVertical ? TI_MoreDown : TI_MoreRight).IsNotNull())
	{
		OTMallocHeld<CButton>(mpMore, pWindow, pTheme, BL_Flat, pTheme->GetImage(bVertical ? TI_MoreDown : TI_MoreRight), (const char*)NULL);
		mpMore->SetPadding(0, 0);
	}
	else
	{
		OTMallocHeld<CButton>(mpMore, pWindow, pTheme, ">>");
	}
	mpMore->SetAlignment(CSH_Center, CSV_Center);
	mpMore->GetClickEvent()->Add(this, &CToolbar::MoreClicked);
	OTMallocHeld<CMenuContainer>(mpMoreMenu, pWindow, pTheme);
	mpMoreMenu->GetItemClickEvent()->Add(this, &CToolbar::MoreItemClicked);
	SetOverflow(mpMore);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::Class(void)
{
	CBarContainer::Class();
	M_Pointer(mpTheme);
	M_Embedded(maButtons);
	M_Embedded(maDisabledIcons);
	M_Embedded(maSeparators);
	M_Pointer(mpMore);
	M_Pointer(mpMoreMenu);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running so the
// toolbar takes itself off its buttons.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::Free(void)
{
	size	i;

	for (i = 0; i < maButtons.NumElements(); i++)
	{
		if (maButtons.Get(i).IsNotNull())
		{
			maButtons.Get(i)->GetClickEvent()->Remove(this);
		}
	}
	if (mpMore.IsNotNull())
	{
		mpMore->GetClickEvent()->Remove(this);
	}
	if (mpMoreMenu.IsNotNull())
	{
		mpMoreMenu->GetItemClickEvent()->Remove(this);
	}
	CBarContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A button that runs pCommand: flat with the command's icon, or a normal
// button with its caption if it has none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CToolbar::AddCommand(Ptr<CCommand> pCommand, Ptr<CImageCel> pDisabledIcon)
{
	Ptr<CButton>	pButton;

	if (pCommand->GetIcon().IsNotNull())
	{
		pButton = OTMalloc<CButton>(mpWindow, mpTheme, BL_Flat, pCommand->GetIcon(), (const char*)NULL);
		pButton->SetPadding(0, 0);
		pButton->SetShowsPushed(true);
	}
	else
	{
		pButton = OTMalloc<CButton>(mpWindow, mpTheme, pCommand->GetCaption());
	}
	pButton->SetCommand(pCommand);
	pButton->SetAlignment(CSH_Center, CSV_Center);
	pButton->GetClickEvent()->Add(this, &CToolbar::ButtonClicked);
	Append(pButton);
	maButtons.Add(pButton);
	maDisabledIcons.Add(pDisabledIcon);
	Refresh();
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
// Each command's button is as its command is now: on (it has the look
// of one under the pointer) while a command that is on or off is on, and
// with its disabled icon while the command can't run.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::Refresh(void)
{
	Ptr<CButton>	pButton;
	Ptr<CCommand>	pCommand;
	Ptr<CImageCel>	pIcon;
	size			i;

	for (i = 0; i < maButtons.NumElements(); i++)
	{
		pButton = maButtons.Get(i);
		pCommand = pButton->GetCommand();
		if (pButton->IsHighlighted() != pCommand->IsChecked())
		{
			pButton->SetHighlighted(pCommand->IsChecked());
		}
		if (maDisabledIcons.Get(i).IsNotNull())
		{
			pIcon = pCommand->IsEnabled() ? pCommand->GetIcon() : maDisabledIcons.Get(i);
			if (pButton->GetIcon() != pIcon)
			{
				pButton->SetIcon(pIcon);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A button ran its command, which may have changed what the others'
// commands are.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::ButtonClicked(CButton* pcButton)
{
	Refresh();
}


size CToolbar::NumCommandButtons(void) { return maButtons.NumElements(); }
Ptr<CButton> CToolbar::GetCommandButton(size uiIndex) { return maButtons.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a command's button has its disabled icon.
//
//////////////////////////////////////////////////////////////////////////
bool CToolbar::IsShownDisabled(size uiIndex)
{
	return maDisabledIcons.Get(uiIndex).IsNotNull() && (maButtons.Get(uiIndex)->GetIcon() == maDisabledIcons.Get(uiIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// A line across the toolbar between the groups of its buttons.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::AddSeparator(void)
{
	AppendLine(mpTheme->GetMetric(TM_ToolbarSeparatorSpace), mpTheme->GetMetric(TM_ToolbarSeparatorLength), mpTheme->GetColour(TC_Separator));
	maSeparators.Add(GetItem(NumItems() - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// The commands of the buttons off the toolbar, in their order, with a
// separator for each group's line between them, opened below the more
// button (beside it on a vertical toolbar).
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::OpenMoreMenu(void)
{
	size			i;
	size			j;
	Ptr<CComponent>	pItem;
	SInt32Vec2		sPosition;
	bool			bSeparator;

	mpMoreMenu->RemoveAllItems();
	bSeparator = false;
	for (i = NumShown(); i < NumItems(); i++)
	{
		pItem = GetItem(i);
		for (j = 0; j < maButtons.NumElements(); j++)
		{
			if (pItem == maButtons.Get(j))
			{
				if (bSeparator && (mpMoreMenu->NumItems() > 0))
				{
					mpMoreMenu->AddSeparator();
				}
				bSeparator = false;
				mpMoreMenu->AddItem(maButtons.Get(j)->GetCommand());
				break;
			}
		}
		if ((j == maButtons.NumElements()) && IsSeparator(pItem))
		{
			bSeparator = true;
		}
	}
	if (mpMoreMenu->NumItems() == 0)
	{
		return;
	}
	sPosition = mpMore->GetPosition();
	if (mbVertical)
	{
		sPosition.x += mpMore->GetActualSize().x;
	}
	else
	{
		sPosition.y += mpMore->GetActualSize().y;
	}
	mpMoreMenu->Open(sPosition, mpMore, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::MoreClicked(CButton* pcButton)
{
	OpenMoreMenu();
}


//////////////////////////////////////////////////////////////////////////
//
// The item ran its command, which may have changed what the buttons'
// commands are.
//
//////////////////////////////////////////////////////////////////////////
void CToolbar::MoreItemClicked(CMenuItem* pcItem)
{
	Refresh();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CToolbar::IsSeparator(Ptr<CComponent> pItem)
{
	size	i;

	for (i = 0; i < maSeparators.NumElements(); i++)
	{
		if (maSeparators.Get(i) == pItem)
		{
			return true;
		}
	}
	return false;
}


Ptr<CButton> CToolbar::GetMoreButton(void) const { return mpMore; }
Ptr<CMenuContainer> CToolbar::GetMoreMenu(void) const { return mpMoreMenu; }

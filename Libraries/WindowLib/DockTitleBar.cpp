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
#include <stdlib.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "Window.h"
#include "DockManager.h"
#include "DockTitleBar.h"




//////////////////////////////////////////////////////////////////////////
//
// The bar's buttons are shown as asked; ShowButton changes them after.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szTitle, bool bMenu, bool bPin, bool bClose)
{
	Ptr<CCanvas>	pBackground;
	int				i;

	PreInit();

	CGridContainer::Init(pWindow);
	mpTheme = pTheme;
	mbActive = false;
	mbPinned = true;
	mbLocked = false;
	mbPressed = false;
	msPressed.Init(0, 0);
	mePressedButton = DTB_None;
	msDoubleClick.Init();
	mcDragged.Init();
	mcDoubleClicked.Init();
	for (i = 0; i < DTB_NumButtons; i++)
	{
		macButtonPressed[i].Init();
	}
	SetHitAsWhole(true);
	SetCanGetFocus(true);
	SetDesiredSize(-1, mpTheme->GetMetric(TM_DockTitleBarHeight));
	SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CClearCanvasDraw>(mpBackgroundDraw, pTheme->GetColour(TC_DockTitleBar));
	pBackground = OTMalloc<CCanvas>(pWindow, mpBackgroundDraw);
	pBackground->SetAlignment(CSH_Stretch, CSV_Stretch);
	AddComponent(pBackground, 0, 0, DTB_NumButtons + 3, 1);
	AddComponent(OTMalloc<CIconComponent>(pWindow, Ptr<CImageCel>(), mpTheme->GetMetric(TM_DockTitleGap), 1), 0, 0);

	//The title stretches across its cell, the buttons' columns keeping their widths: in a narrow window it is shortened
	//with an ellipsis rather than drawn over the buttons.
	OTMallocHeld<CLabel>(mpTitle, pWindow, pTheme->GetFont(), szTitle);
	mpTitle->SetAlignment(CSH_Stretch, CSV_Center);
	mpTitle->SetShortens(true);
	AddComponent(mpTitle, 1, 0, 1, 1, 1, 0);

	mapButtons[DTB_Lock] = OTMalloc<CIconComponent>(pWindow, pTheme->GetImage(TI_Unlock), mpTheme->GetMetric(TM_DockTitleButtonWidth), mpTheme->GetMetric(TM_DockTitleBarHeight));
	mapButtons[DTB_Menu] = OTMalloc<CIconComponent>(pWindow, pTheme->GetImage(TI_DownChevron), mpTheme->GetMetric(TM_DockTitleButtonWidth), mpTheme->GetMetric(TM_DockTitleBarHeight));
	mapButtons[DTB_Pin] = OTMalloc<CIconComponent>(pWindow, pTheme->GetImage(TI_Pin), mpTheme->GetMetric(TM_DockTitleButtonWidth), mpTheme->GetMetric(TM_DockTitleBarHeight));
	mapButtons[DTB_Close] = OTMalloc<CIconComponent>(pWindow, pTheme->GetImage(TI_Close), mpTheme->GetMetric(TM_DockTitleButtonWidth), mpTheme->GetMetric(TM_DockTitleBarHeight));
	mabShown[DTB_Lock] = false;
	mabShown[DTB_Menu] = bMenu;
	mabShown[DTB_Pin] = bPin;
	mabShown[DTB_Close] = bClose;
	PlaceButtons();

	AddInputAction(CIC_ActivateComponent, this, &CDockTitleBar::ActivateComponent);
	AddInputAction(CIC_ExecuteComponent, this, &CDockTitleBar::ExecuteComponent);
	AddInputAction(CIC_ContDragSelect, this, &CDockTitleBar::ContDragSelect);
	AddInputAction(CIC_StopDragSelect, this, &CDockTitleBar::StopDragSelect);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A tool window's, drawn in its manager's theme.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::Init(Ptr<CWindow> pWindow, Ptr<CDockManager> pManager, const char* szTitle, bool bMenu, bool bPin, bool bClose)
{
	Init(pWindow, pManager->GetTheme(), szTitle, bMenu, bPin, bClose);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpBackgroundDraw);
	M_Pointer(mpTitle);
	M_Pointer(mapButtons[DTB_Lock]);
	M_Pointer(mapButtons[DTB_Menu]);
	M_Pointer(mapButtons[DTB_Pin]);
	M_Pointer(mapButtons[DTB_Close]);
	U_BoolArray(mabShown, DTB_NumButtons);
	U_Bool(mbActive);
	U_Bool(mbPinned);
	U_Bool(mbLocked);
	U_Bool(mbPressed);
	U_2Int32(msPressed);
	U_Enum(mePressedButton);
	U_Data(SDoubleClick, msDoubleClick);
	U_Unknown(CComponentEvent<CDockTitleBar>, mcDragged);
	U_Unknown(CComponentEvent<CDockTitleBar>, mcDoubleClicked);
	U_Unknown(CComponentEvent<CDockTitleBar>[DTB_NumButtons], macButtonPressed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::Free(void)
{
	int		i;

	for (i = 0; i < DTB_NumButtons; i++)
	{
		macButtonPressed[i].Kill();
	}
	mcDoubleClicked.Kill();
	mcDragged.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The shown buttons go right of the title, in order, then a gap.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::PlaceButtons(void)
{
	int		i;
	int		iColumn;

	for (i = 0; i < DTB_NumButtons; i++)
	{
		RemoveComponent(mapButtons[i]);
	}
	iColumn = 2;
	for (i = 0; i < DTB_NumButtons; i++)
	{
		if (mabShown[i])
		{
			AddComponent(mapButtons[i], iColumn, 0);
			iColumn++;
		}
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::ShowButton(EDockTitleButton eButton, bool bShow)
{
	if (mabShown[eButton] != bShow)
	{
		mabShown[eButton] = bShow;
		PlaceButtons();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::SetTitle(const char* szTitle)
{
	mpTitle->SetText(szTitle);
}


//////////////////////////////////////////////////////////////////////////
//
// The active window's title bar is highlighted.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::SetActive(bool bActive)
{
	if (mbActive != bActive)
	{
		mbActive = bActive;
		UpdateLook();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pin is upright while the window is docked, on its side while it
// auto hides.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::SetPinned(bool bPinned)
{
	if (mbPinned != bPinned)
	{
		mbPinned = bPinned;
		UpdateLook();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The padlock is closed while the window is locked in its place.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::SetLocked(bool bLocked)
{
	if (mbLocked != bLocked)
	{
		mbLocked = bLocked;
		UpdateLook();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::UpdateLook(void)
{
	mpBackgroundDraw->SetColour(mpTheme->GetColour(mbActive ? TC_DockActiveTitleBar : TC_DockTitleBar));
	mapButtons[DTB_Pin]->SetCel(mpTheme->GetImage(mbPinned ? TI_Pin : TI_Unpin));
	mapButtons[DTB_Lock]->SetCel(mpTheme->GetImage(mbLocked ? TI_Lock : TI_Unlock));
	Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// The button shown at x, y relative to the bar, DTB_None for none.
//
//////////////////////////////////////////////////////////////////////////
EDockTitleButton CDockTitleBar::FindButton(int x, int y)
{
	int			i;
	SInt32Vec2	sPosition;

	sPosition = GetPosition();
	for (i = 0; i < DTB_NumButtons; i++)
	{
		if (mabShown[i] && mapButtons[i]->IsPointIn(sPosition.x + x, sPosition.y + y))
		{
			return (EDockTitleButton)i;
		}
	}
	return DTB_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A press on a button is remembered until the release; anywhere else it
// may start a drag.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::ActivateComponent(int x, int y)
{
	mePressedButton = FindButton(x, y);
	if (mePressedButton != DTB_None)
	{
		msDoubleClick.Forget();
		return;
	}
	if (mcDragged.NumCalls() > 0)
	{
		mbPressed = true;
		msPressed.Init(x, y);
		mpWindow->GetFocus()->StartDrag(FD_Select, x, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A release on the button that was pressed calls its event.  A release
// off the buttons may be a double click.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::ExecuteComponent(int x, int y)
{
	EDockTitleButton	eButton;
	Ptr<CDockTitleBar>	pThis;

	pThis = this;
	if (mbPressed)
	{
		mbPressed = false;
		mpWindow->GetFocus()->StopDrag(FD_Select);
	}
	eButton = FindButton(x, y);
	if (eButton != DTB_None)
	{
		if (eButton == mePressedButton)
		{
			mePressedButton = DTB_None;
			macButtonPressed[eButton].Call(&pThis);
		}
		return;
	}
	mePressedButton = DTB_None;
	if (msDoubleClick.Released(0, x, y, GetInputTime()))
	{
		mcDoubleClicked.Call(&pThis);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::ContDragSelect(int x, int y)
{
	int		iDistance;

	if (!mbPressed)
	{
		return;
	}
	iDistance = abs(x - msPressed.x) + abs(y - msPressed.y);
	if (iDistance >= DOCK_DRAG_DISTANCE)
	{
		mbPressed = false;
		msDoubleClick.Forget();
		mcDragged.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::StopDragSelect(int x, int y)
{
	mbPressed = false;
}


const char*			CDockTitleBar::GetTitle(void) { return mpTitle->GetText(); }
bool				CDockTitleBar::IsActive(void) const { return mbActive; }
bool				CDockTitleBar::IsPinned(void) const { return mbPinned; }
bool				CDockTitleBar::IsLocked(void) const { return mbLocked; }
Ptr<CIconComponent>	CDockTitleBar::GetButton(EDockTitleButton eButton) { return mapButtons[eButton]; }
CComponentEvent<CDockTitleBar>*	CDockTitleBar::GetDragEvent(void) { return &mcDragged; }
CComponentEvent<CDockTitleBar>*	CDockTitleBar::GetDoubleClickEvent(void) { return &mcDoubleClicked; }
CComponentEvent<CDockTitleBar>*	CDockTitleBar::GetButtonEvent(EDockTitleButton eButton) { return &macButtonPressed[eButton]; }


//////////////////////////////////////////////////////////////////////////
//
// Every function pvListener added to the bar's events is taken off, as
// the listener goes.
//
//////////////////////////////////////////////////////////////////////////
void CDockTitleBar::RemoveListener(void* pvListener)
{
	int		i;

	mcDragged.Remove(pvListener);
	mcDoubleClicked.Remove(pvListener);
	for (i = 0; i < DTB_NumButtons; i++)
	{
		macButtonPressed[i].Remove(pvListener);
	}
}


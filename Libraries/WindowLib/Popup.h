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
#ifndef __POPUP_H__
#define __POPUP_H__
#include "SupportLib/ColourARGB32.h"
#include "Container.h"
#include "ComponentEvent.h"
#include "ScrollPane.h"


//Holds one component, like a menu, over everything else in the window.  CWindow::OpenPopup makes them; the window's
//canvas draws them after its container, so they are drawn over it, and they are hit before it.
//
//The popup is the size its content wants plus its insets, with its top left where it was opened unless that would put
//it past the window's right or bottom edge, then it is moved back in.  Once it has a look it fills its insets with its
//background and draws a one pixel border around its outside, if it has a border colour.  Without one what is behind
//the popup shows wherever its content doesn't draw.
//
//The owner is the component that opened it.  A press on the owner, or in any popup, leaves the popups open; a press
//anywhere else closes them.  A popup whose owner is large, like a context menu's page, closes on a press on its owner
//too (SetOwnerPressKeepsOpen).  One that stays open (SetStaysOpen), like a diagram moved aside to work beside, is
//closed by its maker only: a press outside it closes just the popups opened over it, and Escape closes it only from
//inside it.  The owner is told when its popup closes, and so is anything listening to the popup's closed event
//(GetClosedEvent), for one that opened it but isn't its owner.
//
//Given a maximum height (SetMaximumHeight) the popup is no taller: content taller than that scrolls up and down in
//a scroll pane inside it, as a list's selection moved by the keys scrolls into view.  A popup that scrolls
//(SetScrolls, as every menu does) has the scroll pane without a maximum: cut to the window, its content keeps its
//height and scrolls instead of being squashed.  With its top kept (SetKeepsTop, a menu bar's menus) a popup too tall
//for the space below where it was opened is made shorter, not moved up.
class CPopup : public CContainer
{
CONSTRUCTABLE(CPopup);
DESTRUCTABLE(CPopup);
protected:
	Ptr<CComponent>		mpContent;
	Ptr<CComponent>		mpOwner;
	SInt32Vec2			msOpenPosition;  //In window client space.
	ARGB32				msBackground;
	ARGB32				msBorder;
	bool				mbBackground;  //The background is drawn behind the content; false, and nothing is, until a look is set.
	bool				mbBorder;
	bool				mbOwnerPressKeepsOpen;
	bool				mbStaysOpen;  //Not closed by a press outside it, nor by Escape outside it.
	bool				mbPointerPasses;  //The pointer finds what is under the popup, as for a tool tip.
	bool				mbKeepsTop;  //Made shorter rather than moved up when too tall for the space below its open position.
	Ptr<CScrollPane>	mpScrollPane;  //Between the popup and its content, once it scrolls or has a maximum height.
	int32				miMaximumHeight;  //-1 for none.
	CComponentEvent<CPopup>	mcClosed;  //Called once it has been taken out of the window, before its owner is told.

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CComponent> pContent, SInt32Vec2 sPosition, Ptr<CComponent> pOwner);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CComponent>		GetContent(void) const;
	Ptr<CComponent>		GetOwner(void) const;
	void				SetOpenPosition(SInt32Vec2 sPosition);
	void				SetOwnerPressKeepsOpen(bool bKeepsOpen);
	bool				IsOwnerPressKeepsOpen(void) const;
	void				SetStaysOpen(bool bStaysOpen);
	bool				IsStaysOpen(void) const;
	CComponentEvent<CPopup>*	GetClosedEvent(void);
	void				SetPointerPasses(bool bPasses);
	void				SetScrolls(Ptr<CWindowTheme> pTheme);
	void				SetMaximumHeight(int32 iHeight, Ptr<CWindowTheme> pTheme);
	void				SetKeepsTop(bool bKeepsTop);
	bool				IsKeepsTop(void) const;
	int32				GetMaximumHeight(void) const;
	Ptr<CScrollPane>	GetScrollPane(void) const;
	bool				RemoveAllComponents(void) override;
	Ptr<CComponent>		FindComponentAt(int x, int y) override;
	void				SetLook(ARGB32 sBackground, ARGB32 sBorder, SInsets* psInsets);
	void				SetLook(ARGB32 sBackground, SInsets* psInsets);

	void				SetRequiredSize(void) override;
	void				Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	bool				Draw(void) override;

protected:
	void				PrepareArea(bool bDrawn, bool bClipped, CInt32Rect* pcClip, CInt32Rect* pcArea) override;
};


#endif // __POPUP_H__


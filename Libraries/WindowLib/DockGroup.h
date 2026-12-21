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
#ifndef __DOCK_GROUP_H__
#define __DOCK_GROUP_H__
#include "TabbedContainer.h"
#include "RoundedCorners.h"
#include "DockTitleBar.h"
#include "DockNode.h"


class CMenuContainer;
class CMenuItem;


//The items of a pane's window position menu, in order.  A tool's menu has every item but the Closes; a document's
//has Float, Dock, Close and Close Multiple, IntelliJ's ways of closing the group's tabs.
enum EDockMenuItem
{
	DMI_Float,
	DMI_Dock,
	DMI_DockAsDocument,
	DMI_AutoHide,
	DMI_Hide,
	DMI_Close,
	DMI_CloseMultiple,  //The sub menu of the ones after it.
	DMI_CloseAll,
	DMI_CloseOthers,
	DMI_CloseUnmodified,
	DMI_CloseLeft,
	DMI_CloseRight,
	DMI_NumItems,
};


//Panes shown as tabs, one at a time, as Visual Studio shows them.  A tool group has a title bar showing the selected
//pane's title, with the window position menu, the pin and the close cross, and its tabs along the bottom (none while
//it holds one pane).  A document group has its tabs along the top, each with a close cross, and no title bar.
//
//Pulling a tab off calls the manager to drag that pane; pulling the title bar drags the whole group.  Each tab has its
//pane's window position menu as its context menu, as does the title bar's chevron: one menu for the documents' tabs and
//one for the tools', each acting on the pane it was opened for.  The group's ID is unique in its manager and is how
//panes find their way back to it (see CDockPane::SetRestore).
//
//A tool group's padlock locks its panes in their places (CDockPane::SetLocked): while docked, a locked pane's tab
//pulled or double clicked doesn't undock it, nor does the title bar pulled or double clicked while any of the group's
//panes is locked, so a press that misses a sash only resizes or does nothing.  The window position menu and the pin
//still move them.  A document group has its padlock at its tab bar's right instead, and it locks the documents as well
//as any tools among them.  A pane put in a locked group is locked with it.
//
//A group is one of IntelliJ IDEA's islands: it has a background of its own (TC_DockIsland), as its panes' contents
//need not fill them, and its corners are rounded over whatever it shows, in the dock area's background colour
//(TM_DockIslandRadius).
class CDockGroup : public CDockNode
{
CONSTRUCTABLE(CDockGroup);
DESTRUCTABLE(CDockGroup);
protected:
	int32					miID;
	bool					mbDocuments;
	bool					mbActive;
	Ptr<CCanvas>			mpBackground;  //Under the title bar and the tabs.
	Ptr<CDockTitleBar>		mpTitleBar;  //NULL for a document group.
	Ptr<CTabbedContainer>	mpTabs;
	Ptr<CRoundedCorners>	mpCorners;  //Over the title bar and the tabs.
	Ptr<CIconComponent>		mpTabLock;  //A document group's padlock at its tab bar's right; NULL for a tool group.
	CArray<CDockPane>		maPanes;  //Not in tab order: the tabbed container moves tabs itself.  GetPane is by tab.
	Ptr<CMenuContainer>		mpDocumentMenu;  //The window position menu of the documents' tabs, NULL until one is added.
	Ptr<CMenuContainer>		mpToolMenu;  //And of the tools'.
	Ptr<CDockPane>			mpMenuPane;  //The pane a menu was last opened for.

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CDockManager> pManager, int32 iID, bool bDocuments);
	void					Class(void) override;
	void					Free(void) override;
	EDockNodeKind			GetKind(void) override;
	void					GetPanes(CArray<CDockPane>* paPanes) override;
	size					CountPanes(void) override;
	Ptr<CDockPane>			GetTreePane(size uiIndex) override;
	Ptr<CDockGroup>			FindGroupAt(int x, int y) override;
	Ptr<CDockGroup>			GetFirstGroup(void) override;
	void					SetRequiredSize(void) override;
	void					Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;

	void					AddPane(Ptr<CDockPane> pPane, size uiIndex = MAX_SIZE);
	bool					TakePane(Ptr<CDockPane> pPane);
	void					SelectPane(Ptr<CDockPane> pPane);
	Ptr<CDockPane>			GetSelectedPane(void);
	bool					IsLocked(void);
	size					NumPanes(void);
	Ptr<CDockPane>			GetPane(size uiIndex);
	size					IndexOfPane(Ptr<CDockPane> pPane);
	void					PaneChanged(Ptr<CDockPane> pPane);
	void					SetActive(bool bActive);
	bool					IsActive(void) const;
	int32					GetID(void) const;
	void					SetID(int32 iID);
	bool					IsDocumentGroup(void) const;
	Ptr<CTabbedContainer>	GetTabs(void) const;
	Ptr<CDockTitleBar>		GetTitleBar(void) const;
	bool					IsPointInHeader(int x, int y);
	Ptr<CMenuContainer>		GetMenu(Ptr<CDockPane> pPane);
	void					OpenMenu(Ptr<CDockPane> pPane, SInt32Vec2 sPosition);
	Ptr<CTabComponent>		GetTab(Ptr<CDockPane> pPane);

	void					TabSelected(CTabComponent* pcTab);
	void					TabClicked(CTabComponent* pcTab);
	void					TabDragged(CTabComponent* pcTab);
	void					TabDoubleClicked(CTabComponent* pcTab);
	void					TabCloseRequested(CTabComponent* pcTab);
	void					TitleDragged(CDockTitleBar* pcTitleBar);
	void					TitleDoubleClicked(CDockTitleBar* pcTitleBar);
	void					MenuButtonPressed(CDockTitleBar* pcTitleBar);
	void					PinButtonPressed(CDockTitleBar* pcTitleBar);
	void					LockButtonPressed(CDockTitleBar* pcTitleBar);
	void					TabLockPressed(int x, int y);
	void					CloseButtonPressed(CDockTitleBar* pcTitleBar);
	void					MenuOpening(CMenuContainer* pcMenu);
	void					MenuItemClicked(CMenuItem* pcItem);
	void					CloseMenuOpening(CMenuContainer* pcMenu);

protected:
	void					FillMenu(Ptr<CMenuContainer> pMenu, bool bDocuments);
	void					StopListening(Ptr<CMenuContainer> pMenu);
	void					AddMenuItem(Ptr<CMenuContainer> pMenu, EDockMenuItem eItem);
	size					SlotOf(Ptr<CDockPane> pPane);
	size					FindTab(CTabComponent* pcTab);
	Ptr<CDockPane>			GetTabPane(CTabComponent* pcTab);
	void					UpdateTitle(void);
	bool					IsLockedDocked(void);
	void					UpdateTabLock(void);
};


#endif // __DOCK_GROUP_H__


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
#include "DockManager.h"
#include "DockPane.h"
#include "DockGroup.h"


static const char* gaszDockMenuItems[DMI_NumItems] = { "Float", "Dock", "Dock as Tabbed Document", "Auto Hide", "Hide", "Close", "Close Multiple", "Close All", "Close Others", "Close Unmodified", "Close to the Left", "Close to the Right" };


//////////////////////////////////////////////////////////////////////////
//
// A tool group (bDocuments false) or a document group.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::Init(Ptr<CWindow> pWindow, Ptr<CDockManager> pManager, int32 iID, bool bDocuments)
{
	PreInit();

	CDockNode::Init(pWindow, pManager);
	miID = iID;
	mbDocuments = bDocuments;
	mbActive = false;
	maPanes.Init();
	mpDocumentMenu = NULL;
	mpToolMenu = NULL;
	mpMenuPane = NULL;
	mpTabLock = NULL;

	OTMallocHeld<CCanvas>(mpBackground, pWindow, OTMalloc<CClearCanvasDraw>(pManager->GetColour(TC_DockIsland)));
	mpBackground->SetAlignment(CSH_Stretch, CSV_Stretch);
	AddComponent(mpBackground);

	OTMallocHeld<CTabbedContainer>(mpTabs, pWindow, pManager->GetTheme());
	mpTabs->SetAlignment(CSH_Stretch, CSV_Stretch);
	if (bDocuments)
	{
		mpTabs->SetTabSide(TS_Top);
		mpTabs->SetOverflowMenu(true);
		mpTitleBar = NULL;
		OTMallocHeld<CIconComponent>(mpTabLock, pWindow, pManager->GetTheme()->GetImage(TI_Unlock), pManager->GetMetric(TM_DockTitleButtonWidth), -1);
		mpTabLock->SetCanGetFocus(true);
		mpTabLock->AddInputAction(CIC_ActivateComponent, this, &CDockGroup::TabLockPressed);
		mpTabs->SetBarEnd(&mpTabLock);
	}
	else
	{
		mpTabs->SetTabSide(TS_Bottom);
		mpTabs->SetHideSingleTab(true);
		OTMallocHeld<CDockTitleBar>(mpTitleBar, pWindow, pManager, "", true, true, true);
		mpTitleBar->GetDragEvent()->Add(this, &CDockGroup::TitleDragged);
		mpTitleBar->GetDoubleClickEvent()->Add(this, &CDockGroup::TitleDoubleClicked);
		mpTitleBar->GetButtonEvent(DTB_Menu)->Add(this, &CDockGroup::MenuButtonPressed);
		mpTitleBar->GetButtonEvent(DTB_Pin)->Add(this, &CDockGroup::PinButtonPressed);
		mpTitleBar->GetButtonEvent(DTB_Close)->Add(this, &CDockGroup::CloseButtonPressed);
		mpTitleBar->GetButtonEvent(DTB_Lock)->Add(this, &CDockGroup::LockButtonPressed);
		mpTitleBar->ShowButton(DTB_Lock, true);
		AddComponent(mpTitleBar);
	}
	AddComponent(mpTabs);
	OTMallocHeld<CRoundedCorners>(mpCorners, pWindow, pManager->GetColour(TC_DockBackground), pManager->GetMetric(TM_DockIslandRadius));
	AddComponent(mpCorners);
	mpTabs->GetSelectionEvent()->Add(this, &CDockGroup::TabSelected);
	mpTabs->GetDragEvent()->Add(this, &CDockGroup::TabDragged);
	mpTabs->GetDoubleClickEvent()->Add(this, &CDockGroup::TabDoubleClicked);
	mpTabs->GetClickEvent()->Add(this, &CDockGroup::TabClicked);
	mpTabs->GetCloseRequestEvent()->Add(this, &CDockGroup::TabCloseRequested);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::Class(void)
{
	CDockNode::Class();

	U_Int32(miID);
	U_Bool(mbDocuments);
	U_Bool(mbActive);
	M_Pointer(mpBackground);
	M_Pointer(mpTitleBar);
	M_Pointer(mpTabs);
	M_Pointer(mpCorners);
	M_Pointer(mpTabLock);
	M_Embedded(maPanes);
	M_Pointer(mpDocumentMenu);
	M_Pointer(mpToolMenu);
	M_Pointer(mpMenuPane);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::Free(void)
{
	StopListening(mpDocumentMenu);
	StopListening(mpToolMenu);
	if (mpTabs.IsNotNull())
	{
		mpTabs->GetSelectionEvent()->Remove(this);
		mpTabs->GetDragEvent()->Remove(this);
		mpTabs->GetDoubleClickEvent()->Remove(this);
		mpTabs->GetClickEvent()->Remove(this);
		mpTabs->GetCloseRequestEvent()->Remove(this);
	}
	if (mpTitleBar.IsNotNull())
	{
		mpTitleBar->RemoveListener(this);
	}
	CDockNode::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EDockNodeKind CDockGroup::GetKind(void)
{
	return DNK_Group;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::GetPanes(CArray<CDockPane>* paPanes)
{
	size	i;

	for (i = 0; i < NumPanes(); i++)
	{
		paPanes->Add(GetPane(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockGroup> CDockGroup::FindGroupAt(int x, int y)
{
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockGroup> CDockGroup::GetFirstGroup(void)
{
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::SetRequiredSize(void)
{
	msRequiredSize.Init(DOCK_MINIMUM_SIZE, DOCK_MINIMUM_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar along the top, the tabs under it, the background under
// both and the corners over them.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	int32		iTitle;
	SInt32Vec2	sTabsPosition;
	SInt32Vec2	sTabsSize;

	SetActualBounds(sPosition, sAreaSize);
	SetContainerBounds(sPosition, sAreaSize);
	mpBackground->Layout(sPosition, sAreaSize);
	iTitle = 0;
	if (mpTitleBar.IsNotNull())
	{
		iTitle = mpManager->GetMetric(TM_DockTitleBarHeight);
		if (iTitle > sAreaSize.y)
		{
			iTitle = sAreaSize.y;
		}
		mpTitleBar->Layout(sPosition, SInt32Vec2(sAreaSize.x, iTitle));
	}
	sTabsPosition.Init(sPosition.x, sPosition.y + iTitle);
	sTabsSize.Init(sAreaSize.x, sAreaSize.y - iTitle);
	mpTabs->Layout(sTabsPosition, sTabsSize);
	mpCorners->Layout(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The pane's tab goes at uiIndex, or after the others.  It is selected.
// A document's tab has a close cross; a tool is closed by the title bar.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::AddPane(Ptr<CDockPane> pPane, size uiIndex)
{
	Ptr<CTabComponent>	pTab;
	bool				bClosable;

	if (uiIndex > maPanes.NumElements())
	{
		uiIndex = maPanes.NumElements();
	}
	bClosable = mbDocuments && pPane->IsClosable();
	if (IsLocked() && !pPane->IsLocked() && !mpManager->GetState()->IsReadingLayout())
	{
		//A pane put in a locked group is locked with it, as a file opened among locked documents.
		pPane->SetLocked(true);
	}
	maPanes.Add(pPane);
	pPane->SetGroup(this);
	pTab = mpTabs->InsertTab(uiIndex, pPane->GetTitle(), pPane->GetContent(), pPane->GetIcon(), bClosable);
	pTab->SetContextMenu(GetMenu(pPane));
	if (pPane->GetTabFont().IsNotNull())
	{
		pTab->SetTextFont(pPane->GetTabFont());
	}
	mpTabs->Select(pTab);
	UpdateTitle();
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the pane's tab off without closing it.  Returns false if the pane
// isn't in the group.
//
//////////////////////////////////////////////////////////////////////////
bool CDockGroup::TakePane(Ptr<CDockPane> pPane)
{
	size				uiSlot;
	Ptr<CTabComponent>	pTab;

	uiSlot = SlotOf(pPane);
	pTab = GetTab(pPane);
	if ((uiSlot == ARRAY_ELEMENT_NOT_FOUND) || pTab.IsNull())
	{
		return false;
	}
	pTab->SetContextMenu(NULL);
	if (mpMenuPane == pPane)
	{
		mpMenuPane = NULL;
	}
	if (mpManager->GetState()->GetMenuPane() == pPane)
	{
		mpManager->GetState()->SetMenuPane(NULL);
	}
	maPanes.RemoveAt(uiSlot);
	mpTabs->TakeTab(pTab);
	if (pPane->GetGroup() == this)
	{
		pPane->SetGroup(NULL);
	}
	UpdateTitle();
	LayoutChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::SelectPane(Ptr<CDockPane> pPane)
{
	size	uiIndex;

	uiIndex = IndexOfPane(pPane);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		mpTabs->Select(uiIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for an empty group.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CDockGroup::GetSelectedPane(void)
{
	Ptr<CTabComponent>	pTab;

	pTab = mpTabs->GetSelected();
	if (pTab.IsNull())
	{
		return NULL;
	}
	return GetPane(mpTabs->IndexOf(pTab));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDockGroup::IndexOfPane(Ptr<CDockPane> pPane)
{
	if (SlotOf(pPane) == ARRAY_ELEMENT_NOT_FOUND)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return mpTabs->IndexOfPage(pPane->GetContent());
}


//////////////////////////////////////////////////////////////////////////
//
// Where the pane is in maPanes, which isn't in tab order:
// the tabbed container moves tabs itself, to show the selected one.
//
//////////////////////////////////////////////////////////////////////////
size CDockGroup::SlotOf(Ptr<CDockPane> pPane)
{
	size	i;

	for (i = 0; i < maPanes.NumElements(); i++)
	{
		if (maPanes.Get(i) == pPane)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane on the tab at uiIndex, in the order the tabs are on the bar.
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CDockGroup::GetPane(size uiIndex)
{
	Ptr<CComponent>	pPage;
	size			i;

	if (uiIndex >= mpTabs->NumTabs())
	{
		return NULL;
	}
	pPage = mpTabs->GetPage(uiIndex);
	for (i = 0; i < maPanes.NumElements(); i++)
	{
		if (maPanes.Get(i)->GetContent() == pPage)
		{
			return maPanes.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane's title or icon changed.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::PaneChanged(Ptr<CDockPane> pPane)
{
	Ptr<CTabComponent>	pTab;

	pTab = GetTab(pPane);
	if (pTab.IsNull())
	{
		return;
	}
	if (StringCompare(pTab->GetText(), pPane->GetTitle()) != 0)
	{
		pTab->SetText(pPane->GetTitle());
	}
	if (pTab->GetIcon().IsNotNull() && pPane->GetIcon().IsNotNull())
	{
		pTab->GetIcon()->SetCel(pPane->GetIcon());
	}
	pTab->SetTextFont(pPane->GetTabFont());
	UpdateTitle();
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar shows the selected pane's title.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::UpdateTitle(void)
{
	Ptr<CDockPane>	pPane;

	if (mpTitleBar.IsNull())
	{
		UpdateTabLock();
		return;
	}
	pPane = GetSelectedPane();
	mpTitleBar->SetTitle(pPane.IsNotNull() ? pPane->GetTitle() : "");
	mpTitleBar->ShowButton(DTB_Close, pPane.IsNotNull() && pPane->IsClosable());
	mpTitleBar->SetLocked(IsLocked());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of its panes is locked: its padlock shows closed and its
// title bar doesn't undock it.
//
//////////////////////////////////////////////////////////////////////////
bool CDockGroup::IsLocked(void)
{
	size	i;

	for (i = 0; i < NumPanes(); i++)
	{
		if (GetPane(i)->IsLocked())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The group with the active pane has its title bar highlighted.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::SetActive(bool bActive)
{
	mbActive = bActive;
	if (mpTitleBar.IsNotNull())
	{
		mpTitleBar->SetActive(bActive);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window position menu of the group's documents (bDocuments) or
// tools, shared by their tabs.  A document's has Float, Dock, Close and
// Close Multiple, with Close All, Close Others, Close Unmodified and Close
// to the Left and Right, as IntelliJ's tabs; a tool's the rest.  pMenu
// is new and empty, made held in its field.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::FillMenu(Ptr<CMenuContainer> pMenu, bool bDocuments)
{
	Ptr<CMenuContainer>	pClose;

	AddMenuItem(pMenu, DMI_Float);
	AddMenuItem(pMenu, DMI_Dock);
	if (bDocuments)
	{
		pMenu->AddSeparator();
		AddMenuItem(pMenu, DMI_Close);
		pClose = pMenu->AddSubMenu(gaszDockMenuItems[DMI_CloseMultiple]);
		pMenu->GetItem(pMenu->NumItems() - 1)->SetTag(DMI_CloseMultiple);
		AddMenuItem(pClose, DMI_CloseAll);
		AddMenuItem(pClose, DMI_CloseOthers);
		AddMenuItem(pClose, DMI_CloseUnmodified);
		AddMenuItem(pClose, DMI_CloseLeft);
		AddMenuItem(pClose, DMI_CloseRight);
		pClose->GetOpeningEvent()->Add(this, &CDockGroup::CloseMenuOpening);
		if (mpManager->GetState()->GetListener())
		{
			mpManager->GetState()->GetListener()->DocumentMenuCreated(pMenu);
		}
	}
	else
	{
		AddMenuItem(pMenu, DMI_DockAsDocument);
		AddMenuItem(pMenu, DMI_AutoHide);
		AddMenuItem(pMenu, DMI_Hide);
	}
	pMenu->GetOpeningEvent()->Add(this, &CDockGroup::MenuOpening);
	pMenu->GetItemClickEvent()->Add(this, &CDockGroup::MenuItemClicked);
}


//////////////////////////////////////////////////////////////////////////
//
// The group stops listening to pMenu and its Close Multiple, if it was
// made.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::StopListening(Ptr<CMenuContainer> pMenu)
{
	size	i;

	if (pMenu.IsNull())
	{
		return;
	}
	pMenu->GetOpeningEvent()->Remove(this);
	pMenu->GetItemClickEvent()->Remove(this);
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		if (pMenu->GetItem(i)->HasSubMenu())
		{
			pMenu->GetItem(i)->GetSubMenu()->GetOpeningEvent()->Remove(this);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The item is tagged with what it does.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::AddMenuItem(Ptr<CMenuContainer> pMenu, EDockMenuItem eItem)
{
	pMenu->AddItem(gaszDockMenuItems[eItem])->SetTag(eItem);
}


//////////////////////////////////////////////////////////////////////////
//
// The window position menu pPane's tab has: the group's document menu or
// its tool menu, made the first time a pane needs it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CDockGroup::GetMenu(Ptr<CDockPane> pPane)
{
	if (pPane->IsDocument())
	{
		if (mpDocumentMenu.IsNull())
		{
			OTMallocHeld<CMenuContainer>(mpDocumentMenu, mpWindow, mpManager->GetTheme());
			FillMenu(mpDocumentMenu, true);
		}
		return mpDocumentMenu;
	}
	if (mpToolMenu.IsNull())
	{
		OTMallocHeld<CMenuContainer>(mpToolMenu, mpWindow, mpManager->GetTheme());
		FillMenu(mpToolMenu, false);
	}
	return mpToolMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// pPane's menu opens at sPosition, for pPane, as from the title bar's menu
// button.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::OpenMenu(Ptr<CDockPane> pPane, SInt32Vec2 sPosition)
{
	mpMenuPane = pPane;
	mpManager->GetState()->SetMenuPane(pPane);
	GetMenu(pPane)->Open(sPosition, this, true);
}


//////////////////////////////////////////////////////////////////////////
//
// A menu opening from a tab is for the tab's pane; from the group (see
// OpenMenu) it is for the pane already chosen.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::MenuOpening(CMenuContainer* pcMenu)
{
	size	i;

	for (i = 0; i < NumPanes(); i++)
	{
		if ((CComponent*)&GetTab(GetPane(i)) == &pcMenu->GetOpener())
		{
			mpMenuPane = GetPane(i);
			mpManager->GetState()->SetMenuPane(mpMenuPane);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTabComponent> CDockGroup::GetTab(Ptr<CDockPane> pPane)
{
	size	uiIndex;

	uiIndex = IndexOfPane(pPane);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	return mpTabs->GetTab(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDockGroup::FindTab(CTabComponent* pcTab)
{
	return mpTabs->IndexOf(pcTab);
}


//////////////////////////////////////////////////////////////////////////
//
// The pane pcTab shows, NULL if it isn't one of the group's tabs.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CDockGroup::GetTabPane(CTabComponent* pcTab)
{
	size	uiIndex;

	uiIndex = FindTab(pcTab);
	if (uiIndex < NumPanes())
	{
		return GetPane(uiIndex);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabSelected(CTabComponent* pcTab)
{
	Ptr<CDockPane>	pPane;

	UpdateTitle();
	pPane = GetTabPane(pcTab);
	if (pPane.IsNotNull())
	{
		mpManager->PaneSelected(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tab clicked activates its pane: its content (its focus target) gets
// the keys, as IntelliJ's editor does when its tab is clicked.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabClicked(CTabComponent* pcTab)
{
	Ptr<CDockPane>	pPane;

	pPane = GetTabPane(pcTab);
	if (pPane.IsNotNull())
	{
		mpManager->Activate(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The manager takes the rest of the drag.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabDragged(CTabComponent* pcTab)
{
	Ptr<CDockPane>	pPane;

	pPane = GetTabPane(pcTab);
	if (pPane.IsNotNull() && !(pPane->IsLocked() && (pPane->GetState() == DPS_Docked)))
	{
		mpManager->BeginPaneDrag(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A docked pane floats, unless it is locked; a floating one docks back.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabDoubleClicked(CTabComponent* pcTab)
{
	Ptr<CDockPane>	pPane;

	pPane = GetTabPane(pcTab);
	if (pPane.IsNotNull() && !(pPane->IsLocked() && (pPane->GetState() == DPS_Docked)))
	{
		mpManager->ToggleFloat(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The manager asks the application before a document closes.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabCloseRequested(CTabComponent* pcTab)
{
	Ptr<CDockPane>	pPane;

	pPane = GetTabPane(pcTab);
	if (pPane.IsNotNull())
	{
		mpManager->Close(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group is dragged, unless it is docked and locked.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TitleDragged(CDockTitleBar* pcTitleBar)
{
	if (!IsLockedDocked())
	{
		mpManager->BeginGroupDrag(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A docked group floats, unless it is locked; a floating one docks back.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TitleDoubleClicked(CDockTitleBar* pcTitleBar)
{
	if (!IsLockedDocked())
	{
		mpManager->ToggleFloatGroup(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The padlock locks every pane of the group, or unlocks them all if any is
// locked.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::LockButtonPressed(CDockTitleBar* pcTitleBar)
{
	mpManager->SetGroupLocked(this, !IsLocked());
}


//////////////////////////////////////////////////////////////////////////
//
// A document group's padlock locks its panes, or unlocks them all if any
// is locked.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::TabLockPressed(int x, int y)
{
	mpManager->SetGroupLocked(this, !IsLocked());
}


//////////////////////////////////////////////////////////////////////////
//
// A document group's padlock, at its tab bar's right, is closed while any
// of its panes is locked.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::UpdateTabLock(void)
{
	if (mpTabLock.IsNotNull())
	{
		mpTabLock->SetCel(mpManager->GetTheme()->GetImage(IsLocked() ? TI_Lock : TI_Unlock));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the group is docked with a locked pane, so its title bar
// doesn't undock it.
//
//////////////////////////////////////////////////////////////////////////
bool CDockGroup::IsLockedDocked(void)
{
	return IsLocked() && (NumPanes() > 0) && (GetPane(0)->GetState() == DPS_Docked);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected pane's menu opens under the chevron.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::MenuButtonPressed(CDockTitleBar* pcTitleBar)
{
	Ptr<CIconComponent>	pButton;
	SInt32Vec2			sPosition;
	Ptr<CDockPane>		pPane;

	pPane = GetSelectedPane();
	if (pPane.IsNull())
	{
		return;
	}
	pButton = mpTitleBar->GetButton(DTB_Menu);
	sPosition = pButton->GetPosition();
	sPosition.y += pButton->GetActualSize().y;
	OpenMenu(pPane, sPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// The whole group auto hides, as Visual Studio's pin does.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::PinButtonPressed(CDockTitleBar* pcTitleBar)
{
	mpManager->AutoHideGroup(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected pane is hidden, as Visual Studio's cross does.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::CloseButtonPressed(CDockTitleBar* pcTitleBar)
{
	Ptr<CDockPane>	pPane;

	pPane = GetSelectedPane();
	if (pPane.IsNotNull())
	{
		mpManager->Close(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An item of one of the panes' menus.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::MenuItemClicked(CMenuItem* pcItem)
{
	int32	iItem;

	iItem = pcItem->GetTag();
	if ((iItem < 0) || (iItem >= DMI_NumItems) || (iItem == DMI_CloseMultiple) || mpMenuPane.IsNull())
	{
		return;
	}
	mpManager->MenuChosen(mpMenuPane, (EDockMenuItem)iItem);
}


//////////////////////////////////////////////////////////////////////////
//
// Close Multiple's items that would close nothing are disabled as it
// opens: Close Others with one tab, to the left of the first tab, to the
// right of the last, Unmodified when every tab is modified.
//
//////////////////////////////////////////////////////////////////////////
void CDockGroup::CloseMenuOpening(CMenuContainer* pcMenu)
{
	Ptr<CDockPane>	pPane;
	size			uiIndex;
	size			uiPanes;
	size			i;
	bool			bUnmodified;

	pPane = mpMenuPane;
	if (pPane.IsNull())
	{
		return;
	}
	uiIndex = IndexOfPane(pPane);
	uiPanes = NumPanes();
	bUnmodified = false;
	for (i = 0; i < uiPanes; i++)
	{
		if (!mpManager->IsPaneModified(GetPane(i)))
		{
			bUnmodified = true;
		}
	}
	pcMenu->GetItem(DMI_CloseOthers - DMI_CloseAll)->SetEnabled(uiPanes > 1);
	pcMenu->GetItem(DMI_CloseUnmodified - DMI_CloseAll)->SetEnabled(bUnmodified);
	pcMenu->GetItem(DMI_CloseLeft - DMI_CloseAll)->SetEnabled(uiIndex > 0);
	pcMenu->GetItem(DMI_CloseRight - DMI_CloseAll)->SetEnabled(uiIndex + 1 < uiPanes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size					CDockGroup::NumPanes(void) { return maPanes.NumElements(); }
bool					CDockGroup::IsActive(void) const { return mbActive; }
int32					CDockGroup::GetID(void) const { return miID; }
void					CDockGroup::SetID(int32 iID) { miID = iID; }
bool					CDockGroup::IsDocumentGroup(void) const { return mbDocuments; }
Ptr<CTabbedContainer>	CDockGroup::GetTabs(void) const { return mpTabs; }
Ptr<CDockTitleBar>		CDockGroup::GetTitleBar(void) const { return mpTitleBar; }
bool CDockGroup::IsPointInHeader(int x, int y) { return (mpTitleBar.IsNotNull() && mpTitleBar->IsPointIn(x, y)) || mpTabs->IsPointInBar(x, y); }  //Its title bar or its tabs; x and y are in window client space.


size					CDockGroup::CountPanes(void) { return NumPanes(); }
Ptr<CDockPane>			CDockGroup::GetTreePane(size uiIndex) { return GetPane(uiIndex); }


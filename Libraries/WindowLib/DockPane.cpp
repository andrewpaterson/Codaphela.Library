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
#include "DockGroup.h"
#include "DockManager.h"
#include "DockPane.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockPlace::BesideWell(EDockSide eSide, int32 iSize)
{
	eKind = DPL_BesideWell;
	this->eSide = eSide;
	this->iSize = iSize;
	szPaneID = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockPlace::WithPane(const char* szPaneID)
{
	eKind = DPL_WithPane;
	eSide = DS_Centre;
	iSize = 0;
	this->szPaneID = szPaneID;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockPlace::BesidePane(const char* szPaneID, EDockSide eSide, int32 iSize)
{
	eKind = DPL_BesidePane;
	this->eSide = eSide;
	this->iSize = iSize;
	this->szPaneID = szPaneID;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockPlace::InWell(void)
{
	eKind = DPL_InWell;
	eSide = DS_Centre;
	iSize = 0;
	szPaneID = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockPlace::Hidden(void)
{
	eKind = DPL_Hidden;
	eSide = DS_None;
	iSize = 0;
	szPaneID = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Nowhere: no group, no neighbour.
//
//////////////////////////////////////////////////////////////////////////
void SDockRestore::Init(void)
{
	iGroup = 0;
	iIndex = 0;
	szNeighbour.Init();
	eSide = DS_None;
	iSize = 0;
	iNeighbourSize = 0;
	bInWell = false;
	eState = DPS_Docked;
	szFloatNeighbour.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockRestore::Kill(void)
{
	szFloatNeighbour.Kill();
	szNeighbour.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The restore must be Init'ed.
//
//////////////////////////////////////////////////////////////////////////
void SDockRestore::Copy(SDockRestore* psSource)
{
	iGroup = psSource->iGroup;
	iIndex = psSource->iIndex;
	SetNeighbour(psSource->szNeighbour.Text());
	eSide = psSource->eSide;
	iSize = psSource->iSize;
	iNeighbourSize = psSource->iNeighbourSize;
	bInWell = psSource->bInWell;
	eState = psSource->eState;
	SetFloatNeighbour(psSource->szFloatNeighbour.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void SDockRestore::SetNeighbour(const char* szNew)
{
	szNeighbour.Kill();
	szNeighbour.Init();
	if (szNew)
	{
		szNeighbour.Append(szNew);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void SDockRestore::SetFloatNeighbour(const char* szNew)
{
	szFloatNeighbour.Kill();
	szFloatNeighbour.Init();
	if (szNew)
	{
		szFloatNeighbour.Append(szNew);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SDockRestore::IsSet(void) const
{
	return (iGroup != 0) || !szNeighbour.Empty() || bInWell;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside the document well on a side, or beside a node holding it.
//
//////////////////////////////////////////////////////////////////////////
bool SDockRestore::IsBesideWell(void)
{
	return (szNeighbour.Equals(DOCK_WELL_NEIGHBOUR) || szNeighbour.Equals(DOCK_AROUND_WELL_NEIGHBOUR)) && (eSide != DS_None) && (eSide != DS_Centre);
}


//////////////////////////////////////////////////////////////////////////
//
// Beside a node holding the document well and more, as a group docked
// along the edge of the whole area is.
//
//////////////////////////////////////////////////////////////////////////
bool SDockRestore::IsAroundWell(void)
{
	return IsBesideWell() && szNeighbour.Equals(DOCK_AROUND_WELL_NEIGHBOUR);
}


//////////////////////////////////////////////////////////////////////////
//
// psDefault can be NULL: a tool goes beside the well on the left, a
// document in the well.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::Init(const char* szID, const char* szTitle, Ptr<CImageCel> pIcon, Ptr<CComponent> pContent, EDockPaneKind eKind, SDockPlace* psDefault)
{
	PreInit();

	mszID.Init(szID);
	mszTitle.Init(szTitle);
	mpIcon = pIcon;
	mpTabFont = NULL;
	mpContent = pContent;
	mpFocusTarget = NULL;
	meKind = eKind;
	mbClosable = true;
	mbLocked = false;
	meState = DPS_Removed;
	mpGroup = NULL;
	mpManager = NULL;

	mszDefaultPane.Init();
	if (psDefault)
	{
		meDefaultKind = psDefault->eKind;
		meDefaultSide = psDefault->eSide;
		miDefaultSize = psDefault->iSize;
		if (psDefault->szPaneID)
		{
			mszDefaultPane.Append(psDefault->szPaneID);
		}
	}
	else if (eKind == DPK_Document)
	{
		meDefaultKind = DPL_InWell;
		meDefaultSide = DS_Centre;
		miDefaultSize = 0;
	}
	else
	{
		meDefaultKind = DPL_BesideWell;
		meDefaultSide = DS_Left;
		miDefaultSize = 0;
	}

	msRestore.Init();
	mcFloatRectangle.Init(0, 0, 0, 0);
	meAutoHideSide = DS_None;
	miAutoHideSize = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_String(mszID);
	U_String(mszTitle);
	M_Pointer(mpIcon);
	M_Pointer(mpTabFont);
	M_Pointer(mpContent);
	M_Pointer(mpFocusTarget);
	U_Enum(meKind);
	U_Bool(mbClosable);
	U_Bool(mbLocked);
	U_Enum(meState);
	M_Pointer(mpGroup);
	M_Pointer(mpManager);
	U_Enum(meDefaultKind);
	U_Enum(meDefaultSide);
	U_Int32(miDefaultSize);
	U_String(mszDefaultPane);
	U_Int32(msRestore.iGroup);
	U_Int32(msRestore.iIndex);
	U_String(msRestore.szNeighbour);
	U_Enum(msRestore.eSide);
	U_Int32(msRestore.iSize);
	U_Bool(msRestore.bInWell);
	U_Enum(msRestore.eState);
	U_String(msRestore.szFloatNeighbour);
	U_Data(CInt32Rect, mcFloatRectangle);
	U_Enum(meAutoHideSide);
	U_Int32(miAutoHideSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::Free(void)
{
	mszID.Kill();
	mszTitle.Kill();
	mszDefaultPane.Kill();
	msRestore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everything showing the pane shows its new title: its tab and title
// bar, its auto hide tab and flyout, its floating window's title.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetTitle(const char* szTitle)
{
	mszTitle.Kill();
	mszTitle.Init(szTitle);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetIcon(Ptr<CImageCel> pIcon)
{
	mpIcon = pIcon;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's text is drawn in pFont, the theme's if NULL, wherever the
// pane goes; an IDE colours its files' tabs by their git status.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetTabFont(Ptr<CFont> pFont)
{
	if (mpTabFont == pFont)
	{
		return;
	}
	mpTabFont = pFont;
	Changed();
}


Ptr<CFont> CDockPane::GetTabFont(void) const { return mpTabFont; }


//////////////////////////////////////////////////////////////////////////
//
// A copy of psRestore is kept.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetRestore(SDockRestore* psRestore)
{
	msRestore.Copy(psRestore);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::ClearRestore(void)
{
	msRestore.Kill();
	msRestore.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Screen pixels, of the floating window's client area.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetFloatRectangle(CInt32Rect* pcRectangle)
{
	mcFloatRectangle.Init(pcRectangle);
}


//////////////////////////////////////////////////////////////////////////
//
// Returns false before the pane has floated.
//
//////////////////////////////////////////////////////////////////////////
bool CDockPane::GetFloatRectangle(CInt32Rect* pcDest)
{
	pcDest->Init(&mcFloatRectangle);
	return (mcFloatRectangle.GetWidth() > 0) && (mcFloatRectangle.GetHeight() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetAutoHide(EDockSide eSide, int32 iSize)
{
	meAutoHideSide = eSide;
	miAutoHideSize = iSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane's id changed, as a document's is when its file is renamed.
// The layout written after has the new id.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetID(const char* szID)
{
	mszID.Set(szID);
}


const char*			CDockPane::GetID(void) const { return mszID.Text(); }
const char*			CDockPane::GetTitle(void) const { return mszTitle.Text(); }
Ptr<CImageCel>		CDockPane::GetIcon(void) const { return mpIcon; }
Ptr<CComponent>		CDockPane::GetContent(void) const { return mpContent; }
Ptr<CComponent>		CDockPane::GetFocusTarget(void) const { return mpFocusTarget; }


//////////////////////////////////////////////////////////////////////////
//
// The component in the content that has the keys when the pane is
// activated or its tab clicked, an editor say, rather than the first one
// that can (a document's toolbar).
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetFocusTarget(Ptr<CComponent> pTarget)
{
	mpFocusTarget = pTarget;
}
EDockPaneKind		CDockPane::GetKind(void) const { return meKind; }
bool				CDockPane::IsDocument(void) const { return meKind == DPK_Document; }
bool				CDockPane::IsTool(void) const { return meKind == DPK_Tool; }
bool				CDockPane::IsClosable(void) const { return mbClosable; }
void				CDockPane::SetClosable(bool bClosable) { mbClosable = bClosable; }
bool				CDockPane::IsLocked(void) const { return mbLocked; }


//////////////////////////////////////////////////////////////////////////
//
// While locked, pulling or double clicking its tab or its group's title
// bar doesn't undock it.  Its group's padlock shows it.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::SetLocked(bool bLocked)
{
	if (mbLocked != bLocked)
	{
		mbLocked = bLocked;
		Changed();
	}
}
EDockPaneState		CDockPane::GetState(void) const { return meState; }
void				CDockPane::SetState(EDockPaneState eState) { meState = eState; }
Ptr<CDockGroup>		CDockPane::GetGroup(void) const { return mpGroup; }
void				CDockPane::SetGroup(Ptr<CDockGroup> pGroup) { mpGroup = pGroup; }
bool				CDockPane::IsShown(void) const { return (meState == DPS_Docked) || (meState == DPS_Floating) || (meState == DPS_AutoHidden); }
EDockPlaceKind		CDockPane::GetDefaultKind(void) const { return meDefaultKind; }
EDockSide			CDockPane::GetDefaultSide(void) const { return meDefaultSide; }
int32				CDockPane::GetDefaultSize(void) const { return miDefaultSize; }
const char*			CDockPane::GetDefaultPane(void) const { return mszDefaultPane.Text(); }
bool				CDockPane::HasRestore(void) const { return msRestore.IsSet(); }
SDockRestore*		CDockPane::GetRestore(void) { return &msRestore; }
EDockSide			CDockPane::GetAutoHideSide(void) const { return meAutoHideSide; }
int32				CDockPane::GetAutoHideSize(void) const { return miAutoHideSize; }
void				CDockPane::SetAutoHideSize(int32 iSize) { miAutoHideSize = iSize; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* DockPaneStateToString(EDockPaneState eState)
{
	switch (eState)
	{
	case DPS_Docked:
		return "Docked";
	case DPS_Floating:
		return "Floating";
	case DPS_AutoHidden:
		return "AutoHidden";
	case DPS_Hidden:
		return "Hidden";
	default:
		return "Removed";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// DockPaneStateToString's names back; eDefault for NULL or another name.
//
//////////////////////////////////////////////////////////////////////////
EDockPaneState StringToDockPaneState(const char* szState, EDockPaneState eDefault)
{
	EDockPaneState	aeStates[] = { DPS_Docked, DPS_Floating, DPS_AutoHidden, DPS_Hidden, DPS_Removed };
	size			i;

	if (szState == NULL)
	{
		return eDefault;
	}
	for (i = 0; i < sizeof(aeStates) / sizeof(aeStates[0]); i++)
	{
		if (StringCompare(szState, DockPaneStateToString(aeStates[i])) == 0)
		{
			return aeStates[i];
		}
	}
	return eDefault;
}


//////////////////////////////////////////////////////////////////////////
//
// Its title, icon or tab font changed.
//
//////////////////////////////////////////////////////////////////////////
void CDockPane::Changed(void)
{
	if (mpManager.IsNotNull())
	{
		mpManager->PaneChanged(this);
	}
	else if (mpGroup.IsNotNull())
	{
		mpGroup->PaneChanged(this);
	}
}


void CDockPane::SetManager(Ptr<CDockManager> pManager) { mpManager = pManager; }


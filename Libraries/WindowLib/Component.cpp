/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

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
#include "ContextMenu.h"
#include "Component.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::Init(Ptr<CWindow> pWindow)
{
	PreInit();

	maChildren.Init();
	maInputActions.Init();
	mcActualBounds.Init();
	mcDrawnArea.Init(0, 0, 0, 0);
	msDesiredSize.Init(-1, -1);
	meHorizontalAlignment = CSH_Center;
	meVerticalAlignment = CSV_Center;
	mbCanGetFocus = false;
	mbKeyRepeat = true;
	mbHitAsWhole = false;
	mpParent = NULL;
	mpWindow = pWindow;
	mpContextMenu = NULL;
	meCursor = NC_Arrow;
	mszToolTip.Init();
	//Held by its window until placed, but not the window itself, a component of its own, nor one
	//already attached by what holds it (OMallocHeld): letting go of it later would work out again the distances of all
	//it points to, the theme's among them, that it was nearer to.
	if (pWindow.IsNotNull() && ((CComponent*)&pWindow != this) && !IsAttachedToRoot())
	{
		pWindow->HoldUnplaced(this);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::Free(void)
{
	mszToolTip.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Data(CInt32Rect, mcActualBounds);
	U_Data(CInt32Rect, mcDrawnArea);
	U_2Int32(msDesiredSize);
	U_Enum(meHorizontalAlignment);
	U_Enum(meVerticalAlignment);
	U_Bool(mbCanGetFocus);
	U_Bool(mbKeyRepeat);
	U_Bool(mbHitAsWhole);
	M_Pointer(mpParent);
	M_Embedded(maChildren);
	Nes(M_Pointer(mpWindow));
	M_Embedded(maInputActions);
	M_Pointer(mpContextMenu);
	U_Enum(meCursor);
	U_String(mszToolTip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// For AddInputAction, which initialises it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInputAction> CComponent::MallocInputAction(void)
{
	return OMallocNoI<CInputAction>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::AddInputAction(Ptr<CInputAction> pAction)
{
	maInputActions.Add(pAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::RemoveInputAction(Ptr<CInputAction> pAction)
{
	return maInputActions.Remove(pAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CComponent::NumInputActions(void)
{
	return maInputActions.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The input actions from uiFirst on (in the order they were added) keep
// the layout (CInputAction::SetKeepsLayout).
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetInputActionsKeepLayout(size uiFirst)
{
	size	i;

	for (i = uiFirst; i < maInputActions.NumElements(); i++)
	{
		maInputActions.Get(i)->SetKeepsLayout(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Turns the component's actions for eCommand off or on again.  While
// they are off the command goes on to the parent, as if they weren't
// there; a text area that isn't selectable passes the pointer this way.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetInputActionsEnabled(EComponentInputCommand eCommand, bool bEnabled)
{
	size				i;
	Ptr<CInputAction>	pAction;

	for (i = 0; i < maInputActions.NumElements(); i++)
	{
		pAction = maInputActions.Get(i);
		if ((pAction->GetFilter() == IAF_Command) && (pAction->GetCommand() == eCommand))
		{
			pAction->SetEnabled(bEnabled);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether eCommand would do something here now, as an Edit menu asks: by
// default, whether an enabled action takes it.  A component whose command
// sometimes can't (a text area's undo with nothing to undo) says so.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::CanDoCommand(EComponentInputCommand eCommand)
{
	size				i;
	Ptr<CInputAction>	pAction;

	for (i = 0; i < maInputActions.NumElements(); i++)
	{
		pAction = maInputActions.Get(i);
		if (pAction->IsEnabled() && (pAction->GetFilter() == IAF_Command) && (pAction->GetCommand() == eCommand))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Calls every action that matches, in the order they were added.  Returns
// true if any did, then the event goes no further, unless every one that
// did set the event's bPass.  An action can remove actions, as taking a
// dragged tab off its group takes its context menu's away.  The actions
// that go first (CInputAction::SetGoesFirst) are called before the rest,
// which aren't called if one of those took the event.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::CallInputActions(SComponentInputEvent* psEvent)
{
	Ptr<CInputAction>	pAction;
	size				i;
	bool				bTaken;
	bool				bLayoutKept;
	bool				bFirst;

	bTaken = false;
	bLayoutKept = true;
	bFirst = true;
	do
	{
		for (i = 0; i < maInputActions.NumElements(); i++)
		{
			pAction = maInputActions.Get(i);
			if (pAction.IsNotNull() && (pAction->GoesFirst() == bFirst) && pAction->Matches(psEvent))
			{
				psEvent->bPass = false;
				pAction->Call(psEvent);
				if (!psEvent->bPass)
				{
					bTaken = true;
					bLayoutKept = bLayoutKept && pAction->KeepsLayout();
				}
			}
		}
		bFirst = !bFirst;
	}
	while (!bFirst && !bTaken);
	psEvent->bPass = false;
	if (bTaken)
	{
		psEvent->bLayoutKept = bLayoutKept;
	}
	return bTaken;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::Draw(void)
{
	return DrawChildren();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::DrawChildren(void)
{
	size			i;
	CComponent*		pcComponent;
	bool			bResult;
	size			uiSize;

	//Every paint walks every component: a Ptr made for each, which the array holds anyway, was most of what a small
	//paint cost on the HCP65.  &Get(i) makes one too, a temporary freed at once (HCP65's DRGViewerFixes F4 step 3).
	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		pcComponent = maChildren.GetPlain(i);
		if (IsChildDrawn(pcComponent) && pcComponent->IsDrawn())
		{
			bResult = pcComponent->Draw();
			if (!bResult)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the component, and so its children, is drawn at all.  A
// scroll bar that isn't needed isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsDrawn(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcChild, one of the component's children, is drawn.  A list's
// highlight isn't while nothing is highlighted.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsChildDrawn(CComponent* pcChild)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Works out where the component and its children will draw this paint,
// before anything is drawn.  pcClip is what the components clipping it
// leave, in window space, when bClipped.  Wherever the component drew
// last time and will draw now is damaged in the window if they differ:
// it moved, changed size, appeared or went.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::PrepareDraw(bool bDrawn, bool bClipped, CInt32Rect* pcClip)
{
	CInt32Rect			cArea;
	CInt32Rect			cChildClip;
	bool				bChildClipped;
	size				i;
	size				uiSize;
	CComponent*			pcComponent;

	bDrawn = bDrawn && IsDrawn();
	PrepareArea(bDrawn, bClipped, pcClip, &cArea);
	if (!cArea.Equals(&mcDrawnArea))
	{
		if (mpWindow.IsNotNull())
		{
			mpWindow->AddDamage(&mcDrawnArea);
			mpWindow->AddDamage(&cArea);
		}
		mcDrawnArea.Init(&cArea);
	}

	bChildClipped = bClipped;
	if (bClipped)
	{
		cChildClip.Init(pcClip);
	}
	if (ClipsChildren() && GetContainerBounds(&cChildClip))
	{
		if (bClipped)
		{
			cChildClip.ClipTo(pcClip);
		}
		bChildClipped = true;
	}

	//Plain pointers, as DrawChildren's.
	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		pcComponent = maChildren.GetPlain(i);
		pcComponent->PrepareDraw(bDrawn && IsChildDrawn(pcComponent), bChildClipped, &cChildClip);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the window the component draws this paint, given it is drawn
// (bDrawn) and what clips it.  Most components draw nothing themselves,
// only their children do.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::PrepareArea(bool bDrawn, bool bClipped, CInt32Rect* pcClip, CInt32Rect* pcArea)
{
	pcArea->Init(0, 0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The component and its children are no longer drawn, they were taken
// out of the window: where they drew is damaged.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::ForgetDrawn(void)
{
	size	i;
	size	uiSize;

	if (mpWindow.IsNotNull())
	{
		mpWindow->AddDamage(&mcDrawnArea);
	}
	mcDrawnArea.Init(0, 0, 0, 0);

	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		maChildren.Get(i)->ForgetDrawn();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the component and its children show must be drawn again: each
// draws again at the next paint and where it drew is damaged.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::ContentChanged(void)
{
	size	i;
	size	uiSize;

	MarkContentChanged();
	if (mpWindow.IsNotNull())
	{
		mpWindow->AddDamage(&mcDrawnArea);
	}

	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		maChildren.Get(i)->ContentChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas notes that it must draw itself again.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::MarkContentChanged(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::AddComponent(Ptr<CComponent> pComponent)
{
	ChildrenChanged();
	maChildren.Add(pComponent);
	pComponent->mpParent = this;
	if (pComponent->mpWindow.IsNotNull())
	{
		pComponent->mpWindow->Placed(pComponent);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::RemoveComponent(Ptr<CComponent> pComponent)
{
	if (!maChildren.Remove(pComponent))
	{
		return false;
	}

	LetGo(pComponent);
	ChildrenChanged();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::RemoveAllComponents(void)
{
	size				i;
	Ptr<CComponent>		pComponent;
	size				uiSize;

	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		pComponent = maChildren.Get(i);
		LetGo(pComponent);
	}
	ChildrenChanged();
	return maChildren.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A child being removed: nothing in it stays hovered, focussed or
// dragging, and it has no parent.  Its window holds it until the end of
// the pass, as it holds a component not yet placed, so one moved to
// another parent stays attached on the way.  Not
// while either is being freed.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::LetGo(Ptr<CComponent> pComponent)
{
	pComponent->ForgetDrawn();
	if (mpWindow)
	{
		mpWindow->GetFocus()->Forget(pComponent);
	}
	pComponent->mpParent = NULL;
	if (pComponent->mpWindow.IsNotNull() && !(pComponent->GetFlags() & OBJECT_FLAGS_FREED) && !(pComponent->mpWindow->GetFlags() & OBJECT_FLAGS_FREED) && !pComponent->IsKeptWhenLetGo(this))
	{
		pComponent->mpWindow->HoldUnplaced(&pComponent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this, being let go of by pcParent, is kept attached by what
// owns it, so its window needn't hold it until the end of the pass (and
// letting go of it there work out again the distances of all it points
// to).  No component is unless it says so: a menu is, held by its bar's
// item, its item or its context menu while its popup comes and goes.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsKeptWhenLetGo(CComponent* pcParent)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something attached other than pcParent's children holds this.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsHeldBesidesChildrenOf(CComponent* pcParent)
{
	CArrayBaseObjectPtrE32	apcFroms;
	size					i;
	CBaseObject*			pcFrom;
	bool					bHeld;

	apcFroms.Init();
	GetHeapFroms(&apcFroms);
	bHeld = false;
	for (i = 0; i < apcFroms.NumElements(); i++)
	{
		pcFrom = apcFroms.GetPtr(i);
		if ((pcFrom != (CBaseObject*)&pcParent->maChildren) && pcFrom->IsAttachedToRoot())
		{
			bHeld = true;
			break;
		}
	}
	apcFroms.Kill();
	return bHeld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CComponent::NumComponents(void)
{
	return maChildren.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::GetContainerBounds(CInt32Rect* pcDest)
{
	//The only way the function can be called is if the component is not a container.
	if (mpParent)
	{
		return mpParent->GetContainerBounds(pcDest);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the component is pAncestor or is somewhere inside it.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsWithin(Ptr<CComponent> pAncestor)
{
	Ptr<CComponent>	pComponent;

	if (pAncestor.IsNull())
	{
		return false;
	}

	pComponent = this;
	while (pComponent.IsNotNull())
	{
		if (pComponent == pAncestor)
		{
			return true;
		}
		pComponent = pComponent->GetParent();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A component that clips its children, like a scroll pane, only lets them
// draw inside its container bounds.  Most components draw their children
// wherever they are laid out.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::ClipsChildren(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The area, in window client space, this component can be drawn in: the
// overlap of the container bounds of every ancestor that clips its
// children.  Returns false if no ancestor clips, so the component can be
// drawn anywhere.  The area can be empty.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::GetClip(CInt32Rect* pcClip)
{
	Ptr<CComponent>	pAncestor;
	CInt32Rect		cBounds;
	bool			bClipped;

	bClipped = false;
	pAncestor = mpParent;
	while (pAncestor.IsNotNull())
	{
		if (pAncestor->ClipsChildren() && pAncestor->GetContainerBounds(&cBounds))
		{
			if (bClipped)
			{
				pcClip->ClipTo(&cBounds);
			}
			else
			{
				pcClip->Init(&cBounds);
				bClipped = true;
			}
		}
		pAncestor = pAncestor->GetParent();
	}
	return bClipped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsPointIn(int x, int y)
{
	//x and y are in window client space.  The right and bottom edges belong to the next component over.
	return mcActualBounds.ContainsPoint(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CComponent::FindComponentAt(int x, int y)
{
	size					i;
	Ptr<CComponent>			pComponent;
	size					uiSize;
	CInt32Rect				cBounds;

	//x and y are in window client space.
	if (!IsPointIn(x, y))
	{
		return NULL;
	}
	if (mbHitAsWhole)
	{
		return this;
	}

	//Children are only found where they can be drawn.  The right and bottom edges belong to the next component over.
	if (ClipsChildren() && GetContainerBounds(&cBounds))
	{
		if (!cBounds.ContainsPoint(x, y))
		{
			return this;
		}
	}

	//Children drawn later are drawn over earlier ones so they are searched first.
	uiSize = maChildren.NumElements();
	for (i = uiSize; i > 0; i--)
	{
		pComponent = maChildren.Get(i - 1);
		pComponent = pComponent->FindComponentAt(x, y);
		if (pComponent)
		{
			return pComponent;
		}
	}

	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{

	SetPosition(sPosition);
	SetActualSize(sAreaSize);

	LayoutChildren(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::LayoutChildren(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	size					i;
	Ptr<CComponent>			pComponent;
	size					uiSize;

	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		pComponent = maChildren.Get(i);
		pComponent->Layout(sPosition, sAreaSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsFocussed(void)
{
	if (mpWindow->GetFocus()->GetFocussedComponent() == this)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A component with a caret, a text area say, says where it is in the
// window, cut to what of it shows (see GetClip), right and bottom
// exclusive, and its colour.  The window draws it, blinking, over what it
// paints (see CWindow::PaintCaret).  False for none, as here.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::GetCaretRect(CInt32Rect* pcDest, ARGB32* psColour)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Focussed in the active window, so it gets the keys.  A component keeps
// focus while its window is inactive, but it doesn't have it.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::HasFocus(void)
{
	return IsFocussed() && mpWindow->GetFocus()->IsActive();
}


//////////////////////////////////////////////////////////////////////////
//
// The component is the one under the pointer, not one of its children.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::IsMouseOver(void)
{
	return mpWindow->GetFocus()->IsMouseOver(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The focus tells a component it has gained or lost focus and that the
// pointer has moved into, out of or over it; MovedOver's x and y are
// relative to the component's top left.
//
// All but MovedOver tell FocusOrMouseOverChanged, for a component whose
// look only depends on HasFocus and IsMouseOver.  The focus has already
// changed when they are called, so those say what is now true.  A
// component overriding one calls it too if it uses
// FocusOrMouseOverChanged.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::FocusGained(void) { FocusOrMouseOverChanged(); }
void CComponent::FocusLost(void) { FocusOrMouseOverChanged(); }
void CComponent::MovedInto(void) { FocusOrMouseOverChanged(); }
void CComponent::MovedOutof(void) { FocusOrMouseOverChanged(); }
void CComponent::MovedOver(int x, int y) {}
void CComponent::FocusOrMouseOverChanged(void) {}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetActualSize(int iWidth, int iHeight) { mcActualBounds.SetSize(iWidth, iHeight); }
void CComponent::SetActualSize(SInt32Vec2 sSize) { mcActualBounds.SetSize(sSize.x, sSize.y); }
void CComponent::SetPosition(int x, int y) { mcActualBounds.SetPos(x, y); }
void CComponent::SetPosition(SInt32Vec2 sPosition) { mcActualBounds.SetPos(sPosition.x, sPosition.y); }
SInt32Vec2 CComponent::GetPosition(void) const { return mcActualBounds.msTopLeft; }
bool CComponent::CanGetFocus(void) { return mbCanGetFocus; }
void CComponent::SetCanGetFocus(bool bCanGetFocus) { mbCanGetFocus = bCanGetFocus; }
void CComponent::SetKeyRepeat(bool bKeyRepeat) { mbKeyRepeat = bKeyRepeat; }  //False for one that wants each command or printable once a press, as a game reading the arrows' commands would.
bool CComponent::IsKeyRepeat(void) const { return mbKeyRepeat; }
void CComponent::SetHitAsWhole(bool bHitAsWhole) { mbHitAsWhole = bHitAsWhole; }  //A component made of others, like a button, has the pointer over it and takes focus rather than its parts.
bool CComponent::WantsEnter(void) { return false; }  //Enter goes to the window's default button unless the focussed component wants it.
bool CComponent::WantsEscape(void) { return false; }  //Escape goes to the window's cancel button unless the focussed component wants it.
bool CComponent::IsTabStop(void) const { return mbCanGetFocus; }  //Tab can move the focus to it in a dialog (CFocus::MoveFocus).
const char* CComponent::GetKeyContext(void) { return NULL; }  //The context its keys are read in (see CComponentInput::AddContext), NULL for its parent's (the global keys at the top).
bool CComponent::TakesTyping(void) { return false; }  //A key that types is a character for it, so a context's bare keys aren't read for the component under the pointer.
void CComponent::PopupItemClicked(Ptr<CComponent> pContent, Ptr<CComponent> pItem) {}  //An item in a popup this component opened, like a menu's, was clicked.  The popup has closed.
Ptr<CComponent> CComponent::GetParent(void) const { return mpParent; }
Ptr<CWindow> CComponent::GetWindow(void) const { return mpWindow; }


//////////////////////////////////////////////////////////////////////////
//
// When the input being handled came (CWindow::GetInputTime), now if the
// component is in no window.
//
//////////////////////////////////////////////////////////////////////////
int64 CComponent::GetInputTime(void)
{
	return mpWindow.IsNotNull() ? mpWindow->GetInputTime() : GetDebugTickCount();
}


//////////////////////////////////////////////////////////////////////////
//
// What the component shows has changed: it and its children draw again
// at the next paint, which is soon.  Call it whenever a component's look
// changes; a window that redraws only what changed (see
// CWindow::SetPartialRedraw) draws nothing else.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::Invalidate(void)
{
	ContentChanged();
	if (mpWindow.IsNotNull())
	{
		mpWindow->RequestPaint();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window is laid out again before it is next painted, and the
// component draws again (see Invalidate).  The window keeps its layout
// between paints, so call it whenever a component changes something its
// layout depends on: its text, its size...  Children added or taken out
// see to this themselves (ChildrenChanged).  A component that redraws
// only what of it changed calls LayoutChanged.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::InvalidateLayout(void)
{
	ContentChanged();
	if (mpWindow.IsNotNull())
	{
		mpWindow->InvalidateLayout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Children were added or taken out: the window is laid out again, but
// nothing already drawn changed how it looks.  What appears or goes is
// found when the window is next painted (see PrepareDraw, ForgetDrawn).
//
//////////////////////////////////////////////////////////////////////////
void CComponent::ChildrenChanged(void)
{
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The window is laid out again before it is next painted, but the
// component doesn't draw all of itself again: it invalidates what of it
// changed itself (as a text area does its rows, CCanvas::InvalidateArea).
//
//////////////////////////////////////////////////////////////////////////
void CComponent::LayoutChanged(void)
{
	if (mpWindow.IsNotNull())
	{
		mpWindow->InvalidateLayout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Appends the position and size of this component and every component
// under it, parents first.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SaveLayout(CArrayTemplate<SInt32Vec2>* pasBounds)
{
	size		i;
	SInt32Vec2	sPosition;
	SInt32Vec2	sSize;

	sPosition = GetPosition();
	sSize = GetActualSize();
	pasBounds->Add(&sPosition);
	pasBounds->Add(&sSize);
	for (i = 0; i < maChildren.NumElements(); i++)
	{
		maChildren.Get(i)->SaveLayout(pasBounds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Logs each component, in SaveLayout's order from uiIndex, that has been
// laid out somewhere other than where it was saved.  Returns the index
// after the last component checked.
//
//////////////////////////////////////////////////////////////////////////
size CComponent::CheckLayout(CArrayTemplate<SInt32Vec2>* pasBounds, size uiIndex, size* puiNumLogged)
{
	size			i;
	SInt32Vec2*		psPosition;
	SInt32Vec2*		psSize;
	SInt32Vec2		sPosition;
	SInt32Vec2		sSize;

	if (uiIndex + 1 >= pasBounds->NumElements())
	{
		return uiIndex;
	}

	psPosition = pasBounds->Get(uiIndex);
	psSize = pasBounds->Get(uiIndex + 1);
	sPosition = GetPosition();
	sSize = GetActualSize();
	if (((psPosition->x != sPosition.x) || (psPosition->y != sPosition.y) || (psSize->x != sSize.x) || (psSize->y != sSize.y)) && (*puiNumLogged < 8))
	{
		gcLogger.Error2(__METHOD__, " [", ClassName(), "] moved from [", IntToString(psPosition->x), ", ", IntToString(psPosition->y), "] size [", IntToString(psSize->x), " x ", IntToString(psSize->y),
						"] to [", IntToString(sPosition.x), ", ", IntToString(sPosition.y), "] size [", IntToString(sSize.x), " x ", IntToString(sSize.y), "] but the layout wasn't invalidated.", NULL);
		(*puiNumLogged)++;
	}

	uiIndex += 2;
	for (i = 0; i < maChildren.NumElements(); i++)
	{
		uiIndex = maChildren.Get(i)->CheckLayout(pasBounds, uiIndex, puiNumLogged);
	}
	return uiIndex;
}
void CComponent::ScrollToShow(CInt32Rect* pcRect) { if (mpParent) { mpParent->ScrollToShow(pcRect); } }  //pcRect is in the window's space.  A component that scrolls its content, like a scroll pane, moves it to show the rect.
bool CComponent::GetScrollView(CInt32Rect* pcDest) { if (mpParent) { return mpParent->GetScrollView(pcDest); } return false; }  //The part of the window the component is seen through when it is scrolled.  False if nothing scrolls it.
void CComponent::SetDesiredSize(int iWidth, int iHeight) { msDesiredSize.Init(iWidth, iHeight); InvalidateLayout(); }
SInt32Vec2 CComponent::GetActualSize(void) const { SInt32Vec2 sSize; sSize.Init(mcActualBounds.GetWidth(), mcActualBounds.GetHeight()); return sSize; }
SInt32Vec2 CComponent::GetDesiredSize(void) { return msDesiredSize; }
void CComponent::SetAlignment(EContainerStyleHorizontal eHorizontal, EContainerStyleVertical eVertical) { meHorizontalAlignment = eHorizontal; meVerticalAlignment = eVertical; InvalidateLayout(); }
EContainerStyleHorizontal CComponent::GetHorizontalAlignment(void) const { return meHorizontalAlignment; }
EContainerStyleVertical CComponent::GetVerticalAlignment(void) const { return meVerticalAlignment; }



//////////////////////////////////////////////////////////////////////////
//
// A popup this component opened, see CWindow::OpenPopup, has closed.  If
// it is the context menu the keys go back where they were.  Overrides
// call it.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::PopupClosed(Ptr<CComponent> pContent)
{
	if (mpContextMenu.IsNotNull())
	{
		mpContextMenu->PopupClosed(pContent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pMenu opens on this component, and the components in it without menus
// of their own, with the right button, the Menu key or Shift+F10 (see
// CContextMenu).  NULL for none.  Its items' clicks are heard through its
// item click event.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetContextMenu(Ptr<CMenuContainer> pMenu)
{
	if (mpContextMenu.IsNotNull())
	{
		mpContextMenu->RemoveActions();
		mpContextMenu = NULL;
	}
	if (pMenu.IsNotNull())
	{
		OMallocHeld<CContextMenu>(mpContextMenu, this, pMenu);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new empty context menu in pTheme, as SetContextMenu's, returned to
// add items to.  It is made held by the context menu, so it and its items
// are built attached.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CComponent::CreateContextMenu(Ptr<CWindowTheme> pTheme)
{
	if (mpContextMenu.IsNotNull())
	{
		mpContextMenu->RemoveActions();
		mpContextMenu = NULL;
	}
	OMallocHeld<CContextMenu>(mpContextMenu, this, pTheme, false);
	return mpContextMenu->GetMenu();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CComponent::GetContextMenu(void)
{
	if (mpContextMenu.IsNull())
	{
		return NULL;
	}
	return mpContextMenu->GetMenu();
}


//////////////////////////////////////////////////////////////////////////
//
// Opens the context menu with its top left at sPosition, in window client
// space, as the right button does.  False if there is none or it has no
// items.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::OpenContextMenu(SInt32Vec2 sPosition)
{
	if (mpContextMenu.IsNull())
	{
		return false;
	}
	return mpContextMenu->Open(sPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a context menu opened from the keys (the Menu key or Shift+F10)
// has its top left, in window client space, while this component has the
// keys.  Its top left; a text area says its caret.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CComponent::GetContextMenuPosition(void)
{
	return GetPosition();
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcComponent is in a window's tree: its top parent is a window.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInWindowTree(CComponent* pcComponent)
{
	Ptr<CComponent>	pTop;
	Ptr<CComponent>	pParent;

	pTop = pcComponent;
	pParent = pTop->GetParent();
	while (pParent.IsNotNull())
	{
		pTop = pParent;
		pParent = pTop->GetParent();
	}
	return dynamic_cast<CWindow*>(&pTop) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The component, and everything of it, now belongs to pWindow, as a
// docked pane's content does when it is floated in a window of its own.
// Remove it from its parent first.  Its children move, and so do the
// components it points to that belong to its old window but aren't in
// the rest of that window's tree: pages of tabs not shown, menus, scroll
// bars not shown and the like.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::MoveToWindow(Ptr<CWindow> pWindow)
{
	Ptr<CWindow>					pOld;
	CArrayTemplatePtr<CComponent>	apcToMove;
	CArrayEmbeddedObjectPtr			apcTos;
	CComponent*						pcComponent;
	CComponent*						pcTo;
	size							i;

	pOld = mpWindow;
	if (pOld == pWindow)
	{
		return;
	}

	apcToMove.Init();
	apcToMove.Add(this);
	while (apcToMove.NumElements() > 0)
	{
		pcComponent = apcToMove.GetPtr(apcToMove.NumElements() - 1);
		apcToMove.RemoveTail();
		if (pcComponent->mpWindow != pOld)
		{
			continue;
		}
		pcComponent->mpWindow = pWindow;

		apcTos.Init();
		pcComponent->GetPointerTos(&apcTos);
		for (i = 0; i < apcTos.NumElements(); i++)
		{
			pcTo = dynamic_cast<CComponent*>(apcTos.GetPtr(i));
			if ((pcTo == NULL) || (dynamic_cast<CWindow*>(pcTo) != NULL) || (pcTo->mpWindow != pOld))
			{
				continue;
			}
			if (pcTo->IsWithin(this) || !IsInWindowTree(pcTo))
			{
				apcToMove.Add(pcTo);
			}
		}
		apcTos.Kill();
	}
	apcToMove.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer takes this shape over the component and its children that
// have none of their own.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetCursor(ENativeCursor eCursor)
{
	meCursor = eCursor;
	if (mpWindow.IsNotNull())
	{
		mpWindow->UpdateCursor();
	}
}


ENativeCursor CComponent::GetCursor(void) const { return meCursor; }


//////////////////////////////////////////////////////////////////////////
//
// The text shown after the pointer rests on the component, NULL or "" for
// none.  A tool tip already showing isn't changed.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::SetToolTip(const char* szToolTip)
{
	mszToolTip.Kill();
	mszToolTip.Init(szToolTip);
}


//////////////////////////////////////////////////////////////////////////
//
// Appends the component's tool tip to pszDest.  False if it has none, and
// the pointer resting on it shows its parent's.
//
//////////////////////////////////////////////////////////////////////////
bool CComponent::GetToolTip(CChars* pszDest)
{
	if (mszToolTip.Empty())
	{
		return false;
	}
	pszDest->Append(mszToolTip);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the component was last laid out, in window client space.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::GetActualBounds(CInt32Rect* pcDest)
{
	pcDest->Init(&mcActualBounds);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the component drew itself at the last paint, in window client
// space; empty if it drew nothing itself.
//
//////////////////////////////////////////////////////////////////////////
void CComponent::GetDrawnArea(CInt32Rect* pcDest)
{
	pcDest->Init(&mcDrawnArea);
}


//////////////////////////////////////////////////////////////////////////
//
// The child at uiIndex, in the order they are drawn.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CComponent::GetComponent(size uiIndex)
{
	return maChildren.Get(uiIndex);
}


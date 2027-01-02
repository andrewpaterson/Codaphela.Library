/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#ifndef __WINDOW_H__
#define __WINDOW_H__
#include "Component.h"
#include "Canvas.h"
#include "NativeWindow.h"
#include "CanvasDraw.h"
#include "ComponentInputCommand.h"
#include "Popup.h"
#include "DamageArea.h"
#include "SoundMixer.h"
#include "Clipboard.h"
#include "CommandSet.h"
#include "ComponentEvent.h"
#include "StandardLib/MemberCall.h"
#include "BaseLib/Timer.h"


#define WINDOW_DEFAULT_FRAMES_PER_SECOND	60  //At most one paint every 17 ms; at 30 a key typed soon after a paint waited up to 34 ms for the next.


class CWindowTick;
class CNativeSoundFactory;
class CComponentInput;
class CButton;
class CToolTips;
class CContextMenu;
class CMenuContainer;
class CWindowTheme;


typedef CArrayTemplate<SMemberCall>	CArrayMemberCalls;


//A call posted to be made once a time has come (see PostAfter).
struct SWindowLaterCall
{
	SMemberCall	sCall;
	int64		iDue;  //GetDebugTickCount when it's to be made.
};


typedef CArrayTemplate<SWindowLaterCall>	CArrayWindowLaterCalls;


class CWindow : public CComponent
{
CONSTRUCTABLE(CWindow);
DESTRUCTABLE(CWindow);
protected:
	CChars						mszWindowTitle;
	CNativeWindow*				mpcNativeWindow;
	Ptr<CNativeWindowFactory>	mpFactory;  //Made mpcNativeWindow.  Nes: freed after the window.
	Ptr<CCanvas>				mpCanvas;
	Ptr<CWindowTick>			mpWindowTick;
	bool						mbTicking;
	CFocus						mcFocus;
	CComponentInput*			mpcComponentInput;  //Optional.  Updated every tick when set.
	Ptr<CCommandSet>			mpCommands;  //The application's commands, NULL for none.  Dialogs and tool windows use their owner's.
	Ptr<CToolTips>				mpToolTips;  //Shows the components' tool tips, NULL for none (see SetToolTips).
	Ptr<CButton>				mpDefaultButton;  //Clicked by enter unless the focussed component wants it.
	Ptr<CButton>				mpCancelButton;  //Clicked by escape when no popup is open.
	bool						mbLayoutAgain;  //A component's required size changed while it was being laid out.
	bool						mbLayingOut;  //Layout is laying the components out: LayoutAgain asks for another pass of it.
	CArray<CPopup>				maPopups;  //Open popups, the last opened last.  Each opened by one before it is closed with it.
	Ptr<CSoundMixer>			mpSoundMixer;  //Only if the window was given a sound factory.  Mixes on its own thread while the window is shown.
	Ptr<CClipboard>				mpClipboard;  //The system's clipboard.
	bool						mbContinuous;  //Ticked and painted every pass, as a game is, rather than waiting for events.
	bool						mbRedraw;  //Something has changed since the window was last painted.
	bool						mbLayoutDirty;  //Something the layout depends on has changed since the window was last laid out.
	bool						mbCheckLayoutCache;  //Lay out every paint anyway and log components that moved, see CheckLayoutCache.
	CComponentEvent<CWindow>	mcActivated;  //Called when the window becomes the active window again.
	uint32						muiFrameMilliseconds;  //The least time between paints while waiting for events, 0 for none.
	int64						miLastPaintTime;  //GetDebugTickCount when the last paint started.
	int64						miTickDelay;  //Milliseconds after this tick that another was asked for, -1 if none was.
	Ptr<CWindow>				mpOwner;  //The window a tool window floats over, see ShowOwned.  NULL for the others.
	Ptr<CContextMenu>			mpTextMenu;  //Cut, Copy, Paste and Select All for its text (SetTextMenu), NULL for none.
	Ptr<CWindowTheme>			mpTextMenuTheme;  //What it was made with, for the windows shown over this one.
	bool						mbModal;  //It's being shown by ShowModal, a dialog.
	int32						miInputDepth;  //How many of its input functions are running, for ShowModal to say it is called from input.
	int32						miTickDepth;  //Its tick is running (not a script's), for ShowModal to say it is called from a tick.
	bool						mbKeepsActive;  //It stays active when the platform's focus leaves it (SetKeepsActive).
	CArray<CWindow>				maOwned;  //Tool windows shown over this one, run by its loop.
	CArrayObject				maUnplaced;  //Components made for it and not yet in a parent, held so they're built attached (HoldUnplaced).
	CArrayObject				maThemes;  //Held for as long as the window is (HoldTheme).
	CComponentEvent<CWindow>	mcClosed;  //A tool window was closed by the platform, Alt+F4 say.
	CComponentEvent<CWindow>	mcOwnedShown;  //A tool window was shown over this one (ShowOwned): it is the source.
	CComponentEvent<CWindow>	mcOwnedClosed;  //A tool window over this one closed (CloseOwned): it is the source.
	SMemberCall					msCloseApprover;  //Asked whether the close button may close the window, not set if it always may.
	CArrayMemberCalls			masPosted;  //Called at the next tick, outside the input that posted them (see Post).
	CArrayWindowLaterCalls		masPostedLater;  //Called at the first tick once their time has come (see PostAfter).
	size						muiPostedBatch;  //While RunPostedAt runs: how many of masPosted's first calls are its, still to be made.
	Ptr<CCanvas>				mpCaretBacking;  //What the caret covers, kept so hiding it needn't paint the window.
	CInt32Rect					mcCaret;  //Where the focussed component's caret was drawn, window space, right and bottom exclusive.
	ARGB32						msCaretColour;
	bool						mbCaretPainted;  //The caret's place was kept by the last paint: blinking only changes it.
	CDamageArea					mcDamage;  //What must be drawn again at the next paint, see AddDamage.
	CInt32Rect					mcCovered;  //While it is painted, where a canvas drawn straight onto the window's hides its background (CCanvas::IsDrawnInWindow).
	CDamageArea					mcPaintedDamage;  //What changed for the last paint, whether or not all of the window was drawn.
	bool						mbPartialRedraw;  //Paints draw only what was damaged, see SetPartialRedraw.
	bool						mbVerifyRedraw;  //Each partial paint is checked against drawing all of the window, see SetVerifyRedraw.
	size						muiRedrawMismatches;  //Partial paints that differed from drawing all of the window.
	CTimer						mcTimer;  //Show's: the time each tick is given.
	bool						mbPassing;  //A pass of the loop is running (RunPass).
	int64						miInputTick;  //When the input Input is giving came, GetDebugTickCount's milliseconds; -1 outside it.
	CNativeWindow*				mpcMoving;  //Whose frame the platform is dragging or sizing in a loop of its own, NULL if none's is.

public:
	void					Init(const char* szTitle, CNativeWindowFactory* pcFactory, Ptr<CWindowTick>	pTick, Ptr<CCanvasDraw> pDraw, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits);
	void					Init(const char* szTitle, CNativeWindowFactory* pcFactory, CNativeSoundFactory* pcSoundFactory, Ptr<CWindowTick>	pTick, Ptr<CCanvasDraw> pDraw, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits);
	void					Init(const char* szTitle, CNativeWindowFactory* pcFactory, Ptr<CWindowTick>	pTick, Ptr<CCanvasDraw> pDraw, CColourFormatHelper* pcFormat);
	void					Init(const char* szTitle, CNativeWindowFactory* pcFactory, CNativeSoundFactory* pcSoundFactory, Ptr<CWindowTick>	pTick, Ptr<CCanvasDraw> pDraw, CColourFormatHelper* pcFormat);
	void					Class(void) override;
	void					Free(void) override;

	bool						Show(void);
	bool						ShowModal(Ptr<CWindow> pOwner);
	bool						ShowOwned(Ptr<CWindow> pOwner, CInt32Rect* pcScreenRectangle);
	void						CloseOwned(void);
	bool						IsShowingOwned(CWindow* pcWindow);
	CComponentEvent<CWindow>*	GetOwnedShownEvent(void);
	CComponentEvent<CWindow>*	GetOwnedClosedEvent(void);
	void						RequestActivate(void);
	bool						IsShown(void) const;
	bool						IsModal(void) const;
	bool						IsHandlingInput(void) const;
	Ptr<CWindow>				GetOwner(void) const;
	size						NumOwned(void);
	CComponentEvent<CWindow>*	GetClosedEvent(void);
	void						ClaimInput(void);
	void						SetScreenRectangle(CInt32Rect* pcRectangle);
	void						GetScreenRectangle(CInt32Rect* pcDest);
	void						GetPointerScreenPosition(SInt32Vec2* psDest);
	bool						CloseOnePopup(Ptr<CComponent> pContent);
	bool						GetScreenArea(CInt32Rect* pcDest);
	bool						SetFullscreen(bool bFullscreen);
	bool						IsFullscreen(void) const;
	bool						IsHidden(void) const;
	bool						ToggleFullscreen(void);
	void						UpdateCursor(void);
	void						Raise(void);
	void						SetWindowSize(int32 iWidth, int32 iHeight);
	void						ResizeDialog(int32 iWidth, int32 iHeight);
	void						SetMinimumWindowSize(int32 iWidth, int32 iHeight);
	CNativeWindow*				GetNativeWindow(void) const;
	void						Paint(void);
	void						PaintNow(void);
	bool						BlinkCaret(int64 iNow);
	bool						GetPaintedCaret(CInt32Rect* pcDest);
	void						Invalidate(void) override;
	void						InvalidateLayout(void) override;
	bool						IsLayoutDirty(void) const;
	void						AddDamage(CInt32Rect* pcArea);
	void						RequestPaint(void);
	bool						IsPaintRequested(void) const;
	CDamageArea*				GetPaintedDamage(void);
	void						SetCovered(CInt32Rect* pcArea);
	bool						IsCovered(CInt32Rect* pcArea);
	static void					SetDefaultRedraw(bool bPartialRedraw, bool bVerifyRedraw);
	static size					GetTotalRedrawMismatches(void);
	void						SetPartialRedraw(bool bPartialRedraw);
	bool						IsPartialRedraw(void) const;
	void						SetVerifyRedraw(bool bVerifyRedraw);
	bool						IsVerifyRedraw(void) const;
	void						SetRedrawLike(Ptr<CWindow> pWindow);
	size						GetRedrawMismatches(void) const;
	void						RequestTick(uint32 uiMilliseconds);
	void						SetContinuous(bool bContinuous);
	bool						IsContinuous(void) const;
	void						SetMaxFramesPerSecond(uint32 uiFramesPerSecond);
	void						SetCheckLayoutCache(bool bCheckLayoutCache);
	void						Tick(int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds);
	void						Stop(void);
	//noinspection UnusedLibraryFunction: SiberCity's window calls it.
	void						TakeOffScreen(void);
	void						MoveLoopStarted(CNativeWindow* pcMoving);
	void						MoveLoopPass(void);
	void						MoveLoopEnded(void);
	bool						IsMoveLoopRunning(void);
	int64						GetInputTime(void);
	template<class M, class O>
	void					SetCloseApprover(O* pcObject, bool(M::*fApprove)(void));
	template<class M, class O>
	void					Post(O* pcObject, void(M::*fFunction)(void));
	template<class M, class O>
	void					PostAfter(uint32 uiMilliseconds, O* pcObject, void(M::*fFunction)(void));
	void					PostCallAfter(SMemberCall* psCall, uint32 uiMilliseconds);
	void					CancelPosted(void* pvObject);
	void					RunPosted(void);
	void					RunPostedAt(int64 iNow);
	size					NumPosted(void) const;
	void					ClearCloseApprover(void);
	bool					ApproveClose(void);
	void					Layout(void);
	void					LayoutAgain(void);

	//Input in window client space.  Native windows call these.
	void						PointerMoved(int x, int y);
	void						PointerLeft(void);
	void						Input(SWindowInputEvent* psWindowEvent, CComponentInput* pcComponentInput);
	bool						RepeatInput(SComponentInputEvent* psEvent, CComponentInput* pcComponentInput, CComponent* pcComponent);
	void						InputCommand(EComponentInputCommand eCommand, bool bInsert);
	bool						InputKeys(const char* szKeys);
	void						InputPrintable(char c, bool bInsert);
	void						Activate(void);
	CComponentEvent<CWindow>*	GetActivationEvent(void);
	void						Deactivate(void);
	void						PlatformDeactivated(void);
	void						SetKeepsActive(bool bKeepsActive);

	void					SetComponentInput(CComponentInput* pcComponentInput);
	void					SetTextMenu(Ptr<CWindowTheme> pTheme);
	bool					HasTextMenu(void) const;
	Ptr<CMenuContainer>		GetTextMenu(void);
	void					PopupClosed(Ptr<CComponent> pContent) override;
	void					HoldUnplaced(CComponent* pcComponent);
	void					HoldTheme(Ptr<CWindowTheme> pTheme);
	void					Placed(Ptr<CComponent> pComponent);
	void					ReleaseUnplaced(void);
	size					NumUnplaced(void);
	bool					IsUnplaced(Ptr<CComponent> pComponent);
	CComponentInput*		GetComponentInput(void) const;
	void					SetCommands(Ptr<CCommandSet> pCommands);
	Ptr<CCommandSet>		GetCommands(void) const;
	void					ReleaseHeldCommands(void);
	void					SetToolTips(Ptr<CToolTips> pToolTips);
	Ptr<CToolTips>			GetToolTips(void) const;
	bool					ShowToolTip(int64 iNow);

	const char*				GetWindowTitle(void) const;
	void					SetWindowTitle(const char* szTitle);
	Ptr<CCanvas>			GetCanvas(void) const;
	CCanvas*				GetPaintCanvas(void);  //The same, for what paints: the window holds it.
	Ptr<CFocus>				GetFocus(void);
	Ptr<CSoundMixer>		GetSoundMixer(void) const;
	Ptr<CClipboard>			GetClipboard(void) const;

	void					SetDefaultButton(Ptr<CButton> pButton);
	Ptr<CButton>			GetDefaultButton(void) const;
	void					SetCancelButton(Ptr<CButton> pButton);
	Ptr<CButton>			GetCancelButton(void) const;

	Ptr<CPopup>				OpenPopup(Ptr<CComponent> pContent, SInt32Vec2 sPosition, Ptr<CComponent> pOwner);
	bool					ClosePopup(Ptr<CComponent> pContent);
	void					CloseAllPopups(void);
	void					ClosePopupsOutside(Ptr<CComponent> pComponent);
	bool					CloseClosablePopups(void);
	bool					CloseEscapedPopups(Ptr<CComponent> pFocussed);
	Ptr<CPopup>				GetPopup(Ptr<CComponent> pContent);
	bool					IsPopupOpen(Ptr<CComponent> pContent);
	size					NumPopups(void);
	Ptr<CPopup>				GetOpenPopup(size uiIndex);

	bool					SetContainer(Ptr<CContainer> pContainer);
	Ptr<CContainer>			GetContainer(void);
	bool					ClearContainer(void);

	CNativeWindowFactory*	GetFactory(void) const;

	EColourOrder			GetColourOrder(void);
	void					GetColourFormat(CColourFormatHelper* pcDest);

protected:
	bool					FindPopup(Ptr<CComponent> pContent, size* puiIndex);
	void					LayoutIfChanged(void);
	void					CheckLayoutCache(void);
	void					DismissToolTip(void);
	int64					GetWaitMilliseconds(void);
	bool					IsFrameDue(void) const;
	void					PaintOwned(bool bContinuous);
	void					RunPass(bool bContinuous);
	CWindow*				GetLoopWindow(void);
	void					PaintCaret(void);
	bool					CanPaintPartially(void);
	void					Composite(void);
	void					VerifyRedraw(void);
	bool					FindRedrawDifference(Ptr<CImage> pPartial, lsize* puiPixels, CInt32Rect* pcDiffers);
	void					PresentDamage(void);
	void					DrawCaret(bool bOn);
	void					CreateOwned(void);
	void					SetOwnedEnabled(bool bEnabled);
	bool					IsInputBelow(void);
	bool					IsTickBelow(void);
	bool					IsBelow(bool (CWindow::*fIs)(void) const);
	bool					IsInTick(void) const;
};




//////////////////////////////////////////////////////////////////////////
//
// The platform's close button (or Alt+F4) only closes the window if
// fApprove answers true, so an application can ask to save its changes
// first.  The object isn't held; it calls ClearCloseApprover before it
// goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CWindow::SetCloseApprover(O* pcObject, bool(M::*fApprove)(void))
{
	msCloseApprover.Init(pcObject, fApprove);
}


//////////////////////////////////////////////////////////////////////////
//
// fFunction is called at the next tick, from the window's loop rather
// than the input (a key, a menu click) that posts it: what can't be done
// from an input action, like showing a dialog (see ShowModal), can be
// done from it.  A call posted again before it's made is made once.  The
// object isn't held; it calls CancelPosted before it goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CWindow::Post(O* pcObject, void(M::*fFunction)(void))
{
	SMemberCall	sCall;
	size		i;

	sCall.Init(pcObject, fFunction);
	for (i = 0; i < masPosted.NumElements(); i++)
	{
		if (masPosted.Get(i)->Equals(&sCall))
		{
			return;
		}
	}
	memcpy(masPosted.Add(), &sCall, sizeof(SMemberCall));
	RequestTick(0);
}


//////////////////////////////////////////////////////////////////////////
//
// fFunction is called at the first tick at least uiMilliseconds from now,
// as Post's are: the window waits no longer than that for its next tick,
// so nothing else need happen.  What animates for a while without input,
// a fade say, posts each step after the last and stops posting when it's
// done, so the window waits for input again.  A call posted again before
// it's made is made once, at the earlier time.  The object isn't held; it
// calls CancelPosted before it goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CWindow::PostAfter(uint32 uiMilliseconds, O* pcObject, void(M::*fFunction)(void))
{
	SMemberCall	sCall;

	sCall.Init(pcObject, fFunction);
	PostCallAfter(&sCall, uiMilliseconds);
}


#endif // __WINDOW_H__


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
#include "BaseLib/Timer.h"
#include "BaseLib/DebugOutput.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PixelDifference.h"
#include "NativeWindowFactory.h"
#include "WindowTick.h"
#include "ComponentInput.h"
#include "Button.h"
#include "NativeSoundFactory.h"
#include "ToolTips.h"
#include "ContextMenu.h"
#include "MenuContainer.h"
#include "MenuItem.h"
#include "WindowTheme.h"
#include "InputTimes.h"
#include "Window.h"


//What windows are made with, see CWindow::SetDefaultRedraw.
static bool	gbDefaultPartialRedraw = false;
static bool	gbDefaultVerifyRedraw = false;
static size	guiTotalRedrawMismatches = 0;


//VerifyRedraw reads all of the window drawn again in this many strips, one at a time.
#define WINDOW_VERIFY_STRIPS		8


//Debug builds lay out every paint and log components that moved without their layout being invalidated, unless a
//window is told not to (see SetCheckLayoutCache).
#ifdef _DEBUG
#define WINDOW_CHECK_LAYOUT_CACHE	true
#else
#define WINDOW_CHECK_LAYOUT_CACHE	false
#endif // _DEBUG


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Init(const char* szTitle, CNativeWindowFactory* pcFactory, Ptr<CWindowTick> pTick, Ptr<CCanvasDraw> pDraw, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits)
{
	Init(szTitle, pcFactory, NULL, pTick, pDraw, eFormat, eOrder, eColourBits, eAlphaBits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Init(const char* szTitle, CNativeWindowFactory* pcFactory, CNativeSoundFactory* pcSoundFactory, Ptr<CWindowTick> pTick, Ptr<CCanvasDraw> pDraw, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits)
{
	CColourFormatHelper	cFormat;

	cFormat.Init(eFormat, eOrder, eColourBits, eAlphaBits);
	Init(szTitle, pcFactory, pcSoundFactory, pTick, pDraw, &cFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// Like another window's, a dialog's say: see GetColourFormat.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Init(const char* szTitle, CNativeWindowFactory* pcFactory, Ptr<CWindowTick> pTick, Ptr<CCanvasDraw> pDraw, CColourFormatHelper* pcFormat)
{
	Init(szTitle, pcFactory, NULL, pTick, pDraw, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A window given a sound factory has a sound mixer, at the default
// sample rate, that mixes on its own thread while the window is shown.
// The canvas the window is drawn on is in pcFormat.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Init(const char* szTitle, CNativeWindowFactory* pcFactory, CNativeSoundFactory* pcSoundFactory, Ptr<CWindowTick> pTick, Ptr<CCanvasDraw> pDraw, CColourFormatHelper* pcFormat)
{
	PreInit();

	mszWindowTitle.Init(szTitle);
	mcDamage.Init();
	mcPaintedDamage.Init();
	mcCovered.Init(0, 0, 0, 0);
	mbPartialRedraw = gbDefaultPartialRedraw;
	mbVerifyRedraw = gbDefaultVerifyRedraw;
	muiRedrawMismatches = 0;

	mpFactory = pcFactory;
	mpcNativeWindow = pcFactory->CreateNativeWindow(this);
	CComponent::Init(this);

	mpWindowTick = pTick;
	OTMallocHeld<CCanvas>(mpCanvas, this, pDraw, pcFormat);
	AddComponent(mpCanvas);
	mbTicking = false;
	mbModal = false;
	miInputDepth = 0;
	miTickDepth = 0;
	mbKeepsActive = false;
	mpcComponentInput = NULL;
	mpCommands = NULL;
	mpToolTips = NULL;
	mpDefaultButton = NULL;
	mpCancelButton = NULL;
	mbLayoutAgain = false;
	mbLayingOut = false;
	maPopups.Init();
	if (pcSoundFactory)
	{
		OTMallocHeld<CSoundMixer>(mpSoundMixer, pcSoundFactory, (uint32)SOUND_MIXER_DEFAULT_SAMPLE_RATE);
	}
	else
	{
		mpSoundMixer = NULL;
	}

	mcFocus.Init(this);
	OTMallocHeld<CClipboard>(mpClipboard, this);
	mbContinuous = false;
	mbRedraw = true;
	mbLayoutDirty = true;
	mbCheckLayoutCache = WINDOW_CHECK_LAYOUT_CACHE;
	mpCaretBacking = NULL;
	msCloseApprover.Clear();
	mcCaret.Init();
	msCaretColour = 0;
	mbCaretPainted = false;
	mcActivated.Init();
	SetMaxFramesPerSecond(WINDOW_DEFAULT_FRAMES_PER_SECOND);
	miLastPaintTime = 0;
	miTickDelay = -1;
	mpOwner = NULL;
	maOwned.Init();
	maUnplaced.Init();
	maThemes.Init();
	masPosted.Init();
	masPostedLater.Init();
	muiPostedBatch = 0;
	mcTimer.Init();
	mbPassing = false;
	miInputTick = -1;
	mpcMoving = NULL;
	mcClosed.Init();
	mcOwnedShown.Init();
	mcOwnedClosed.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Free(void)
{
	if (mpTextMenu.IsNotNull())
	{
		mpTextMenu->RemoveActions();
	}
	mcOwnedClosed.Kill();
	mcOwnedShown.Kill();
	mcClosed.Kill();
	GetFactory()->DestroyNativeWindow(mpcNativeWindow);
	mpcNativeWindow = NULL;

	mszWindowTitle.Kill();
	mcActivated.Kill();
	masPostedLater.Kill();
	masPosted.Kill();

	CComponent::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Class(void)
{
	CComponent::Class();

	U_String(mszWindowTitle);

	U_Pointer(mpcNativeWindow);
	Nes(M_Pointer(mpFactory));
	M_Pointer(mpCanvas);
	M_Pointer(mpCaretBacking);
	M_Pointer(mpCommands);
	M_Pointer(mpToolTips);
	U_Unknown(SMemberCall, msCloseApprover);
	U_Data(CInt32Rect, mcCaret);
	U_UInt32(msCaretColour);
	U_Bool(mbCaretPainted);
	U_Bool(mbModal);
	U_Int32(miInputDepth);
	U_Int32(miTickDepth);
	U_Bool(mbKeepsActive);
	U_Data(CDamageArea, mcDamage);
	U_Data(CInt32Rect, mcCovered);
	U_Data(CDamageArea, mcPaintedDamage);
	U_Bool(mbPartialRedraw);
	U_Bool(mbVerifyRedraw);
	U_Size(muiRedrawMismatches);
	U_Data(CTimer, mcTimer);
	U_Bool(mbPassing);
	U_Int64(miInputTick);
	U_Pointer(mpcMoving);
	M_Pointer(mpWindowTick);
	U_Bool(mbTicking);
	M_Embedded(mcFocus);
	U_Pointer(mpcComponentInput);
	M_Pointer(mpDefaultButton);
	M_Pointer(mpCancelButton);
	U_Bool(mbLayoutAgain);
	U_Bool(mbLayingOut);
	M_Embedded(maPopups);
	M_Pointer(mpSoundMixer);
	M_Pointer(mpClipboard);
	U_Bool(mbContinuous);
	U_Bool(mbRedraw);
	U_Bool(mbLayoutDirty);
	U_Bool(mbCheckLayoutCache);
	U_Unknown(CComponentEvent<CWindow>, mcActivated);
	U_UInt32(muiFrameMilliseconds);
	U_Int64(miLastPaintTime);
	U_Int64(miTickDelay);
	M_Pointer(mpOwner);
	M_Pointer(mpTextMenu);
	M_Pointer(mpTextMenuTheme);
	M_Embedded(maOwned);
	M_Embedded(maUnplaced);
	M_Embedded(maThemes);
	U_Unknown(CArrayMemberCalls, masPosted);
	U_Unknown(CArrayWindowLaterCalls, masPostedLater);
	U_Size(muiPostedBatch);
	U_Unknown(CComponentEvent<CWindow>, mcClosed);
	U_Unknown(CComponentEvent<CWindow>, mcOwnedShown);
	U_Unknown(CComponentEvent<CWindow>, mcOwnedClosed);
}


//////////////////////////////////////////////////////////////////////////
//
// Each pass executes the native window's events, updates the input, paints
// the window if it has changed and then ticks it.  Between passes the
// window sleeps until it has events or something is due: a paint held
// back by the frame rate, a tick asked for with RequestTick or held chord
// inputs to let through.  The sound mixer, if there is one, mixes on its
// own thread from the first pass to the last, and the voices that have
// finished are taken out after each tick.  Input, the pointer, activation
// and resizing mark the window changed; anything else that changes what
// it shows calls Invalidate.  A continuous window, or one whose native
// window can't wait, never sleeps and paints every pass.  A window stopped
// from its tick presents what its last pass painted before Show returns.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::Show(void)
{
	bool	bCreated;
	bool	bResult;
	bool	bContinuous;
	bool	bFirst;
	int64	iWait;

	mcTimer.Init();
	bCreated = mpcNativeWindow->CreateNativeWindow();
	if (!bCreated)
	{
		return false;
	}

	bContinuous = mbContinuous || !mpcNativeWindow->CanWaitForEvents();
	bResult = true;
	mbTicking = true;
	CreateOwned();
	mbRedraw = true;
	miTickDelay = -1;
	miLastPaintTime = GetDebugTickCount() - muiFrameMilliseconds;
	bFirst = true;
	if (mpSoundMixer.IsNotNull())
	{
		mpSoundMixer->Start();
	}
	while (mbTicking)
	{
		//The first pass paints the window straight away.
		if (!bContinuous && !bFirst)
		{
			iWait = GetWaitMilliseconds();
			InputTimesRecord("wait", "start", iWait);
			mpcNativeWindow->WaitForEvents(iWait);
			InputTimesRecord("wait", "end", 0);
		}
		bFirst = false;
		bResult = mpcNativeWindow->ExecuteNativeWindow();
		mbTicking &= bResult;
		if (!mbTicking)
		{
			break;
		}

		RunPass(bContinuous);
	}
	if (bResult)
	{
		//Stopped from its tick, not closed: what the last pass painted is sent, so a device that drew it isn't left
		//with a frame it never submitted when the window goes.
		mpcNativeWindow->PresentPending();
	}
	if (mpSoundMixer.IsNotNull())
	{
		mpSoundMixer->Stop();
	}
	InputTimesFlush();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One pass of Show's loop after the native window's events: the input,
// the paint if one is due, the owned windows', the caret, the posted
// calls and the tick.  The posted calls wait while the platform drags
// or sizes a frame (see MoveLoopStarted).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RunPass(bool bContinuous)
{
	mbPassing = true;
	mcTimer.Update();
	if (mpcComponentInput)
	{
		mpcComponentInput->Update();
		mpcComponentInput->Repeat();
		ReleaseUnplaced();
	}
	if (bContinuous || (mbRedraw && IsFrameDue()))
	{
		Paint();
	}
	PaintOwned(bContinuous);
	BlinkCaret(GetDebugTickCount());
	mcFocus.RepeatDrag(GetDebugTickCount());
	ShowToolTip(GetDebugTickCount());
	miTickDelay = -1;
	if (mpcMoving == NULL)
	{
		RunPosted();
	}
	InputTimesRecord("tick", "start", 1);
	Tick(mcTimer.GetUpdateTimeInMillieconds(), mcTimer.GetTotalTimeInMillieconds());
	InputTimesRecord("tick", "end", 0);
	ReleaseUnplaced();
	mbPassing = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A component made for this window (CComponent::Init) is held by it until
// a parent takes it (Placed), so whatever builds it, in a local before
// adding it, builds it attached to the root when the window is.  NULL
// windows hold nothing.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::HoldUnplaced(CComponent* pcComponent)
{
	Ptr<CComponent>	pComponent;

	pComponent = pcComponent;
	maUnplaced.Add(pComponent);
}


//////////////////////////////////////////////////////////////////////////
//
// A theme the window's components are drawn with is held for as long as
// the window is: made first, held, then filled, so it is built attached,
// and it stays this near the root.  Held only by its components, its
// nearest way to the root would be whichever of them is nearest, and
// each move of that one would work out again the distances of all in it
// (its fonts and glyphs, a thousand objects).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::HoldTheme(Ptr<CWindowTheme> pTheme)
{
	if (pTheme.IsNotNull() && !maThemes.Contains(pTheme))
	{
		maThemes.Add(pTheme);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent's parent holds it now: called after, so it is never held by
// nothing.  One placed before, and moved, isn't held here.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Placed(Ptr<CComponent> pComponent)
{
	if ((maUnplaced.NumElements() > 0) && maUnplaced.Contains(pComponent))
	{
		maUnplaced.Remove(pComponent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lets go of the components still unplaced, at the end of each pass's
// tick and after its input (the user's answer to the plan's Q2), and the
// tool windows' it runs: one neither placed nor kept in a field by then
// is freed, as its stack pointer going would have freed it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ReleaseUnplaced(void)
{
	size			i;
	Ptr<CWindow>	pOwned;

	if (maUnplaced.NumElements() > 0)
	{
		maUnplaced.RemoveAll();
	}
	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		pOwned->ReleaseUnplaced();
	}
}


size CWindow::NumUnplaced(void) { return maUnplaced.NumElements(); }
bool CWindow::IsUnplaced(Ptr<CComponent> pComponent) { return maUnplaced.Contains(pComponent); }


//////////////////////////////////////////////////////////////////////////
//
// The window whose Show runs this one's events: a tool window's is the
// window it floats over (or that one's); a main window and a dialog
// run their own.
//
//////////////////////////////////////////////////////////////////////////
CWindow* CWindow::GetLoopWindow(void)
{
	CWindow*	pcLoop;

	pcLoop = this;
	while (pcLoop->mpOwner.IsNotNull())
	{
		pcLoop = &pcLoop->mpOwner;
	}
	return pcLoop;
}


//////////////////////////////////////////////////////////////////////////
//
// The platform is dragging or sizing pcMoving's frame, this window's or
// a tool window's over it, in a loop of its own (Windows' move loop)
// that Show's loop waits under until it ends (MoveLoopEnded).  The
// native window calls MoveLoopPass from inside it, on a timer, so the
// window is ticked and painted as its frame moves.  Posted calls wait
// for the end: a dialog shown under the platform's loop would run its
// own inside it.  A dialog shown from a tick ends the drag instead (see
// ShowModal).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::MoveLoopStarted(CNativeWindow* pcMoving)
{
	GetLoopWindow()->mpcMoving = pcMoving;
}


//////////////////////////////////////////////////////////////////////////
//
// A pass of Show's loop from inside the platform's, while it runs.  Not
// while a pass is already running: the platform's loop started from a
// tick's events (PaintNow say) comes back to it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::MoveLoopPass(void)
{
	CWindow*	pcLoop;

	pcLoop = GetLoopWindow();
	if (pcLoop->mbTicking && !pcLoop->mbPassing && pcLoop->mpcMoving)
	{
		pcLoop->RunPass(pcLoop->mbContinuous || !pcLoop->mpcNativeWindow->CanWaitForEvents());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The posted calls held back are made at the next pass of Show's loop.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::MoveLoopEnded(void)
{
	GetLoopWindow()->mpcMoving = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsMoveLoopRunning(void)
{
	return GetLoopWindow()->mpcMoving != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// When the input being given came, GetDebugTickCount's milliseconds, for
// what is judged by time, as double clicks are: a press read late, after
// a long paint, still counts from when it was made.  Now outside input.
//
//////////////////////////////////////////////////////////////////////////
int64 CWindow::GetInputTime(void)
{
	return (miInputTick >= 0) ? miInputTick : GetDebugTickCount();
}


//////////////////////////////////////////////////////////////////////////
//
// The shorter of two waits, either of which can be -1 for forever.
//
//////////////////////////////////////////////////////////////////////////
static int64 ShorterWait(int64 iWait, int64 iOther)
{
	if (iOther < 0)
	{
		return iWait;
	}
	if ((iWait < 0) || (iOther < iWait))
	{
		return iOther;
	}
	return iWait;
}


//////////////////////////////////////////////////////////////////////////
//
// How long the window can sleep before something is due, -1 if nothing
// is.
//
//////////////////////////////////////////////////////////////////////////
int64 CWindow::GetWaitMilliseconds(void)
{
	int64			iWait;
	int64			iFrameWait;
	uint32			uiDelay;
	size			i;
	Ptr<CWindow>	pOwned;

	iWait = -1;
	if (mbRedraw)
	{
		iFrameWait = miLastPaintTime + muiFrameMilliseconds - GetDebugTickCount();
		iWait = (iFrameWait > 0) ? iFrameWait : 0;
	}
	iWait = ShorterWait(iWait, miTickDelay);
	iWait = ShorterWait(iWait, mcFocus.GetCaretBlinkWait(GetDebugTickCount()));
	iWait = ShorterWait(iWait, mcFocus.GetDragRepeatWait(GetDebugTickCount()));
	if (mpToolTips.IsNotNull())
	{
		iWait = ShorterWait(iWait, mpToolTips->GetWait(GetDebugTickCount()));
	}
	if (mpcComponentInput && mpcComponentInput->GetEvictionDelay(&uiDelay))
	{
		iWait = ShorterWait(iWait, uiDelay);
	}
	if (mpcComponentInput)
	{
		iWait = ShorterWait(iWait, mpcComponentInput->GetRepeatWait());
	}
	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		if (pOwned->mbRedraw)
		{
			iFrameWait = pOwned->miLastPaintTime + pOwned->muiFrameMilliseconds - GetDebugTickCount();
			iWait = ShorterWait(iWait, (iFrameWait > 0) ? iFrameWait : 0);
		}
		iWait = ShorterWait(iWait, pOwned->mcFocus.GetCaretBlinkWait(GetDebugTickCount()));
		iWait = ShorterWait(iWait, pOwned->mcFocus.GetDragRepeatWait(GetDebugTickCount()));
	}
	return iWait;
}


//////////////////////////////////////////////////////////////////////////
//
// A changed window is painted no more often than its frame rate.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsFrameDue(void) const
{
	return (GetDebugTickCount() - miLastPaintTime) >= muiFrameMilliseconds;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this paint can draw only what was damaged: the window redraws
// partially, its canvas still fits it (it wasn't resized or shown for
// the first time) and its background is one colour that can be drawn in
// any part of it.  Without a background nothing would clear a damaged
// part before what is over it is drawn there again.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::CanPaintPartially(void)
{
	ARGB32				sColour;
	Ptr<CCanvasDraw>	pDraw;

	if (!mbPartialRedraw || (mpCanvas->GetNativeCanvas() == NULL) || mpCanvas->HasNativeChanged())
	{
		return false;
	}
	pDraw = mpCanvas->GetCanvasDraw();
	return pDraw.IsNotNull() && pDraw->GetSolidColour(&sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the damaged parts of the window, each in turn with nothing drawn
// outside it: its background and, in order, everything over it.
// Canvases that didn't change copy what they last drew.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Composite(void)
{
	size	i;

	mpcNativeWindow->PrepareToDraw();
	if (mcDamage.IsAll())
	{
		mpCanvas->ClearPaintClip();
		Draw();
		return;
	}

	for (i = 0; i < mcDamage.NumRectangles(); i++)
	{
		mpCanvas->SetPaintClip(mcDamage.GetRectangle(i));
		Draw();
	}
	mpCanvas->ClearPaintClip();
}


//////////////////////////////////////////////////////////////////////////
//
// The canvases a partial paint left wrong under pcArea.
//
//////////////////////////////////////////////////////////////////////////
static void AppendDrawnAt(Ptr<CComponent> pComponent, CInt32Rect* pcArea, CChars* psz)
{
	CInt32Rect	cDrawn;
	size		i;

	pComponent->GetDrawnArea(&cDrawn);
	if (cDrawn.Intersect(pcArea))
	{
		psz->Append(" ");
		psz->Append(pComponent->ClassName());
	}
	for (i = 0; i < pComponent->NumComponents(); i++)
	{
		AppendDrawnAt(pComponent->GetComponent(i), pcArea, psz);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of the canvas differ from pPartial, and the rectangle
// that has them.  The canvas is read a strip at a time: a second copy of
// all of it is 225KB on the HCP65, which a program that is loading
// something may not have.  False if the canvas can't be read or isn't
// pPartial's size.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::FindRedrawDifference(Ptr<CImage> pPartial, lsize* puiPixels, CInt32Rect* pcDiffers)
{
	Ptr<CImage>	pStrip;
	CInt32Rect	cStrip;
	CInt32Rect	cDiffers;
	uint8*		puiPartial;
	lsize		uiRowBytes;
	lsize		uiPixels;
	size		uiPixelBytes;
	int32		iWidth;
	int32		iHeight;
	int32		iRows;
	int32		y;

	iWidth = (int32)pPartial->GetWidth();
	iHeight = (int32)pPartial->GetHeight();
	uiPixelBytes = (size)(pPartial->GetByteSize() / ((lsize)iWidth * (lsize)iHeight));
	uiRowBytes = (lsize)iWidth * uiPixelBytes;
	puiPartial = (uint8*)pPartial->GetData();
	iRows = (iHeight + WINDOW_VERIFY_STRIPS - 1) / WINDOW_VERIFY_STRIPS;

	*puiPixels = 0;
	pcDiffers->Init(iWidth, iHeight, 0, 0);
	for (y = 0; y < iHeight; y += iRows)
	{
		if (iRows > iHeight - y)
		{
			iRows = iHeight - y;
		}
		cStrip.Init(0, y, iWidth, y + iRows);
		pStrip = NULL;  //Freed before the next is made.
		pStrip = mpCanvas->ReadPixels(&cStrip);
		if (pStrip.IsNull() || ((int32)pStrip->GetWidth() != iWidth) || ((int32)pStrip->GetHeight() != iRows))
		{
			return false;
		}
		uiPixels = FindPixelDifference(&puiPartial[(lsize)y * uiRowBytes], uiRowBytes, (uint8*)pStrip->GetData(), uiRowBytes, uiPixelBytes, iWidth, iRows, &cDiffers);
		if (uiPixels > 0)
		{
			*puiPixels += uiPixels;
			pcDiffers->GrowToContain(cDiffers.GetLeft(), y + cDiffers.GetTop());
			pcDiffers->GrowToContain(cDiffers.GetRight() - 1, y + cDiffers.GetBottom() - 1);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Draws all of the window again over what the partial paint drew and
// logs where they differ: a canvas that changed without being
// invalidated, or something that moved without its area being damaged.
// The window is then all of it drawn, so it shows correctly, and all of
// it is shown if they differed.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::VerifyRedraw(void)
{
	Ptr<CImage>	pPartial;
	CInt32Rect	cDiffers;
	lsize		uiPixels;
	CChars		sz;
	CDamageArea	cPartial;

	pPartial = mpCanvas->ReadPixels();
	if (pPartial.IsNull())
	{
		return;
	}

	cPartial = mcDamage;
	ContentChanged();
	mcDamage.AddAll();
	Composite();

	if (!FindRedrawDifference(pPartial, &uiPixels, &cDiffers))
	{
		return;
	}
	pPartial = NULL;

	if (uiPixels > 0)
	{
		muiRedrawMismatches++;
		guiTotalRedrawMismatches++;
		sz.Init(" A partial paint of [");
		sz.Append(mszWindowTitle.Text());
		sz.Append("] differs from drawing all of it in ");
		AppendPixelDifference(&sz, uiPixels, &cDiffers);
		sz.Append(", drawn by:");
		AppendDrawnAt(mpCanvas, &cDiffers, &sz);
		gcLogger.Error2(__METHOD__, sz.Text(), NULL);
		sz.Kill();
	}
	else
	{
		//They match, so only what the partial paint drew need be shown.
		mcDamage = cPartial;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shows what this paint drew: all of the window, or its damaged parts and
// the caret drawn over them.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PresentDamage(void)
{
	CDamageArea	cShown;

	cShown = mcDamage;
	if (mbCaretPainted)
	{
		cShown.Add(&mcCaret);
	}
	mpcNativeWindow->SignalPresentDamage(&cShown);
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas says, as a paint is prepared, that it will write every pixel
// of pcArea (in the window's space, right and bottom exclusive).  The
// largest one is kept.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetCovered(CInt32Rect* pcArea)
{
	if ((lsize)pcArea->GetWidth() * pcArea->GetHeight() > (lsize)mcCovered.GetWidth() * mcCovered.GetHeight())
	{
		mcCovered.Init(pcArea);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the paint covers all of pcArea, so that the window's background
// needn't be drawn there.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsCovered(CInt32Rect* pcArea)
{
	return (mcCovered.GetWidth() > 0) && (mcCovered.GetHeight() > 0) &&
		   (pcArea->GetLeft() >= mcCovered.GetLeft()) && (pcArea->GetTop() >= mcCovered.GetTop()) &&
		   (pcArea->GetRight() <= mcCovered.GetRight()) && (pcArea->GetBottom() <= mcCovered.GetBottom());
}


//////////////////////////////////////////////////////////////////////////
//
// Paints draw only what changed: components that were invalidated, moved,
// appeared or went, and what is over and under them.  Everything else
// keeps what it last drew.  Off, every paint draws all of the window.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetPartialRedraw(bool bPartialRedraw)
{
	mbPartialRedraw = bPartialRedraw;
	Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether windows made from now on redraw partially and verify their
// partial paints, as SetPartialRedraw and SetVerifyRedraw; so a test
// suite can run with every window redrawing partially.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetDefaultRedraw(bool bPartialRedraw, bool bVerifyRedraw)
{
	gbDefaultPartialRedraw = bPartialRedraw;
	gbDefaultVerifyRedraw = bVerifyRedraw;
}


//////////////////////////////////////////////////////////////////////////
//
// Partial paints of every window that differed from drawing all of it.
//
//////////////////////////////////////////////////////////////////////////
size CWindow::GetTotalRedrawMismatches(void)
{
	return guiTotalRedrawMismatches;
}


//////////////////////////////////////////////////////////////////////////
//
// Each partial paint also draws all of the window and logs where the two
// differ, finding what changed without being invalidated.  Slow; for
// tests and while making a window redraw partially.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetVerifyRedraw(bool bVerifyRedraw)
{
	mbVerifyRedraw = bVerifyRedraw;
}


//////////////////////////////////////////////////////////////////////////
//
// Redraws partially, and verifies, as pWindow does: a dialog or tool
// window as the window it belongs to.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetRedrawLike(Ptr<CWindow> pWindow)
{
	SetPartialRedraw(pWindow->mbPartialRedraw);
	SetVerifyRedraw(pWindow->mbVerifyRedraw);
	SetCheckLayoutCache(pWindow->mbCheckLayoutCache);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsPartialRedraw(void) const { return mbPartialRedraw; }
bool CWindow::IsVerifyRedraw(void) const { return mbVerifyRedraw; }
size CWindow::GetRedrawMismatches(void) const { return muiRedrawMismatches; }


//////////////////////////////////////////////////////////////////////////
//
// All of the window is drawn again, as soon as its frame rate allows.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Invalidate(void)
{
	ContentChanged();
	mcDamage.AddAll();
	mbRedraw = true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcArea of the window, in client space, must be drawn again at the next
// paint.  An empty area adds nothing.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::AddDamage(CInt32Rect* pcArea)
{
	mcDamage.Add(pcArea);
}


//////////////////////////////////////////////////////////////////////////
//
// The window is painted soon, drawing what has been damaged.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RequestPaint(void)
{
	mbRedraw = true;
}


bool CWindow::IsPaintRequested(void) const { return mbRedraw; }


//////////////////////////////////////////////////////////////////////////
//
// What had changed when the window was last painted: what components
// were invalidated, moved, appeared or went.  For tests.
//
//////////////////////////////////////////////////////////////////////////
CDamageArea* CWindow::GetPaintedDamage(void)
{
	return &mcPaintedDamage;
}


//////////////////////////////////////////////////////////////////////////
//
// The window will be laid out and painted again.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::InvalidateLayout(void)
{
	mbLayoutDirty = true;
	mbRedraw = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The window will be laid out again before it is next painted.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsLayoutDirty(void) const
{
	return mbLayoutDirty;
}


//////////////////////////////////////////////////////////////////////////
//
// Ticks the window again within uiMilliseconds even if nothing else
// happens; a running simulation asks every tick.  Only the next tick is
// promised, so ask again each tick to keep ticking.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RequestTick(uint32 uiMilliseconds)
{
	miTickDelay = ShorterWait(miTickDelay, uiMilliseconds);
}


//////////////////////////////////////////////////////////////////////////
//
// A continuous window doesn't wait for events: it is ticked and painted
// as fast as it can be, as a game or an emulator is.  Windows aren't
// continuous unless set.  Takes effect when the window is next shown.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetContinuous(bool bContinuous)
{
	mbContinuous = bContinuous;
}


//////////////////////////////////////////////////////////////////////////
//
// 0 doesn't hold paints back at all.  Continuous windows paint every
// pass whatever this is.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetMaxFramesPerSecond(uint32 uiFramesPerSecond)
{
	muiFrameMilliseconds = (uiFramesPerSecond == 0) ? 0 : (1000 + uiFramesPerSecond - 1) / uiFramesPerSecond;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsContinuous(void) const { return mbContinuous; }


//////////////////////////////////////////////////////////////////////////
//
// On in Debug builds.  A test counting layouts turns it off: the check
// lays the window out on every paint.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetCheckLayoutCache(bool bCheckLayoutCache)
{
	mbCheckLayoutCache = bCheckLayoutCache;
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the window as a dialog over pOwner and returns once it stops.  A
// floating tool window can be the owner: the window it floats over and
// every tool window over that are disabled too.
// While it is shown the owner can't be used: it gets no keys or pointer
// and isn't ticked, though it is still drawn.  The owner's component
// input, if it has one, comes to the dialog until it closes.  The dialog
// comes off the screen when it stops but it can be shown again.
//
// Call it from a call posted to the owner (Post), not from an input
// listener, as reading the input while it is being read isn't
// supported, nor from a tick, as ticks go on while the platform drags
// the frame (MoveLoopStarted) and the platform's loop can't run a
// dialog's under it.  Called while the owner, a window it floats over or
// one of their tool windows is handling input (see IsHandlingInput) or
// ticking (not a script's tick, CWindowTick::IsScript), it says so in
// the log, and shows the dialog all the same; a drag going on is ended
// first.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ShowModal(Ptr<CWindow> pOwner)
{
	CComponentInput*	pcComponentInput;
	CNativeWindow*		pcOwnerNative;
	bool				bResult;
	Ptr<CWindow>		pRoot;

	//A dialog over a floating tool window disables the main window it floats over and all its tool windows.
	pRoot = pOwner;
	while (pRoot->mpOwner.IsNotNull())
	{
		pRoot = pRoot->mpOwner;
	}
	if (pOwner->IsInputBelow() || pRoot->IsInputBelow())
	{
		gcLogger.Error2(__METHOD__, " The dialog [", GetWindowTitle(), "] was shown from input to [", pOwner->GetWindowTitle(), "]: post it (CWindow::Post).", NULL);
	}
	else if (pOwner->IsTickBelow() || pRoot->IsTickBelow())
	{
		gcLogger.Error2(__METHOD__, " The dialog [", GetWindowTitle(), "] was shown from a tick of [", pOwner->GetWindowTitle(), "]: post it (CWindow::Post).", NULL);
	}
	//The platform's loop dragging a frame can't run a dialog's under it (MoveLoopStarted): the drag ends.
	if (pRoot->mpcMoving)
	{
		pRoot->mpcMoving->CancelMove();
	}
	pOwner->CloseAllPopups();
	pOwner->Deactivate();
	mbKeepsActive = pOwner->mbKeepsActive;
	mpClipboard->ShareHistory(pOwner->GetClipboard());
	if (pOwner->mpTextMenuTheme.IsNotNull() && mpTextMenu.IsNull())
	{
		SetTextMenu(pOwner->mpTextMenuTheme);
	}
	pcOwnerNative = pOwner->GetNativeWindow();
	pRoot->GetNativeWindow()->SetEnabled(false);
	pRoot->SetOwnedEnabled(false);

	pcComponentInput = pOwner->GetComponentInput();
	if (pcComponentInput)
	{
		pcComponentInput->ReleaseAll();
		pcComponentInput->SetWindow(this);
		SetComponentInput(pcComponentInput);
	}

	//The dialog is the active window, the native window may say so again.
	mpcNativeWindow->SetOwner(pcOwnerNative);
	Activate();
	mbModal = true;
	bResult = Show();
	mbModal = false;
	mcFocus.Deactivate();

	//The owner is enabled before the dialog goes so that the owner is the window activated.
	pRoot->GetNativeWindow()->SetEnabled(true);
	pRoot->SetOwnedEnabled(true);
	mpcNativeWindow->DestroyNativeWindow();
	mpcNativeWindow->SetOwner(NULL);

	if (pcComponentInput)
	{
		pcComponentInput->ReleaseAll();
		pcComponentInput->SetWindow(&pOwner);
		SetComponentInput(NULL);
	}

	pOwner->Activate();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The size of the window's client area when it is shown.  Without one
// the native window chooses.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetWindowSize(int32 iWidth, int32 iHeight)
{
	mpcNativeWindow->SetRequestedSize(iWidth, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// A shown dialog made iWidth by iHeight, centred where it was and kept on
// the screen (CNativeWindow::ResizeDialog), and laid out again; before it
// is shown, the size it will be shown at.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ResizeDialog(int32 iWidth, int32 iHeight)
{
	mpcNativeWindow->ResizeDialog(iWidth, iHeight);
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog with a minimum size can be resized, no smaller than it (-1, -1
// for one that can't be).  See CNativeWindow::SetMinimumSize.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetMinimumWindowSize(int32 iWidth, int32 iHeight)
{
	mpcNativeWindow->SetMinimumSize(iWidth, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Paints and shows it straight away, for work that runs a long time
// without coming back to the window's loop (an import showing how it's
// going, say).  Input waits in the meantime; the loop handles it after.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PaintNow(void)
{
	Paint();
	mpcNativeWindow->PresentPending();
}


//////////////////////////////////////////////////////////////////////////
//
// The frame rate is from the start of one paint to the start of the next,
// so a window animating at it isn't slowed by how long each paint takes.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Paint(void)
{
	int64	iStart;

	InputTimesRecord("paint", mszWindowTitle.Text(), 1);
	iStart = GetDebugTickCount();
	LayoutIfChanged();

	//Where each component draws this paint, and so what moved, appeared or went since the last one.
	mcCovered.Init(0, 0, 0, 0);
	PrepareDraw(true, false, NULL);
	mcPaintedDamage = mcDamage;

	//The caret was drawn into the window: what it covered is drawn again.
	if (mbCaretPainted)
	{
		AddDamage(&mcCaret);
	}

	if (!CanPaintPartially())
	{
		ContentChanged();
		mcDamage.AddAll();
	}
	if (!mcDamage.IsEmpty())
	{
		Composite();
		if (mbVerifyRedraw && !mcDamage.IsAll())
		{
			VerifyRedraw();
		}
	}

	PaintCaret();
	PresentDamage();
	mcDamage.Clear();
	mcCovered.Init(0, 0, 0, 0);

	//Anything changed while painting was painted.
	mbRedraw = false;
	miLastPaintTime = iStart;
	InputTimesRecord("paint", mszWindowTitle.Text(), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Lays the window out in its client area whether it has changed or not.
// Paint only lays it out when its size has changed or its layout was
// invalidated.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Layout(void)
{
	CInt32Rect	cRect;
	uint		iPass;

	mpcNativeWindow->GetRectangle(&cRect);
	SetActualSize(cRect.GetWidth(), cRect.GetHeight());
	SetPosition(0, 0);  //The position of the Window within itself.

	//Some components only know their required size once they have been given a width, a word wrapped text area needs
	//more lines when it is narrower.  They ask for the components to be laid out again with their new size.  The
	//passes are limited in case components keep changing each other's sizes.
	mbLayingOut = true;
	for (iPass = 0; iPass < 3; iPass++)
	{
		mbLayoutAgain = false;
		CComponent::Layout(GetPosition(), GetActualSize());
		if (!mbLayoutAgain)
		{
			break;
		}
	}
	mbLayingOut = false;
	mbLayoutAgain = false;

	//Components invalidating their layout while they were laid out were laid out.
	mbLayoutDirty = false;

	//Components may have moved under the pointer.
	mcFocus.Refresh();
}


//////////////////////////////////////////////////////////////////////////
//
// The layout is kept from the last paint unless the client area has
// changed size or the layout was invalidated.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::LayoutIfChanged(void)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;

	mpcNativeWindow->GetRectangle(&cRect);
	sSize = GetActualSize();
	if (mbLayoutDirty || (cRect.GetWidth() != sSize.x) || (cRect.GetHeight() != sSize.y))
	{
		Layout();
		return;
	}

	if (mbCheckLayoutCache)
	{
		CheckLayoutCache();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lays the window out anyway and logs the components that moved, which
// changed without invalidating the layout.  The kept layout would have
// been wrong.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::CheckLayoutCache(void)
{
	CArrayTemplate<SInt32Vec2>	asBounds;
	size						uiNumLogged;

	asBounds.Init();
	SaveLayout(&asBounds);
	Layout();
	uiNumLogged = 0;
	CheckLayout(&asBounds, 0, &uiNumLogged);
	asBounds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::LayoutAgain(void)
{
	//Another pass of the layout going on; or, asked for outside one (by an input action that keeps the layout, say),
	//a layout before the next paint.  Either way what asked is laid out again before it is drawn.
	mbLayoutAgain = true;
	if (!mbLayingOut)
	{
		InvalidateLayout();
	}
}
//Input can change anything, so the window is painted again after it.  Keys, buttons and the wheel can change what
//the window looks like, so it is laid out again too, but not for a key typing a character (that only changes text,
//and what shows it lays itself out again if its size changed, as a text area does), for input taken by actions that
//keep the layout (CInputAction::SetKeepsLayout, the text editing commands), or for a key or a release nothing took.  The
//pointer moving, and the mouse's movement (CWindow::Input's WIET_Delta), only change what it is over, so they paint
//only when that changed, a drag went on, or the movement was taken (DRGViewerFixes F2: a paint for each movement was
//most of what moving the mouse cost on the HCP65); a component that changes as the mouse moves over it asks for its
//own paint (Invalidate, or the window's RequestPaint), and one that moves things as it is dragged invalidates itself
//or its layout.
//A tool tip waits for the pointer to rest; input takes it away.
//Each counts itself in miInputDepth while it runs, so a dialog shown from it is known to be (see ShowModal).  A test's
//or a script's input, given from a tick, comes through them as a person's does through Input.
void CWindow::PointerMoved(int x, int y) { bool bChanged; miInputDepth++; bChanged = mcFocus.PointerMoved(x, y); if (mpToolTips.IsNotNull()) { mpToolTips->PointerMoved(mcFocus.GetMouseOverComponent(), GetDebugTickCount()); } if (bChanged) { RequestPaint(); } miInputDepth--; }
void CWindow::PointerLeft(void) { mcFocus.PointerLeft(); if (mpToolTips.IsNotNull()) { mpToolTips->PointerLeft(); } RequestPaint(); }
void CWindow::InputCommand(EComponentInputCommand eCommand, bool bInsert) { miInputDepth++; DismissToolTip(); if (mcFocus.Command(eCommand, bInsert)) { RequestPaint(); } else { InvalidateLayout(); } miInputDepth--; }
bool CWindow::InputKeys(const char* szKeys) { bool bTaken; miInputDepth++; DismissToolTip(); bTaken = mcFocus.Keys(szKeys); InvalidateLayout(); miInputDepth--; return bTaken; }  //A command's keys, as a test gives them.
void CWindow::InputPrintable(char c, bool bInsert) { miInputDepth++; DismissToolTip(); mcFocus.Printable(c, bInsert); RequestPaint(); miInputDepth--; }


//////////////////////////////////////////////////////////////////////////
//
// The window became the active window (the platform's focus came to it):
// what another program copied meanwhile goes into the clipboard's history,
// and the activation event is called, as for an IDE to see whether its
// files were changed while it wasn't.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Activate(void)
{
	ClaimInput();
	mpClipboard->Sync();
	mcFocus.Activate();
	InvalidateLayout();
	mcActivated.Call(this);
}


CComponentEvent<CWindow>* CWindow::GetActivationEvent(void) { return &mcActivated; }


//////////////////////////////////////////////////////////////////////////
//
// The window is held while its input is given: what the input does can
// close it, a floating tool window docked by letting go of its drag say,
// and its owner then lets it go.  Closed, it isn't laid out or painted.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Input(SWindowInputEvent* psWindowEvent, CComponentInput* pcComponentInput)
{
	Ptr<CWindow>	pHeld;
	bool			bOwned;
	bool			bLayoutKept;
	bool			bTaken;
	int64			iOuterTick;

	pHeld = this;
	bOwned = mpOwner.IsNotNull();
	if (psWindowEvent->eType != WIET_Delta)
	{
		DismissToolTip();
	}
	if (psWindowEvent->eType == WIET_Chord)
	{
		InputTimesRecord("input", psWindowEvent->szChord, 1);
	}
	else if ((psWindowEvent->eType == WIET_State) && psWindowEvent->pcSource)
	{
		InputTimesRecord("input", psWindowEvent->pcSource->GetFriendlyName(), (psWindowEvent->fValue != 0.0f) ? 1 : 0);
	}
	iOuterTick = miInputTick;
	miInputTick = (pcComponentInput && pcComponentInput->GetSource()) ? pcComponentInput->GetSource()->GetTick(psWindowEvent->uiTime) : GetDebugTickCount();
	miInputDepth++;
	bLayoutKept = mcFocus.Input(psWindowEvent, pcComponentInput, &bTaken);
	miInputDepth--;
	miInputTick = iOuterTick;
	if (bOwned && mpOwner.IsNull())
	{
		return;
	}
	if (psWindowEvent->eType == WIET_Delta)
	{
		if (bTaken)
		{
			RequestPaint();
		}
	}
	else if (bLayoutKept)
	{
		RequestPaint();
	}
	else
	{
		InvalidateLayout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A held key's command or printable given again (CComponentInput::
// Repeat) to pcComponent, which took it the first time, as Input gives a
// press's.  True if it was taken.  The window is held as Input holds it.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::RepeatInput(SComponentInputEvent* psEvent, CComponentInput* pcComponentInput, CComponent* pcComponent)
{
	Ptr<CWindow>	pHeld;
	bool			bOwned;
	bool			bTaken;
	bool			bLayoutKept;

	pHeld = this;
	bOwned = mpOwner.IsNotNull();
	DismissToolTip();
	bTaken = mcFocus.Repeat(psEvent, pcComponentInput, pcComponent, &bLayoutKept);
	if (bOwned && mpOwner.IsNull())
	{
		return bTaken;
	}
	if (bLayoutKept)
	{
		RequestPaint();
	}
	else
	{
		InvalidateLayout();
	}
	return bTaken;
}


//////////////////////////////////////////////////////////////////////////
//
// A right click (or the Menu key or Shift+F10) on text in the window that
// has no menu of its own, in it or round it, opens Cut, Copy, Paste and
// Select All for that text, drawn with pTheme (see CContextMenu's text
// menu): Cut and Paste are greyed out where it can't be edited.  The
// tool windows and dialogs shown over this one have it too.  NULL takes
// it away.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetTextMenu(Ptr<CWindowTheme> pTheme)
{
	Ptr<CMenuContainer>	pMenu;
	Ptr<CMenuItem>		pItem;
	size				i;
	static const struct { const char* szText; EComponentInputCommand eCommand; } asItems[] =
	{
		{ "Cut", CIC_Cut }, { "Copy", CIC_Copy }, { "Paste", CIC_Paste }, { NULL, CIC_Ignored }, { "Select All", CIC_SelectAll },
	};

	if (mpTextMenu.IsNotNull())
	{
		mpTextMenu->RemoveActions();
		mpTextMenu = NULL;
	}
	mpTextMenuTheme = pTheme;
	if (pTheme.IsNull())
	{
		return;
	}
	OTMallocHeld<CContextMenu>(mpTextMenu, this, pTheme, true);
	pMenu = mpTextMenu->GetMenu();
	for (i = 0; i < sizeof(asItems) / sizeof(asItems[0]); i++)
	{
		if (asItems[i].szText == NULL)
		{
			pMenu->AddSeparator();
			continue;
		}
		pItem = pMenu->AddItem(asItems[i].szText);
		pItem->SetShortcut(asItems[i].eCommand);
		pItem->SetTag((int32)asItems[i].eCommand);
	}
}


bool CWindow::HasTextMenu(void) const { return mpTextMenu.IsNotNull(); }
Ptr<CMenuContainer> CWindow::GetTextMenu(void) { return mpTextMenu.IsNotNull() ? mpTextMenu->GetMenu() : Ptr<CMenuContainer>(); }


//////////////////////////////////////////////////////////////////////////
//
// A popup closed: its opener's context menu, or the window's text menu,
// gives the keys back.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PopupClosed(Ptr<CComponent> pContent)
{
	CComponent::PopupClosed(pContent);
	if (mpTextMenu.IsNotNull())
	{
		mpTextMenu->PopupClosed(pContent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Keys released while another window has focus are never seen.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Deactivate(void)
{
	InvalidateLayout();
	DismissToolTip();
	mcFocus.Deactivate();
	//A tool window of the same owner that took the input, by being pressed, keeps what is held.
	if (mpcComponentInput && (mpcComponentInput->GetWindow() == this))
	{
		mpcComponentInput->ReleaseAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The platform says its focus has left the window, for another window or
// another program's.  The window is deactivated, unless it keeps active
// (SetKeepsActive).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PlatformDeactivated(void)
{
	if (!mbKeepsActive)
	{
		Deactivate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window that keeps active is active whatever has the platform's focus:
// it is activated now and the platform's focus leaving it doesn't
// deactivate it, nor the windows it comes to own (its dialogs and tool
// windows).  For a window driven by a script rather than a person: the
// commands it is given are taken though another program's window is in
// front of it.  The window deactivating itself, as an owner does while
// its dialog is shown, is as ever.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetKeepsActive(bool bKeepsActive)
{
	mbKeepsActive = bKeepsActive;
	if (mbKeepsActive)
	{
		mcFocus.Activate();
		InvalidateLayout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window doesn't own the component input.  Kill it after the window
// stops showing.  The tool windows it owns that share its input get the
// new one too: one shown before the window had its input, as a layout is
// read before the application makes its input, takes it now.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetComponentInput(CComponentInput* pcComponentInput)
{
	CComponentInput*	pcOld;
	size				i;
	Ptr<CWindow>		pOwned;

	pcOld = mpcComponentInput;
	mpcComponentInput = pcComponentInput;
	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		if (pOwned->mpcComponentInput == pcOld)
		{
			pOwned->SetComponentInput(pcComponentInput);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window has at most one default button.  It takes on its default look
// and the one it replaces loses it.  NULL clears it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetDefaultButton(Ptr<CButton> pButton)
{
	if (&mpDefaultButton == &pButton)
	{
		return;
	}

	if (mpDefaultButton)
	{
		mpDefaultButton->SetDefault(false);
	}
	mpDefaultButton = pButton;
	if (mpDefaultButton)
	{
		mpDefaultButton->SetDefault(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window has at most one cancel button, clicked by escape when no popup
// is open.  It looks like any other button.  NULL clears it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetCancelButton(Ptr<CButton> pButton)
{
	mpCancelButton = pButton;
}


//////////////////////////////////////////////////////////////////////////
//
// Opens pContent over everything else in the window with its top left at
// sPosition, in window client space.  pOwner is the component opening it,
// it is told when the popup closes.  pContent must not be in another
// container.  The popup is laid out straight away so it can be hit before
// the window is next painted.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPopup> CWindow::OpenPopup(Ptr<CComponent> pContent, SInt32Vec2 sPosition, Ptr<CComponent> pOwner)
{
	Ptr<CPopup>	pPopup;

	InvalidateLayout();
	pPopup = OTMalloc<CPopup>(this, pContent, sPosition, pOwner);
	maPopups.Add(pPopup);
	mpCanvas->AddComponent(pPopup);
	pPopup->Layout(GetPosition(), GetActualSize());
	return pPopup;
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the popup holding pContent and every popup opened after it, the
// last opened first.  Each popup's closed event is called, then its owner
// is told, once it is gone.
// Returns false if pContent isn't in an open popup.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ClosePopup(Ptr<CComponent> pContent)
{
	size			uiIndex;
	Ptr<CPopup>		pPopup;
	Ptr<CComponent>	pClosedContent;
	Ptr<CComponent>	pOwner;

	if (!FindPopup(pContent, &uiIndex))
	{
		return false;
	}

	InvalidateLayout();

	//An owner told its popup has closed may close others, so the popups are counted again each time.
	while (maPopups.NumElements() > uiIndex)
	{
		pPopup = maPopups.Get(maPopups.NumElements() - 1);
		pClosedContent = pPopup->GetContent();
		pOwner = pPopup->GetOwner();
		mpCanvas->RemoveComponent(pPopup);
		pPopup->RemoveAllComponents();
		maPopups.RemoveAt(maPopups.NumElements() - 1);
		pPopup->GetClosedEvent()->Call(&pPopup);
		pPopup = NULL;
		if (pOwner.IsNotNull())
		{
			pOwner->PopupClosed(pClosedContent);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the popup holding pContent alone, whatever was opened after it
// staying open: for one that shows something and opens nothing, like a
// tip, which others can be opened over.  Its closed event is called and
// its owner told.  False if pContent isn't in an open popup.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::CloseOnePopup(Ptr<CComponent> pContent)
{
	size			uiIndex;
	Ptr<CPopup>		pPopup;
	Ptr<CComponent>	pOwner;

	if (!FindPopup(pContent, &uiIndex))
	{
		return false;
	}

	InvalidateLayout();
	pPopup = maPopups.Get(uiIndex);
	pOwner = pPopup->GetOwner();
	mpCanvas->RemoveComponent(pPopup);
	pPopup->RemoveAllComponents();
	maPopups.RemoveAt(uiIndex);
	pPopup->GetClosedEvent()->Call(&pPopup);
	pPopup = NULL;
	if (pOwner.IsNotNull())
	{
		pOwner->PopupClosed(pContent);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::CloseAllPopups(void)
{
	if (maPopups.NumElements() > 0)
	{
		ClosePopup(maPopups.Get(0)->GetContent());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Called when the pointer is pressed on pComponent, which can be NULL.
// Unless it is in a popup, or in a component that opened one that a press
// on its owner keeps open, the popups are closed: all but one that stays
// open, and those under it (CloseClosablePopups).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ClosePopupsOutside(Ptr<CComponent> pComponent)
{
	size			i;
	Ptr<CPopup>		pPopup;

	if (pComponent.IsNotNull())
	{
		for (i = 0; i < maPopups.NumElements(); i++)
		{
			pPopup = maPopups.Get(i);
			if (pComponent->IsWithin(pPopup) || (pPopup->IsOwnerPressKeepsOpen() && pComponent->IsWithin(pPopup->GetOwner())))
			{
				return;
			}
		}
	}
	CloseClosablePopups();
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the popups from the first one that doesn't stay open (CPopup::
// SetStaysOpen), and every popup opened after it.  False if every popup
// stays open, or there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::CloseClosablePopups(void)
{
	size	i;

	for (i = 0; i < maPopups.NumElements(); i++)
	{
		if (!maPopups.Get(i)->IsStaysOpen())
		{
			return ClosePopup(maPopups.Get(i)->GetContent());
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Escape, with pFocussed (which can be NULL) having the keys: a popup
// that stays open is closed, with those over it, if pFocussed is in it;
// else the popups that don't stay open are (CloseClosablePopups).  False
// if none closed, so Escape goes on to whatever has the keys.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::CloseEscapedPopups(Ptr<CComponent> pFocussed)
{
	size			i;
	Ptr<CPopup>		pPopup;

	if (pFocussed.IsNotNull())
	{
		for (i = 0; i < maPopups.NumElements(); i++)
		{
			pPopup = maPopups.Get(i);
			if (pPopup->IsStaysOpen() && pFocussed->IsWithin(pPopup))
			{
				return ClosePopup(pPopup->GetContent());
			}
		}
	}
	return CloseClosablePopups();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPopup> CWindow::GetPopup(Ptr<CComponent> pContent)
{
	size	uiIndex;

	if (FindPopup(pContent, &uiIndex))
	{
		return maPopups.Get(uiIndex);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in maPopups the popup holding pContent is.  False if pContent
// isn't in an open popup.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::FindPopup(Ptr<CComponent> pContent, size* puiIndex)
{
	size	i;

	for (i = 0; i < maPopups.NumElements(); i++)
	{
		if (maPopups.Get(i)->GetContent() == pContent)
		{
			*puiIndex = i;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsPopupOpen(Ptr<CComponent> pContent) { return GetPopup(pContent).IsNotNull(); }
size CWindow::NumPopups(void) { return maPopups.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The open popup at uiIndex, the first opened first (NumPopups); NULL past
// the last.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPopup> CWindow::GetOpenPopup(size uiIndex)
{
	if (uiIndex >= maPopups.NumElements())
	{
		return NULL;
	}
	return maPopups.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CWindow::GetWindowTitle(void) const
{
	return mszWindowTitle.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Tick(int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	int32	iCounted;

	iCounted = mpWindowTick->IsScript() ? 0 : 1;
	miTickDepth += iCounted;
	mpWindowTick->Tick(this, iUpdateTimeInMillieconds, iTotalTimeInMillieconds);
	miTickDepth -= iCounted;
	if (mpSoundMixer.IsNotNull())
	{
		mpSoundMixer->RemoveFinishedVoices();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Stop(void)
{
	mbTicking = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Once Show has returned, the window goes from the screen now and not as it's
// freed, which may be a while later.  Nothing if the close button took it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::TakeOffScreen(void)
{
	mpcNativeWindow->DestroyNativeWindow();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the platform's close button may close the window: what the
// close approver answers, true without one.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ApproveClose(void)
{
	return !msCloseApprover.IsSet() || msCloseApprover.Ask();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ClearCloseApprover(void)
{
	msCloseApprover.Clear();
}


size CWindow::NumPosted(void) const { return masPosted.NumElements() + masPostedLater.NumElements(); }  //The calls posted and not yet made.


//////////////////////////////////////////////////////////////////////////
//
// See PostAfter.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PostCallAfter(SMemberCall* psCall, uint32 uiMilliseconds)
{
	SWindowLaterCall*	psLater;
	int64				iDue;
	size				i;

	iDue = GetDebugTickCount() + uiMilliseconds;
	RequestTick(uiMilliseconds);
	for (i = 0; i < masPostedLater.NumElements(); i++)
	{
		psLater = masPostedLater.Get(i);
		if (psLater->sCall.Equals(psCall))
		{
			if (iDue < psLater->iDue)
			{
				psLater->iDue = iDue;
			}
			return;
		}
	}
	psLater = masPostedLater.Add();
	memcpy(&psLater->sCall, psCall, sizeof(SMemberCall));
	psLater->iDue = iDue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RunPosted(void)
{
	RunPostedAt(GetDebugTickCount());
}


//////////////////////////////////////////////////////////////////////////
//
// The calls posted (see Post), in the order they were, then those posted
// for later (see PostAfter) whose time has come by iNow.  One may post
// another: it is called at the tick after, or later.  The next tick is
// asked for when the soonest still waiting is due.
//
// They are made one at a time off masPosted, its first muiPostedBatch,
// so a call that frees an object takes back (CancelPosted) that object's
// calls still to come in this batch too, not only those posted after it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RunPostedAt(int64 iNow)
{
	SMemberCall			sCall;
	SWindowLaterCall*	psLater;
	int64				iSoonest;
	size				i;

	if ((masPosted.NumElements() == 0) && (masPostedLater.NumElements() == 0))
	{
		return;
	}
	muiPostedBatch = masPosted.NumElements();
	iSoonest = -1;
	for (i = 0; i < masPostedLater.NumElements();)
	{
		psLater = masPostedLater.Get(i);
		if (psLater->iDue <= iNow)
		{
			masPosted.InsertAt(&psLater->sCall, muiPostedBatch);
			muiPostedBatch++;
			masPostedLater.RemoveAt(i);
		}
		else
		{
			if ((iSoonest < 0) || (psLater->iDue < iSoonest))
			{
				iSoonest = psLater->iDue;
			}
			i++;
		}
	}
	if (iSoonest >= 0)
	{
		RequestTick((uint32)(iSoonest - iNow));
	}
	while ((muiPostedBatch > 0) && (masPosted.NumElements() > 0))
	{
		memcpy(&sCall, masPosted.Get(0), sizeof(SMemberCall));
		masPosted.RemoveAt(0);
		muiPostedBatch--;
		sCall.Call(NULL);
	}
	muiPostedBatch = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls posted on pvObject aren't made: it is going.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::CancelPosted(void* pvObject)
{
	size	i;

	for (i = masPosted.NumElements(); i > 0; i--)
	{
		if (masPosted.Get(i - 1)->IsOn(pvObject))
		{
			masPosted.RemoveAt(i - 1);
			if (i - 1 < muiPostedBatch)
			{
				//One of the batch RunPostedAt is making.
				muiPostedBatch--;
			}
		}
	}
	for (i = masPostedLater.NumElements(); i > 0; i--)
	{
		if (masPostedLater.Get(i - 1)->sCall.IsOn(pvObject))
		{
			masPostedLater.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::SetContainer(Ptr<CContainer> pContainer)
{
	InvalidateLayout();
	return mpCanvas->SetContainer(pContainer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ClearContainer(void)
{
	InvalidateLayout();
	return mpCanvas->ClearContainer();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::GetColourFormat(CColourFormatHelper* pcDest)
{
	mpCanvas->GetColourFormat(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCanvas>			CWindow::GetCanvas(void) const { return mpCanvas; }
CCanvas*				CWindow::GetPaintCanvas(void) { return &mpCanvas; }
CNativeWindow*			CWindow::GetNativeWindow(void) const { return mpcNativeWindow; }
Ptr<CFocus>				CWindow::GetFocus(void) { return &mcFocus; }
Ptr<CSoundMixer>		CWindow::GetSoundMixer(void) const { return mpSoundMixer; }
Ptr<CClipboard>			CWindow::GetClipboard(void) const { return mpClipboard; }
Ptr<CButton>			CWindow::GetDefaultButton(void) const { return mpDefaultButton; }
Ptr<CButton>			CWindow::GetCancelButton(void) const { return mpCancelButton; }
CComponentInput*		CWindow::GetComponentInput(void) const { return mpcComponentInput; }
Ptr<CCommandSet>		CWindow::GetCommands(void) const { return mpCommands; }


//////////////////////////////////////////////////////////////////////////
//
// Keys nothing focused takes run these; see CFocus::DispatchUnhandledCommand.
// The held commands of a set given before are let go.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetCommands(Ptr<CCommandSet> pCommands)
{
	if (mpCommands.IsNotNull() && (mpCommands != pCommands))
	{
		mpCommands->ReleaseHeld();
	}
	mpCommands = pCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// The held commands that are down, of the window's commands and its
// owners' (whose keys reach them, see CFocus::RunCommand), are let go: the
// keys went elsewhere (CComponentInput::ReleaseAll).
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ReleaseHeldCommands(void)
{
	CWindow*	pcWindow;

	for (pcWindow = this; pcWindow != NULL; pcWindow = &pcWindow->mpOwner)
	{
		if (pcWindow->mpCommands.IsNotNull())
		{
			pcWindow->mpCommands->ReleaseHeld();
		}
	}
}
void					CWindow::SetToolTips(Ptr<CToolTips> pToolTips) { mpToolTips = pToolTips; }  //Made for this window; NULL shows none.
Ptr<CToolTips>			CWindow::GetToolTips(void) const { return mpToolTips; }
Ptr<CContainer>			CWindow::GetContainer(void) { return mpCanvas->GetContainer(); }
CNativeWindowFactory*	CWindow::GetFactory(void) const { return mpcNativeWindow->GetFactory(); }  //The native window was made by the factory.  mpFactory only keeps it.  A window that isn't in Objects can have let go of mpFactory before its Free.
EColourOrder			CWindow::GetColourOrder(void) { return mpCanvas->GetColourOrder(); }


//////////////////////////////////////////////////////////////////////////
//
// Shows the window as a tool window floating over pOwner, its client
// area at pcScreenRectangle, and returns straight away; if pOwner isn't
// shown yet, when it is.  It isn't modal:
// the owner's loop lays it out and paints it with its own, and the
// owner's component input comes to it while it is the active window.  It
// has no frame; its content draws its title and edges.  It stays until
// CloseOwned, or until the platform closes it, then the closed event is
// called.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ShowOwned(Ptr<CWindow> pOwner, CInt32Rect* pcScreenRectangle)
{
	if (pOwner.IsNull() || (pOwner == this))
	{
		return false;
	}
	mpcNativeWindow->SetOwner(pOwner->GetNativeWindow());
	mpcNativeWindow->SetTool(true);
	mpcNativeWindow->SetScreenRectangle(pcScreenRectangle);
	//An owner not on the screen yet, its layout read before it is shown say, makes it when it is.
	if (pOwner->mbTicking && !mpcNativeWindow->CreateNativeWindow())
	{
		mpcNativeWindow->SetOwner(NULL);
		return false;
	}
	mpOwner = pOwner;
	mbKeepsActive = pOwner->mbKeepsActive;
	mpClipboard->ShareHistory(pOwner->GetClipboard());
	if (pOwner->mpTextMenuTheme.IsNotNull() && mpTextMenu.IsNull())
	{
		SetTextMenu(pOwner->mpTextMenuTheme);
	}
	pOwner->maOwned.Add(this);
	SetComponentInput(pOwner->GetComponentInput());
	mbTicking = true;
	mbRedraw = true;
	mbLayoutDirty = true;
	miLastPaintTime = GetDebugTickCount() - muiFrameMilliseconds;
	pOwner->mcOwnedShown.Call(this);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a tool window off the screen.  Its owner gets the input back if
// it had it.  It can be shown again.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::CloseOwned(void)
{
	Ptr<CWindow>	pOwner;

	if (mpOwner.IsNull())
	{
		return;
	}
	pOwner = mpOwner;
	CloseAllPopups();
	mcFocus.Deactivate();
	if (mpcComponentInput && (mpcComponentInput->GetWindow() == this))
	{
		mpcComponentInput->SetWindow(&pOwner);
	}
	SetComponentInput(NULL);
	mpcNativeWindow->DestroyNativeWindow();
	mpcNativeWindow->SetOwner(NULL);
	mpcNativeWindow->SetTool(false);
	mbTicking = false;
	mpOwner = NULL;
	pOwner->maOwned.Remove(this);
	pOwner->Invalidate();
	pOwner->mcOwnedClosed.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcWindow is a tool window shown over this one (ShowOwned).
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsShowingOwned(CWindow* pcWindow)
{
	Ptr<CWindow>	pOwned;
	size			i;

	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		if (&pOwned == pcWindow)
		{
			return true;
		}
	}
	return false;
}


CComponentEvent<CWindow>* CWindow::GetOwnedShownEvent(void) { return &mcOwnedShown; }
CComponentEvent<CWindow>* CWindow::GetOwnedClosedEvent(void) { return &mcOwnedClosed; }


//////////////////////////////////////////////////////////////////////////
//
// The window becomes the active one, with the keys, as a press on it
// makes it: the platform is asked (CNativeWindow::RequestActivate), and
// it is active now, not only when the platform says, so what is done
// next (a command its focus is given) is done in it.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::RequestActivate(void)
{
	mpcNativeWindow->RequestActivate();
	if (!mcFocus.IsActive())
	{
		Activate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tool windows shown before this window was are put on the screen.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::CreateOwned(void)
{
	size			i;
	Ptr<CWindow>	pOwned;

	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		if (!pOwned->mpcNativeWindow->IsCreated())
		{
			pOwned->mpcNativeWindow->SetOwner(mpcNativeWindow);
			pOwned->mpcNativeWindow->CreateNativeWindow();
			pOwned->Invalidate();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After the window is drawn: what the focussed component's caret covers
// is kept, then the caret is drawn over it if it is shown.  It isn't
// drawn under an open popup, a menu over the text say.  A caret that has
// moved is shown again.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PaintCaret(void)
{
	CInt32Rect			cCaret;
	ARGB32				sColour;
	CInt32Rect			cPopup;
	size				i;
	bool				bMoved;
	CColourFormatHelper	cFormat;

	mbCaretPainted = false;
	if (!mcFocus.GetCaret(&cCaret, &sColour) || (cCaret.GetWidth() <= 0) || (cCaret.GetHeight() <= 0))
	{
		return;
	}
	for (i = 0; i < maPopups.NumElements(); i++)
	{
		cPopup.Init(maPopups.Get(i)->GetPosition().x, maPopups.Get(i)->GetPosition().y, maPopups.Get(i)->GetPosition().x + maPopups.Get(i)->GetActualSize().x, maPopups.Get(i)->GetPosition().y + maPopups.Get(i)->GetActualSize().y);
		if (cPopup.Intersect(&cCaret))
		{
			return;
		}
	}

	bMoved = !cCaret.Equals(&mcCaret);
	mcCaret.Init(&cCaret);
	msCaretColour = sColour;
	if (mpCaretBacking.IsNull())
	{
		//Made the first time a caret is drawn, in the window's colour format.
		mpCanvas->GetColourFormat(&cFormat);
		OTMallocHeld<CCanvas>(mpCaretBacking, this, Ptr<CCanvasDraw>(), &cFormat);
	}
	if (!mpCaretBacking->PrepareNativeCanvas(SInt32Vec2(cCaret.GetWidth(), cCaret.GetHeight())))
	{
		return;
	}
	mpCaretBacking->DrawCanvas(-cCaret.GetLeft(), -cCaret.GetTop(), mpCanvas);
	mbCaretPainted = true;
	if (bMoved)
	{
		mcFocus.ResetCaretBlink();
	}
	DrawCaret(mcFocus.IsCaretOn());
}


//////////////////////////////////////////////////////////////////////////
//
// The caret, or what it covers, onto the window's canvas.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::DrawCaret(bool bOn)
{
	CInt32Rect	cBox;

	mpcNativeWindow->PrepareToDraw();
	if (bOn)
	{
		//A box includes its right and bottom edges.
		cBox.Init(mcCaret.GetLeft(), mcCaret.GetTop(), mcCaret.GetRight() - 1, mcCaret.GetBottom() - 1);
		mpCanvas->DrawBox(&cBox, true, msCaretColour);
	}
	else
	{
		mpCanvas->DrawCanvas(mcCaret.GetLeft(), mcCaret.GetTop(), mpCaretBacking);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the tool tip of the component the pointer has rested on, if it
// is due (see CToolTips).  True if it showed: its popup lays the window
// out again.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ShowToolTip(int64 iNow)
{
	return mpToolTips.IsNotNull() && mpToolTips->ShowIfDue(iNow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::DismissToolTip(void)
{
	if (mpToolTips.IsNotNull())
	{
		mpToolTips->Dismiss();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shows or hides the caret when its period is up (see CFocus::
// BlinkCaret) by changing only its pixels, without painting the window:
// a paint is ~20 ms of a big window, this is a few pixels.  A paint due
// draws it anyway.  True if it blinked.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::BlinkCaret(int64 iNow)
{
	if (!mcFocus.BlinkCaret(iNow))
	{
		return false;
	}
	if (mbCaretPainted && !mbRedraw)
	{
		DrawCaret(mcFocus.IsCaretOn());
		mpcNativeWindow->SignalPresentArea(&mcCaret);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the last paint drew the caret, or would have while it is hidden.
// False if it didn't.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::GetPaintedCaret(CInt32Rect* pcDest)
{
	if (!mbCaretPainted)
	{
		return false;
	}
	pcDest->Init(&mcCaret);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Lays out and paints the tool windows that have changed.  One the
// platform closed is taken off and its closed event called.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::PaintOwned(bool bContinuous)
{
	size			i;
	Ptr<CWindow>	pOwned;

	for (i = 0; i < maOwned.NumElements();)
	{
		pOwned = maOwned.Get(i);
		if (!pOwned->mpcNativeWindow->IsCreated())
		{
			pOwned->CloseOwned();
			pOwned->mcClosed.Call(&pOwned);
			continue;
		}
		if (bContinuous || (pOwned->mbRedraw && pOwned->IsFrameDue()))
		{
			pOwned->Paint();
		}
		pOwned->BlinkCaret(GetDebugTickCount());
		pOwned->mcFocus.RepeatDrag(GetDebugTickCount());
		i++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A modal dialog disables its owner's tool windows too.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetOwnedEnabled(bool bEnabled)
{
	size			i;
	Ptr<CWindow>	pOwned;

	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pOwned = maOwned.Get(i);
		if (!bEnabled)
		{
			pOwned->CloseAllPopups();
			pOwned->Deactivate();
		}
		pOwned->mpcNativeWindow->SetEnabled(bEnabled);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The component input, shared by a window and its tool windows, comes to
// this window: it was activated or pressed.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::ClaimInput(void)
{
	if (mpcComponentInput && (mpcComponentInput->GetWindow() != this))
	{
		mpcComponentInput->SetWindow(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The client area's place on the screen.  A window the platform can't
// move, a reference window, is moved anyway as far as WindowLib knows.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetScreenRectangle(CInt32Rect* pcRectangle)
{
	mpcNativeWindow->SetScreenRectangle(pcRectangle);
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::GetScreenRectangle(CInt32Rect* pcDest)
{
	mpcNativeWindow->GetScreenRectangle(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the platform says the pointer is or, if it can't, where the
// window last saw it relative to its client area.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::GetPointerScreenPosition(SInt32Vec2* psDest)
{
	CInt32Rect	cScreen;
	SInt32Vec2	sPointer;

	if (mpcNativeWindow->GetPointerScreenPosition(psDest))
	{
		return;
	}
	mpcNativeWindow->GetScreenRectangle(&cScreen);
	sPointer = mcFocus.GetPointer();
	psDest->Init(cScreen.GetLeft() + sPointer.x, cScreen.GetTop() + sPointer.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::GetScreenArea(CInt32Rect* pcDest)
{
	return mpcNativeWindow->GetScreenArea(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The window becomes a borderless one covering its monitor, or goes back
// to the window it was (CNativeWindow::SetFullscreen); it's laid out again
// at its new size.  False if the platform, or a dialog, can't.  Binding
// keys to CIC_ToggleFullscreen (Alt+Enter, say) toggles it.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::SetFullscreen(bool bFullscreen)
{
	if (!mpcNativeWindow->SetFullscreen(bFullscreen))
	{
		return false;
	}
	InvalidateLayout();
	Invalidate();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsFullscreen(void) const
{
	return mpcNativeWindow->IsFullscreen();
}


//////////////////////////////////////////////////////////////////////////
//
// None of it can be seen, so an animation needn't be drawn.  Its ticks go on.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsHidden(void) const { return mpcNativeWindow->IsHidden(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::ToggleFullscreen(void)
{
	return SetFullscreen(!IsFullscreen());
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer takes the shape of the component dragging, or else of the
// component under it or its nearest parent with a shape.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::UpdateCursor(void)
{
	Ptr<CComponent>	pComponent;
	ENativeCursor	eCursor;

	eCursor = NC_Arrow;
	pComponent = mcFocus.GetDragComponent();
	if (pComponent.IsNull() || (pComponent->GetCursor() == NC_Arrow))
	{
		pComponent = mcFocus.GetMouseOverComponent();
	}
	while (pComponent.IsNotNull())
	{
		eCursor = pComponent->GetCursor();
		if (eCursor != NC_Arrow)
		{
			break;
		}
		pComponent = pComponent->GetParent();
	}
	mpcNativeWindow->SetCursor(eCursor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWindow::Raise(void)
{
	mpcNativeWindow->Raise();
}


bool CWindow::IsShown(void) const { return mpcNativeWindow->IsCreated() && ((mpOwner.IsNotNull()) || mbTicking); }
bool CWindow::IsModal(void) const { return mbModal; }
bool CWindow::IsHandlingInput(void) const { return miInputDepth > 0; }  //One of its input functions (Input, InputCommand, InputKeys, InputPrintable, PointerMoved) is running.
bool CWindow::IsInTick(void) const { return miTickDepth > 0; }  //Its tick is running, and isn't a script's.


//////////////////////////////////////////////////////////////////////////
//
// Whether this window, a window it floats over, or one of its own tool
// windows is handling input, or ticking: what a dialog shown over it
// would be shown from.
//
//////////////////////////////////////////////////////////////////////////
bool CWindow::IsInputBelow(void) { return IsBelow(&CWindow::IsHandlingInput); }
bool CWindow::IsTickBelow(void) { return IsBelow(&CWindow::IsInTick); }
bool CWindow::IsBelow(bool (CWindow::*fIs)(void) const)
{
	CWindow*	pcWindow;
	size		i;

	for (pcWindow = this; pcWindow != NULL; pcWindow = &pcWindow->mpOwner)
	{
		if ((pcWindow->*fIs)())
		{
			return true;
		}
	}
	for (i = 0; i < maOwned.NumElements(); i++)
	{
		pcWindow = &maOwned.Get(i);
		if ((pcWindow->*fIs)())
		{
			return true;
		}
	}
	return false;
}
Ptr<CWindow> CWindow::GetOwner(void) const { return mpOwner; }
size CWindow::NumOwned(void) { return maOwned.NumElements(); }
CComponentEvent<CWindow>* CWindow::GetClosedEvent(void) { return &mcClosed; }


//////////////////////////////////////////////////////////////////////////
//
// The platform shows the new title, if the window is on the screen.
//
//////////////////////////////////////////////////////////////////////////
void CWindow::SetWindowTitle(const char* szTitle)
{
	if (mszWindowTitle.Equals(szTitle))
	{
		return;
	}
	mszWindowTitle.Set(szTitle);
	mpcNativeWindow->TitleChanged();
}


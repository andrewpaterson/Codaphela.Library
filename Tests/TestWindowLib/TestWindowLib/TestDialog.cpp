#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ButtonBar.h"
#include "WindowLib/Button.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/TextField.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/MessageDialog.h"
#include "WindowLib/ProgressDialog.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertGeometric.h"
#include "TestLib/AssertFile.h"
#include "ScriptFramesTick.h"
#include "TestMenu.h"
#include "TestLabel.h"


//////////////////////////////////////////////////////////////////////////
//
// A small dialog: a name, a check box and OK and Cancel.  OK and Cancel
// stop it and remember which was clicked.
//
//////////////////////////////////////////////////////////////////////////
class CTestDialog
{
public:
	Ptr<CWindow>		pDialog;
	Ptr<CWindow>		pOwner;
	Ptr<CTextField>		pName;
	Ptr<CCheckBox>		pInverse;
	Ptr<CButton>		pOK;
	Ptr<CButton>		pCancel;
	CChars				szResult;
	int32				iFrames;  //Painted while shown.
	bool				bOwnerDisabledWhileShown;
	bool				bPressEscape;
	Ptr<CGridContainer>	pOwnerGrid;  //In the owner, when a test wants something there.
	Ptr<CCheckBox>		pOwnerOther;

	void Init(Ptr<CWindow> pOwnerWindow, CNativeWindowFactory* pcFactory, Ptr<CWindowTick> pTick)
	{
		Ptr<CGridContainer>		pGrid;
		Ptr<CButtonBar>			pBar;
		Ptr<CFont>				pFont;
		Ptr<CWindowTheme>		pTheme;

		szResult.Init();
		iFrames = 0;
		bOwnerDisabledWhileShown = false;
		bPressEscape = false;
		pOwner = pOwnerWindow;

		pDialog = OTMallocHeldByRoot<CWindow>("Test Dialog", pcFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x2B, 0x2D, 0x30)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pDialog->SetWindowSize(240, 140);
		pFont = GenerateMenuFont(pDialog);
		pTheme = CJewelTheme::CreateDarkTheme(pDialog, pFont);

		pGrid = OTMalloc<CGridContainer>(pDialog);
		pDialog->SetContainer(pGrid);
		pName = OTMalloc<CTextField>(pDialog, pTheme, "Clock");
		pName->SetColumns(12);
		pName->SetAlignment(CSH_Stretch, CSV_Center);
		pGrid->AddComponent(pName, 0, 0, 1, 1, 1, 0);
		pInverse = OTMalloc<CCheckBox>(pDialog, pTheme, "Inverse Out");
		pInverse->SetAlignment(CSH_Left, CSV_Center);
		pGrid->AddComponent(pInverse, 0, 1, 1, 1, 1, 0);

		pOK = OTMalloc<CButton>(pDialog, pTheme, "OK");
		pCancel = OTMalloc<CButton>(pDialog, pTheme, "Cancel");
		pOK->GetClickEvent()->Add(this, &CTestDialog::Clicked);
		pCancel->GetClickEvent()->Add(this, &CTestDialog::Clicked);
		pDialog->SetDefaultButton(pOK);
		pDialog->SetCancelButton(pCancel);
		pBar = OTMalloc<CButtonBar>(pDialog);
		pBar->SetAlignment(CSH_Stretch, CSV_Bottom);
		pBar->AddComponent(pOK);
		pBar->AddComponent(pCancel);
		pGrid->AddComponent(pBar, 0, 2, 1, 1, 1, 1);
	}

	void Kill(void)
	{
		pOK->GetClickEvent()->Remove(this);
		pCancel->GetClickEvent()->Remove(this);
		pName = NULL;
		pInverse = NULL;
		pOK = NULL;
		pCancel = NULL;
		pOwnerGrid = NULL;
		pOwnerOther = NULL;
		ORoot()->Remove(pDialog);
		pDialog = NULL;
		pOwner = NULL;
		szResult.Kill();
	}

	void Clicked(CButton* pcButton)
	{
		szResult.Kill();
		szResult.Init(pcButton->GetCaption());
		pDialog->Stop();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The dialog's frames: it is drawn, then the name is changed and the box
// ticked, then enter (or escape) closes it.
//
//////////////////////////////////////////////////////////////////////////
bool DialogFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestDialog*	pcDialog;
	int32			iShownFrame;

	//The tick counts every frame, the dialog counts the frames of each showing.
	pcDialog = (CTestDialog*)pvContext;
	iShownFrame = pcDialog->iFrames;
	pcDialog->iFrames++;
	pcDialog->bOwnerDisabledWhileShown = !pcDialog->pOwner->GetNativeWindow()->IsEnabled() && (pWindow->GetNativeWindow()->GetOwner() == pcDialog->pOwner->GetNativeWindow());
	if (iShownFrame == 0)
	{
		MoveTo(pWindow, ComponentCentre(pcDialog->pName));
		Click(pWindow);
		pWindow->InputCommand(CIC_End, true);
		pWindow->InputPrintable('2', true);
		MoveTo(pWindow, ComponentCentre(pcDialog->pInverse));
		Click(pWindow);
		return true;
	}
	else if (iShownFrame == 1)
	{
		//Enter clicks OK even though the check box has focus, escape clicks cancel.
		pWindow->InputCommand(pcDialog->bPressEscape ? CIC_ClearSelection : CIC_Enter, true);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The owner shows the dialog from its tick, twice.
//
//////////////////////////////////////////////////////////////////////////
bool DialogOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestDialog*	pcDialog;

	pcDialog = (CTestDialog*)pvContext;
	if (iFrame == 0)
	{
		AssertTrue(pcDialog->pDialog->ShowModal(pWindow));
		AssertString("OK", pcDialog->szResult.Text());
		AssertInt(2, pcDialog->iFrames);
		AssertTrue(pcDialog->bOwnerDisabledWhileShown);
		AssertTrue(pWindow->GetNativeWindow()->IsEnabled());
		AssertTrue(pcDialog->pDialog->GetNativeWindow()->GetOwner() == NULL);
		AssertString("Clock2", pcDialog->pName->GetText());
		AssertTrue(pcDialog->pInverse->IsTicked());

		pcDialog->bPressEscape = true;
		pcDialog->iFrames = 0;
		AssertTrue(pcDialog->pDialog->ShowModal(pWindow));
		AssertString("Cancel", pcDialog->szResult.Text());
		AssertString("Clock22", pcDialog->pName->GetText());
		AssertFalse(pcDialog->pInverse->IsTicked());
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDialogModal(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "DialogFrames";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		Ptr<CScriptFramesTick>		pDialogTick;
		CTestDialog					cDialog;
		CChars						szExpectedDirectory;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, szDirectory);
		pTick = OTMalloc<CScriptFramesTick>(DialogOwnerFrames, &cDialog);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Dialog Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pDialogTick = OTMalloc<CScriptFramesTick>(DialogFrames, &cDialog);
		cDialog.Init(pTestWindow, &pNativeFactory, pDialogTick);

		pTestWindow->Show();

		ValidateLabelObjects();

		cDialog.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pDialogTick = NULL;

		szExpectedDirectory.Init(szDirectory);
		szExpectedDirectory.Replace("Output", "Input");
		AssertDirectory(szExpectedDirectory.Text(), szDirectory);
		szExpectedDirectory.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
	cFileUtil.RemoveDir(szDirectory);
}

//////////////////////////////////////////////////////////////////////////
//
// Tab moves the focus round a dialog, shift tab back, and with nothing
// focussed they start at either end.  The main window keeps its focus.
//
//////////////////////////////////////////////////////////////////////////
bool DialogTabFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestDialog*	pcDialog;

	pcDialog = (CTestDialog*)pvContext;
	AssertTrue(pWindow->IsModal());
	pWindow->GetFocus()->SetFocus(pcDialog->pName);
	pWindow->InputCommand(CIC_Tab, true);
	AssertTrue(pcDialog->pInverse->IsFocussed());
	pWindow->InputCommand(CIC_Tab, true);
	AssertTrue(pcDialog->pOK->IsFocussed());
	pWindow->InputCommand(CIC_Tab, true);
	AssertTrue(pcDialog->pCancel->IsFocussed());
	pWindow->InputCommand(CIC_Tab, true);
	AssertTrue(pcDialog->pName->IsFocussed());
	pWindow->InputCommand(CIC_BackTab, true);
	AssertTrue(pcDialog->pCancel->IsFocussed());
	pWindow->InputCommand(CIC_BackTab, true);
	AssertTrue(pcDialog->pOK->IsFocussed());

	pWindow->GetFocus()->SetFocus(Ptr<CComponent>());
	pWindow->InputCommand(CIC_Tab, true);
	AssertTrue(pcDialog->pName->IsFocussed());
	pWindow->GetFocus()->SetFocus(Ptr<CComponent>());
	pWindow->InputCommand(CIC_BackTab, true);
	AssertTrue(pcDialog->pCancel->IsFocussed());
	return false;
}


bool DialogTabOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestDialog*	pcDialog;

	pcDialog = (CTestDialog*)pvContext;
	if (iFrame == 0)
	{
		//Not in a dialog: tab doesn't move the keys around the main window.
		AssertFalse(pWindow->IsModal());
		pcDialog->pOwnerOther = OTMalloc<CCheckBox>(pWindow, CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow)), "Other");
		pcDialog->pOwnerGrid = OTMalloc<CGridContainer>(pWindow);
		pWindow->SetContainer(pcDialog->pOwnerGrid);
		pcDialog->pOwnerGrid->AddComponent(pcDialog->pOwnerOther, 0, 0, 1, 1, 1, 1);
		pWindow->Layout();
		pWindow->GetFocus()->SetFocus(pcDialog->pOwnerOther);
		pWindow->InputCommand(CIC_Tab, true);
		AssertTrue(pcDialog->pOwnerOther->IsFocussed());
		pcDialog->pDialog->ShowModal(pWindow);
		AssertFalse(pcDialog->pDialog->IsModal());
		return true;
	}
	return false;
}


void TestDialogTab(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		Ptr<CScriptFramesTick>		pDialogTick;
		CTestDialog					cDialog;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(DialogTabOwnerFrames, &cDialog);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Dialog Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pDialogTick = OTMalloc<CScriptFramesTick>(DialogTabFrames, &cDialog);
		cDialog.Init(pTestWindow, &pNativeFactory, pDialogTick);

		pTestWindow->Show();

		cDialog.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pDialogTick = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// The close button only closes a window its close approver lets close,
// as an editor that asks to save its changes first.
//
//////////////////////////////////////////////////////////////////////////
class CTestCloseApprover
{
public:
	bool	mbAllow;
	int		miAsked;

	bool Approve(void)
	{
		miAsked++;
		return mbAllow;
	}
};


void TestWindowCloseApprover(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>		pTestWindow;
		CPointer			pNull;
		CTestCloseApprover	cApprover;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 100, 50, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Close Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		AssertTrue(pTestWindow->ApproveClose());
		cApprover.mbAllow = false;
		cApprover.miAsked = 0;
		pTestWindow->SetCloseApprover(&cApprover, &CTestCloseApprover::Approve);
		AssertFalse(pTestWindow->ApproveClose());
		cApprover.mbAllow = true;
		AssertTrue(pTestWindow->ApproveClose());
		AssertInt(2, cApprover.miAsked);
		pTestWindow->ClearCloseApprover();
		cApprover.mbAllow = false;
		AssertTrue(pTestWindow->ApproveClose());
		AssertInt(2, cApprover.miAsked);

		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}

//////////////////////////////////////////////////////////////////////////
//
// A call posted to a window is made at its next tick, once however many
// times it was posted; one cancelled isn't made; one made can post
// another, made at the tick after.
//
//////////////////////////////////////////////////////////////////////////
class CTestPosted
{
public:
	int				miFirst;
	int				miSecond;
	CWindow*		mpcWindow;

	void First(void)
	{
		miFirst++;
		mpcWindow->Post(this, &CTestPosted::Second);
	}

	void Second(void)
	{
		miSecond++;
	}
};


class CTestPostCanceller
{
public:
	CWindow*		mpcWindow;
	CTestPosted*	mpcGoing;

	void Cancel(void)
	{
		//Frees what mpcGoing is, so to speak: its calls aren't to be made, those already in this batch too.
		mpcWindow->CancelPosted(mpcGoing);
	}
};


void TestWindowPost(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>		pTestWindow;
		CPointer			pNull;
		CTestPosted			cPosted;
		CTestPostCanceller	cCanceller;
		int64				iNow;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 100, 50, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Post Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cPosted.miFirst = 0;
		cPosted.miSecond = 0;
		cPosted.mpcWindow = &pTestWindow;

		pTestWindow->Post(&cPosted, &CTestPosted::First);
		pTestWindow->Post(&cPosted, &CTestPosted::First);
		AssertInt(0, cPosted.miFirst);
		pTestWindow->RunPosted();
		AssertInt(1, cPosted.miFirst);
		AssertInt(0, cPosted.miSecond);
		pTestWindow->RunPosted();
		AssertInt(1, cPosted.miSecond);
		pTestWindow->RunPosted();
		AssertInt(1, cPosted.miFirst);
		AssertInt(1, cPosted.miSecond);

		pTestWindow->Post(&cPosted, &CTestPosted::First);
		pTestWindow->CancelPosted(&cPosted);
		pTestWindow->RunPosted();
		AssertInt(1, cPosted.miFirst);

		//Posted for later, it's made once its time has come, and only once however often it was posted, at the earlier time.
		cPosted.miSecond = 0;
		iNow = GetDebugTickCount();
		pTestWindow->PostAfter(500, &cPosted, &CTestPosted::Second);
		pTestWindow->PostAfter(50, &cPosted, &CTestPosted::Second);
		AssertSize(1, pTestWindow->NumPosted());
		pTestWindow->RunPostedAt(iNow + 10);
		AssertInt(0, cPosted.miSecond);
		AssertSize(1, pTestWindow->NumPosted());
		pTestWindow->RunPostedAt(iNow + 1000);
		AssertInt(1, cPosted.miSecond);
		AssertSize(0, pTestWindow->NumPosted());
		pTestWindow->RunPostedAt(iNow + 2000);
		AssertInt(1, cPosted.miSecond);

		//Cancelled, it isn't made.
		pTestWindow->PostAfter(50, &cPosted, &CTestPosted::Second);
		pTestWindow->CancelPosted(&cPosted);
		AssertSize(0, pTestWindow->NumPosted());
		pTestWindow->RunPostedAt(iNow + 3000);
		AssertInt(1, cPosted.miSecond);

		//Cancelled by a call made before it in the same batch, it isn't made either (the batch was a
		//copy, which CancelPosted didn't see).
		cCanceller.mpcWindow = &pTestWindow;
		cCanceller.mpcGoing = &cPosted;
		pTestWindow->Post(&cCanceller, &CTestPostCanceller::Cancel);
		pTestWindow->Post(&cPosted, &CTestPosted::Second);
		pTestWindow->RunPosted();
		AssertInt(1, cPosted.miSecond);
		AssertSize(0, pTestWindow->NumPosted());

		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// While the platform drags or sizes the frame (WindowThreads.txt item
// A), the passes its loop runs tick the window but hold back the calls
// posted to it, a dialog say, until the drag ends.  A pass asked for
// from inside a pass isn't run.
//
//////////////////////////////////////////////////////////////////////////
class CTestMoveLoop
{
public:
	CTestPosted	cPosted;
	int32		iTicks;
	bool		bDone;
};


bool MoveLoopFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestMoveLoop*	pcTest;
	int32			iTicks;

	pcTest = (CTestMoveLoop*)pvContext;
	pcTest->iTicks++;
	if (iFrame == 0)
	{
		AssertFalse(pWindow->IsMoveLoopRunning());
		pWindow->Post(&pcTest->cPosted, &CTestPosted::Second);
		pWindow->MoveLoopStarted(pWindow->GetNativeWindow());
		AssertTrue(pWindow->IsMoveLoopRunning());
		return true;
	}
	else if (iFrame == 1)
	{
		AssertInt(0, pcTest->cPosted.miSecond);
		iTicks = pcTest->iTicks;
		pWindow->MoveLoopPass();
		AssertInt(iTicks, pcTest->iTicks);
		return true;
	}
	else if (iFrame == 2)
	{
		AssertInt(0, pcTest->cPosted.miSecond);
		pWindow->MoveLoopEnded();
		AssertFalse(pWindow->IsMoveLoopRunning());
		return true;
	}
	else if (iFrame == 3)
	{
		AssertInt(1, pcTest->cPosted.miSecond);
		pcTest->bDone = true;
	}
	return false;
}


void TestWindowMoveLoop(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CScriptFramesTick>	pTick;
		CPointer				pNull;
		CTestMoveLoop			cTest;

		cTest.cPosted.miFirst = 0;
		cTest.cPosted.miSecond = 0;
		cTest.iTicks = 0;
		cTest.bDone = false;
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 100, 50, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(MoveLoopFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Move Loop Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.cPosted.mpcWindow = &pTestWindow;

		pTestWindow->Show();
		AssertTrue(cTest.bDone);
		AssertInt(4, cTest.iTicks);

		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog's parts, to look at them without showing it.
//
//////////////////////////////////////////////////////////////////////////
class CTestDialogParts : public CDialog
{
CONSTRUCTABLE(CTestDialogParts);
DESTRUCTABLE(CTestDialogParts);
public:
	Ptr<CButton>	GetOK(void) { return mpOK; }
	Ptr<CButton>	GetCancel(void) { return mpCancel; }
	Ptr<CButton>	GetExtra(void) { return mpExtra; }
	bool			IsShown(Ptr<CButton> pButton) { return pButton->GetParent() == mpButtons; }
};


//////////////////////////////////////////////////////////////////////////
//
// A dialog's look, in the dark Jewel theme.
//
//////////////////////////////////////////////////////////////////////////
static void InitTestDialogLook(SDialogLook* psLook, Ptr<CWindowTheme> pTheme)
{
	psLook->Init(&pTheme, &pTheme->GetFont());
}


//////////////////////////////////////////////////////////////////////////
//
// Every button is at least the theme's dialog button width wide, or as
// wide as its caption.  The extra button goes before OK and closes the
// dialog as its caption; without Cancel, escape clicks OK.  Without OK
// there is no default button, until it has a caption again.
//
//////////////////////////////////////////////////////////////////////////
void TestDialogButtons(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		SDialogLook				sLook;
		Ptr<CTestDialogParts>	pDialog;
		CPointer				pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Dialog Owner", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&sLook, pTheme);

		pDialog = OTMallocHeldByRoot<CTestDialogParts>(pTestWindow, &sLook, "Buttons");
		AssertTrue(pDialog->IsShown(pDialog->GetOK()));
		AssertTrue(pDialog->IsShown(pDialog->GetCancel()));
		AssertTrue(pDialog->GetExtra().IsNull());
		AssertInt(pTheme->GetMetric(TM_DialogButtonWidth), pDialog->GetOK()->GetDesiredSize().x);
		AssertTrue(pDialog->GetCancel()->GetDesiredSize().x >= pTheme->GetMetric(TM_DialogButtonWidth));

		pDialog->SetOKCaption("Refactor Everything Now");
		AssertTrue(pDialog->GetOK()->GetDesiredSize().x > pTheme->GetMetric(TM_DialogButtonWidth));
		pDialog->SetOKCaption("Go");
		AssertInt(pTheme->GetMetric(TM_DialogButtonWidth), pDialog->GetOK()->GetDesiredSize().x);

		pDialog->AddExtraButton("Don't");
		AssertTrue(pDialog->IsShown(pDialog->GetExtra()));
		AssertInt(pTheme->GetMetric(TM_DialogButtonWidth), pDialog->GetExtra()->GetDesiredSize().x);
		pDialog->GetWindow()->SetWindowSize(400, 100);
		pDialog->GetWindow()->Layout();
		AssertTrue(pDialog->GetExtra()->GetPosition().x < pDialog->GetOK()->GetPosition().x);
		AssertTrue(pDialog->GetOK()->GetPosition().x < pDialog->GetCancel()->GetPosition().x);
		pDialog->GetExtra()->Click();
		AssertString("Don't", pDialog->GetClicked());

		pDialog->SetCancelCaption("Stop");
		pDialog->GetCancel()->Click();
		pDialog->SetExtraEnabled(false);
		pDialog->GetExtra()->Click();
		pDialog->SetOKEnabled(false);
		AssertFalse(pDialog->IsExtraEnabled());
		AssertFalse(pDialog->IsOKEnabled());
		pDialog->GetOK()->Click();
		pDialog->GetWindow()->InputCommand(CIC_Enter, true);
		AssertString("Stop", pDialog->GetClicked());
		pDialog->SetExtraEnabled(true);
		pDialog->GetExtra()->Click();
		AssertString("Don't", pDialog->GetClicked());
		pDialog->SetOKEnabled(true);
		AssertTrue(pDialog->IsOKEnabled());
		pDialog->GetOK()->Click();
		AssertString("OK", pDialog->GetClicked());

		pDialog->SetCancelCaption("Stop");
		AssertString("Stop", pDialog->GetCancel()->GetCaption());
		pDialog->GetCancel()->Click();
		AssertString("Stop", pDialog->GetClicked());

		pDialog->SetCancelCaption(NULL);
		AssertFalse(pDialog->IsShown(pDialog->GetCancel()));
		AssertTrue(pDialog->IsShown(pDialog->GetOK()));
		pDialog->GetWindow()->InputCommand(CIC_ClearSelection, true);
		AssertString("OK", pDialog->GetClicked());

		pDialog->SetCancelCaption("Cancel");
		pDialog->SetOKCaption(NULL);
		AssertFalse(pDialog->IsShown(pDialog->GetOK()));
		AssertTrue(pDialog->IsShown(pDialog->GetCancel()));
		AssertTrue(pDialog->GetWindow()->GetDefaultButton().IsNull());
		pDialog->GetWindow()->InputCommand(CIC_ClearSelection, true);
		AssertString("Cancel", pDialog->GetClicked());
		pDialog->SetOKCaption("Go");
		AssertTrue(pDialog->IsShown(pDialog->GetOK()));
		AssertTrue(pDialog->GetWindow()->GetDefaultButton() == pDialog->GetOK());
		pDialog->GetWindow()->Layout();
		AssertTrue(pDialog->GetOK()->GetPosition().x < pDialog->GetCancel()->GetPosition().x);

		ORoot()->Remove(pDialog);
		pDialog = NULL;
		sLook.Kill();
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A message dialog's parts, to look at them.
//
//////////////////////////////////////////////////////////////////////////
class CTestMessageDialogParts : public CMessageDialog
{
CONSTRUCTABLE(CTestMessageDialogParts);
DESTRUCTABLE(CTestMessageDialogParts);
public:
	Ptr<CScrollPane>	GetItemsPane(void) { return mpItemsPane; }
};


//////////////////////////////////////////////////////////////////////////
//
// A message dialog shown from its owner's tick and answered from its own.
//
//////////////////////////////////////////////////////////////////////////
class CTestMessageDialog
{
public:
	SDialogLook						sLook;
	Ptr<CWindowTheme>				pTheme;
	Ptr<CTestMessageDialogParts>	pMessage;
	const char*						szAnswer;  //What the dialog's tick closes it as.
	SInt32Vec2						sShownSize;

	void Answer(void)
	{
		sShownSize = pMessage->GetDialog()->GetWindow()->GetActualSize();
		pMessage->GetDialog()->Close(szAnswer);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The owner shows a three button question about two files, then a long
// list, and a dialog that only tells something.
//
//////////////////////////////////////////////////////////////////////////
bool MessageDialogOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestMessageDialog*	pcTest;
	char				szItem[16];
	int32				iRow;
	int					i;

	if (iFrame != 0)
	{
		return false;
	}
	pcTest = (CTestMessageDialog*)pvContext;

	//Save, Don't Save and Cancel; the extra button's answer.
	pcTest->pMessage = OTMallocHeldByRoot<CTestMessageDialogParts>(pWindow, &pcTest->sLook, "Save Changes", "Save changes to the following files?");
	pcTest->pMessage->AddItem("First.cpp");
	pcTest->pMessage->AddItem("Second.cpp");
	pcTest->pMessage->GetDialog()->SetOKCaption("Save");
	pcTest->pMessage->GetDialog()->AddExtraButton("Don't Save");
	pcTest->pMessage->GetDialog()->SetTicker(pcTest, &CTestMessageDialog::Answer);
	pcTest->szAnswer = "Don't Save";
	AssertFalse(pcTest->pMessage->Show());
	AssertString("Don't Save", pcTest->pMessage->GetClicked());
	AssertTrue(pcTest->sShownSize.x >= pcTest->pTheme->GetMetric(TM_DialogMinWidth));
	iRow = pcTest->pMessage->GetItemsPane()->GetDesiredSize().y;

	//A long list shows the most it can and scrolls.
	ORoot()->Remove(pcTest->pMessage);
	pcTest->pMessage = OTMallocHeldByRoot<CTestMessageDialogParts>(pWindow, &pcTest->sLook, "Files", "These files:\nare many.");
	for (i = 0; i < MESSAGE_DIALOG_MAX_ITEMS + 5; i++)
	{
		sprintf(szItem, "File%d.cpp", i);
		pcTest->pMessage->AddItem(szItem);
	}
	AssertTrue(pcTest->pMessage->GetItemsPane()->GetDesiredSize().y < iRow * (MESSAGE_DIALOG_MAX_ITEMS + 5) / 2);
	pcTest->pMessage->GetDialog()->SetTicker(pcTest, &CTestMessageDialog::Answer);
	pcTest->szAnswer = "OK";
	AssertTrue(pcTest->pMessage->Show());

	//Only OK, no list.
	ORoot()->Remove(pcTest->pMessage);
	pcTest->pMessage = OTMallocHeldByRoot<CTestMessageDialogParts>(pWindow, &pcTest->sLook, "Note", "Nothing to do.");
	pcTest->pMessage->GetDialog()->SetCancelCaption(NULL);
	AssertTrue(pcTest->pMessage->GetItemsPane().IsNull());
	pcTest->pMessage->GetDialog()->SetTicker(pcTest, &CTestMessageDialog::Answer);
	AssertTrue(pcTest->pMessage->Show());
	AssertTrue(pcTest->sShownSize.x == pcTest->pTheme->GetMetric(TM_DialogMinWidth));
	ORoot()->Remove(pcTest->pMessage);
	pcTest->pMessage = NULL;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMessageDialog(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		CTestMessageDialog			cTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(MessageDialogOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Message Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&cTest.sLook, cTest.pTheme);

		pTestWindow->Show();

		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A progress dialog shown from its owner's tick, and the work it shows:
// done after a few of the dialog's ticks, or never.
//
//////////////////////////////////////////////////////////////////////////
class CTestProgressDialog
{
public:
	SDialogLook				sLook;
	Ptr<CWindowTheme>		pTheme;
	Ptr<CProgressDialog>	pProgress;
	int32					iTicks;  //Of the dialog showing.
	int32					iWork;  //The ticks the work takes.
	int32					iCancel;  //The tick escape is pressed at, 0 for never.
	float					fHalfway;  //The bar when half the work was done.

	void Tick(void)
	{
		char	szText[32];

		iTicks++;
		sprintf(szText, "Step %d of %d", (int)iTicks, (int)iWork);
		pProgress->SetText(szText);
		pProgress->SetProgress(iTicks, iWork);
		if (iTicks * 2 == iWork)
		{
			fHalfway = pProgress->GetFraction();
		}
		if (iTicks == iCancel)
		{
			pProgress->GetDialog()->GetWindow()->InputCommand(CIC_ClearSelection, true);
		}
		else if (iTicks == iWork)
		{
			pProgress->Finish();
		}
	}

	bool Show(Ptr<CWindow> pOwner, int32 iWorkTicks, int32 iCancelTick)
	{
		iTicks = 0;
		iWork = iWorkTicks;
		iCancel = iCancelTick;
		fHalfway = 0.0f;
		if (pProgress.IsNotNull())
		{
			ORoot()->Remove(pProgress);
		}
		pProgress = OTMallocHeldByRoot<CProgressDialog>(pOwner, &sLook, "Working", "Starting");
		pProgress->SetTicker(this, &CTestProgressDialog::Tick);
		return pProgress->Show();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The owner shows work that finishes, which closes the dialog by itself,
// and work that escape cancels first.
//
//////////////////////////////////////////////////////////////////////////
bool ProgressDialogOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestProgressDialog*	pcTest;

	if (iFrame != 0)
	{
		return false;
	}
	pcTest = (CTestProgressDialog*)pvContext;

	//Ticked until the work is done: only Cancel to click, and nothing for enter.
	AssertTrue(pcTest->Show(pWindow, 6, 0));
	AssertInt(6, pcTest->iTicks);
	AssertString("OK", pcTest->pProgress->GetDialog()->GetClicked());
	AssertString("Step 6 of 6", pcTest->pProgress->GetText());
	AssertFloat(0.5f, pcTest->fHalfway, 3);
	AssertFloat(1.0f, pcTest->pProgress->GetFraction(), 3);
	AssertTrue(pcTest->pProgress->GetDialog()->GetWindow()->GetDefaultButton().IsNull());
	AssertTrue(pcTest->pProgress->GetDialog()->GetWindow()->GetCancelButton().IsNotNull());

	//Cancelled before it's done: the dialog closes then, the work no further on.
	AssertFalse(pcTest->Show(pWindow, 6, 2));
	AssertInt(2, pcTest->iTicks);
	AssertString("Cancel", pcTest->pProgress->GetDialog()->GetClicked());
	AssertString("Step 2 of 6", pcTest->pProgress->GetText());

	ORoot()->Remove(pcTest->pProgress);
	pcTest->pProgress = NULL;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgressDialog(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		CTestProgressDialog			cTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(ProgressDialogOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Progress Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&cTest.sLook, cTest.pTheme);

		pTestWindow->Show();

		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Dialogs shown from the owner's tick (a script's), from a call posted
// to it, from a dialog's ticker and from a button's click (an input
// listener).  Each closes itself at its first tick.
//
//////////////////////////////////////////////////////////////////////////
class CTestShownFrom
{
public:
	SDialogLook			sLook;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CDialog>		pDialog;
	Ptr<CDialog>		pOuter;  //Its ticker shows pInner over it.
	Ptr<CDialog>		pInner;
	Ptr<CButton>		pButton;
	int32				iShown;

	void ShowDialog(void) { pDialog->Show(); }
	void CloseDialog(void) { iShown++; pDialog->Close("OK"); }
	void ButtonClicked(CButton* pcButton) { ShowDialog(); }
	void OuterTicked(void) { pOuter->ClearTicker(); pInner->Show(); pOuter->Close("OK"); }
	void InnerTicked(void) { iShown++; pInner->Close("OK"); }
};


//////////////////////////////////////////////////////////////////////////
//
// What fCall logs while the logger is captured, in szDest.
//
//////////////////////////////////////////////////////////////////////////
static void CaptureShownLog(Ptr<CWindow> pWindow, CTestShownFrom* pcTest, void (*fCall)(Ptr<CWindow>, CTestShownFrom*), char* szDest, size uiSize)
{
	CMemoryFile		cMemory;
	CFileBasic		cBasicMemory;
	SLogConfig		sLogConfig;

	memset(szDest, 0, uiSize);
	sLogConfig = gcLogger.SetSilent();
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);
	fCall(pWindow, pcTest);
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sLogConfig);

	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	if (cBasicMemory.Size() > 0)
	{
		cBasicMemory.ReadStringChars(szDest, (int)((cBasicMemory.Size() < (filePos)uiSize - 1) ? cBasicMemory.Size() : (filePos)uiSize - 1));
	}
	cMemory.Close();
	cBasicMemory.Kill();
	cMemory.Kill();
}


static void ShowFromTick(Ptr<CWindow> pWindow, CTestShownFrom* pcTest) { pcTest->ShowDialog(); }
static void ShowFromPost(Ptr<CWindow> pWindow, CTestShownFrom* pcTest) { pWindow->Post(pcTest, &CTestShownFrom::ShowDialog); pWindow->RunPosted(); }
static void ShowFromTicker(Ptr<CWindow> pWindow, CTestShownFrom* pcTest) { pcTest->pOuter->Show(); }
static void ShowFromInput(Ptr<CWindow> pWindow, CTestShownFrom* pcTest) { MoveTo(pWindow, ComponentCentre(pcTest->pButton)); Click(pWindow); }


//////////////////////////////////////////////////////////////////////////
//
// The owner's one frame: each way of showing a dialog, the log captured.
//
//////////////////////////////////////////////////////////////////////////
bool ShownFromOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestShownFrom*	pcTest;
	char			szLog[1024];

	pcTest = (CTestShownFrom*)pvContext;
	AssertFalse(pWindow->IsHandlingInput());
	pWindow->Layout();

	CaptureShownLog(pWindow, pcTest, ShowFromTick, szLog, sizeof(szLog));
	AssertInt(1, pcTest->iShown);
	AssertString("", szLog);

	CaptureShownLog(pWindow, pcTest, ShowFromPost, szLog, sizeof(szLog));
	AssertInt(2, pcTest->iShown);
	AssertString("", szLog);

	CaptureShownLog(pWindow, pcTest, ShowFromTicker, szLog, sizeof(szLog));
	AssertInt(3, pcTest->iShown);
	AssertTrue(strstr(szLog, "The dialog [Inner] was shown from a tick of [Outer]") != NULL);

	CaptureShownLog(pWindow, pcTest, ShowFromInput, szLog, sizeof(szLog));
	AssertInt(4, pcTest->iShown);
	AssertTrue(strstr(szLog, "The dialog [Shown From Input] was shown from input to [Shown From Owner]") != NULL);
	AssertFalse(pWindow->IsHandlingInput());
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog shown while its owner is handling input or ticking says so in
// the log (CWindow::ShowModal): from a button's click and from a
// dialog's ticker it does; from a posted call or a script's tick, a
// test's, it doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestDialogShownFromInput(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		Ptr<CGridContainer>			pGrid;
		CTestShownFrom				cTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(ShownFromOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Shown From Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&cTest.sLook, cTest.pTheme);
		cTest.iShown = 0;

		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pTestWindow->SetContainer(pGrid);
		cTest.pButton = OTMalloc<CButton>(pTestWindow, cTest.pTheme, "Show");
		cTest.pButton->GetClickEvent()->Add(&cTest, &CTestShownFrom::ButtonClicked);
		pGrid->AddComponent(cTest.pButton, 0, 0, 1, 1, 1, 1);

		cTest.pDialog = OTMallocHeldByRoot<CDialog>(pTestWindow, &cTest.sLook, "Shown From Input");
		cTest.pDialog->SetTicker(&cTest, &CTestShownFrom::CloseDialog);
		cTest.pOuter = OTMallocHeldByRoot<CDialog>(pTestWindow, &cTest.sLook, "Outer");
		cTest.pOuter->SetTicker(&cTest, &CTestShownFrom::OuterTicked);
		cTest.pInner = OTMallocHeldByRoot<CDialog>(pTestWindow, &cTest.sLook, "Inner");
		cTest.pInner->SetOwner(cTest.pOuter->GetWindow());
		cTest.pInner->SetTicker(&cTest, &CTestShownFrom::InnerTicked);

		pTestWindow->Show();
		AssertInt(4, cTest.iShown);

		cTest.pButton->GetClickEvent()->Remove(&cTest);
		cTest.pDialog->ClearTicker();
		cTest.pInner->ClearTicker();
		ORoot()->Remove(cTest.pDialog);
		ORoot()->Remove(cTest.pOuter);
		ORoot()->Remove(cTest.pInner);
		cTest.pDialog = NULL;
		cTest.pOuter = NULL;
		cTest.pInner = NULL;
		cTest.pButton = NULL;
		pGrid = NULL;
		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A look's watcher, which logs what it is told, and two dialogs made with
// the look: the outer's ticker posts the inner's showing over it, and
// each closes itself at its first tick.
//
//////////////////////////////////////////////////////////////////////////
class CTestWatched : public CDialogWatcher
{
public:
	SDialogLook			sLook;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CDialog>		pOuter;
	Ptr<CDialog>		pInner;
	CChars				szLog;

	void WatchDialog(Ptr<CDialog> pDialog) override { szLog.Append("watch ")->Append(pDialog->GetWindow()->GetWindowTitle())->Append(", "); }
	void StopWatchingDialog(void) override { szLog.Append("stop, "); }
	void OuterTicked(void) { pOuter->ClearTicker(); pOuter->GetWindow()->Post(this, &CTestWatched::ShowInner); }
	void ShowInner(void) { pInner->Show(); szLog.Append("close Outer, "); pOuter->Close("OK"); }
	void InnerTicked(void) { pInner->ClearTicker(); szLog.Append("close Inner, "); pInner->Close("OK"); }
};


bool WatchedOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestWatched*	pcTest;

	pcTest = (CTestWatched*)pvContext;
	pWindow->Layout();
	pcTest->pOuter->Show();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog's look's watcher is told of each dialog made with it just
// before it is shown and once it has closed (CDialog::Show), a dialog
// shown over another between the other's two calls.  A look made by Init
// has none.
//
//////////////////////////////////////////////////////////////////////////
void TestDialogWatched(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		CTestWatched				cTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(WatchedOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Watched Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&cTest.sLook, cTest.pTheme);
		AssertNull(cTest.sLook.pcWatcher);
		cTest.sLook.pcWatcher = &cTest;
		cTest.szLog.Init();

		cTest.pOuter = OTMallocHeldByRoot<CDialog>(pTestWindow, &cTest.sLook, "Outer");
		cTest.pOuter->SetTicker(&cTest, &CTestWatched::OuterTicked);
		cTest.pInner = OTMallocHeldByRoot<CDialog>(pTestWindow, &cTest.sLook, "Inner");
		cTest.pInner->SetOwner(cTest.pOuter->GetWindow());
		cTest.pInner->SetTicker(&cTest, &CTestWatched::InnerTicked);

		pTestWindow->Show();
		AssertString("watch Outer, watch Inner, close Inner, stop, close Outer, stop, ", cTest.szLog.Text());

		cTest.szLog.Kill();
		ORoot()->Remove(cTest.pOuter);
		ORoot()->Remove(cTest.pInner);
		cTest.pOuter = NULL;
		cTest.pInner = NULL;
		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog laid out anew while it is shown: rows added, then the form
// emptied and made again, each followed by Fit.
//
//////////////////////////////////////////////////////////////////////////
class CTestDialogFit
{
public:
	SDialogLook			sLook;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CDialog>		pDialog;
	Ptr<CTextField>		pRefilled;
	int					iStep;
	SInt32Vec2			sFirst;
	SInt32Vec2			sGrown;
	SInt32Vec2			sShrunk;
	SInt32Vec2			sCentre;
	SInt32Vec2			sGrownCentre;
	int32				iRefilledRow;

	SInt32Vec2 Centre(void)
	{
		CInt32Rect	cRect;
		SInt32Vec2	sCentre;

		pDialog->GetWindow()->GetScreenRectangle(&cRect);
		sCentre.Init(cRect.GetLeft() + cRect.GetWidth() / 2, cRect.GetTop() + cRect.GetHeight() / 2);
		return sCentre;
	}

	//A step a tick, so each size is measured once the dialog has been laid out at it.
	void Tick(void)
	{
		int		i;

		if (iStep == 0)
		{
			sFirst = pDialog->GetWindow()->GetActualSize();
			sCentre = Centre();
			for (i = 0; i < 4; i++)
			{
				pDialog->AddTextField("More", "");
			}
			pDialog->Fit();
		}
		else if (iStep == 2)
		{
			sGrown = pDialog->GetWindow()->GetActualSize();
			sGrownCentre = Centre();
			pDialog->GetForm()->RemoveAllRows();
			pDialog->AddDivider("Again");
			pRefilled = pDialog->AddTextField("Only", "");
			iRefilledRow = pDialog->GetForm()->NumRows();
			pDialog->Fit(sFirst.x + 40);
		}
		else if (iStep == 4)
		{
			sShrunk = pDialog->GetWindow()->GetActualSize();
			pDialog->Close("OK");
		}
		iStep++;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Fit makes a shown dialog the size Show() would give it now, centred
// where it was, or keeps a width it is given; before it is shown it does
// nothing.  RemoveAllRows leaves a form as if it were new.
//
//////////////////////////////////////////////////////////////////////////
bool DialogFitOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestDialogFit*	pcTest;

	if (iFrame != 0)
	{
		return false;
	}
	pcTest = (CTestDialogFit*)pvContext;
	pcTest->pDialog = OTMallocHeldByRoot<CDialog>(pWindow, &pcTest->sLook, "Fit");
	pcTest->pDialog->AddTextField("First", "");
	pcTest->pDialog->Fit();
	AssertFalse(pcTest->pDialog->GetWindow()->IsShown());
	pcTest->pDialog->SetTicker(pcTest, &CTestDialogFit::Tick);
	pcTest->iStep = 0;
	AssertTrue(pcTest->pDialog->Show());

	AssertTrue(pcTest->sGrown.y > pcTest->sFirst.y);
	AssertInt(pcTest->sFirst.x, pcTest->sGrown.x);
	AssertTrue(abs(pcTest->sGrownCentre.x - pcTest->sCentre.x) <= 1);
	AssertTrue(abs(pcTest->sGrownCentre.y - pcTest->sCentre.y) <= 1);
	AssertTrue(pcTest->sShrunk.y < pcTest->sGrown.y);
	AssertInt(pcTest->sFirst.x + 40, pcTest->sShrunk.x);
	AssertInt(2, pcTest->iRefilledRow);
	AssertTrue(pcTest->pDialog->GetForm()->GetFirstEditor() == pcTest->pRefilled);
	ORoot()->Remove(pcTest->pDialog);
	pcTest->pDialog = NULL;
	pcTest->pRefilled = NULL;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDialogFit(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CScriptFramesTick>	pTick;
		CTestDialogFit			cTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 800, 600, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(DialogFitOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Fit Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		InitTestDialogLook(&cTest.sLook, cTest.pTheme);

		pTestWindow->Show();

		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDialog(void)
{
	BeginTests();
	ObjectsInit();

	TestDialogModal();
	TestDialogTab();
	TestDialogButtons();
	TestMessageDialog();
	TestProgressDialog();
	TestWindowCloseApprover();
	TestWindowPost();
	TestWindowMoveLoop();
	TestDialogShownFromInput();
	TestDialogWatched();
	TestDialogFit();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


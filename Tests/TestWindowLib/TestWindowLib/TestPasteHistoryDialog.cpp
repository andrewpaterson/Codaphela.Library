#include "BaseLib/GlobalMemoryAllocator.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/Clipboard.h"
#include "WindowLib/PasteHistoryDialog.h"
#include "WindowLib/TextField.h"
#include "TestWindow.h"
#include "ScriptFramesTick.h"
#include "TestMenu.h"


//////////////////////////////////////////////////////////////////////////
//
// What the list's rows show, as "row text|row text".
//
//////////////////////////////////////////////////////////////////////////
static char* PrintPasteHistoryRows(Ptr<CPasteHistoryDialog> pDialog, CChars* psz)
{
	int32	i;

	psz->Clear();
	for (i = 0; i < pDialog->GetList()->NumRows(); i++)
	{
		psz->Append(i > 0 ? "|" : "");
		pDialog->GetRowText(i, psz);
	}
	return psz->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Choose Content to Paste lists the history newest first, each entry's
// start on one line, and previews what is selected.  Enter chooses it,
// several rows together in the list's order; Delete takes entries out of
// the history.  Typing filters the list, escape clearing it first, and
// 1 to 9 choose a row when nothing is typed.
//
//////////////////////////////////////////////////////////////////////////
void TestPasteHistoryDialogChoose(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		SDialogLook					sLook;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CPasteHistoryDialog>	pDialog;
		Ptr<CWindow>				pDialogWindow;
		Ptr<CClipboardHistory>		pHistory;
		CChars						sz;
		CChars						szLong;
		size						i;

		sz.Init();
		cWindow.Init("Paste History Owner", 300, 200, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR));
		pTestWindow = cWindow.pWindow;
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		sLook.Init(&pTheme, &pTheme->GetFont());
		pDialog = OTMallocHeldByRoot<CPasteHistoryDialog>(pTestWindow, &sLook, pTheme->GetFont());
		pDialogWindow = pDialog->GetDialog()->GetWindow();

		//A long entry, one of several lines, and two plain ones; "second" is the newest.
		szLong.Init();
		for (i = 0; i < 30; i++)
		{
			szLong.Append("abcde");
		}
		pHistory = pTestWindow->GetClipboard()->GetHistory();
		pHistory->Add(szLong.Text());
		pHistory->Add("  int x;\n\tint y;\n");
		pHistory->Add("first");
		pHistory->Add("second");

		//Nothing to choose from: not shown.
		AssertFalse(pDialog->ChooseContent(pTestWindow, Ptr<CClipboardHistory>(), &sz));

		pDialog->Start(pHistory);
		AssertInt(4, pDialog->GetList()->NumRows());
		PrintPasteHistoryRows(pDialog, &sz);
		AssertTrue(sz.StartsWith("second|first|int x; int y;|abcdeabcde"));
		AssertTrue(sz.EndsWith("abcde..."));
		AssertSize(strlen("second|first|int x; int y;|") + PASTE_HISTORY_ROW_CHARACTERS + 3, sz.Length());
		AssertInt(0, pDialog->GetList()->GetSelected());
		AssertString("second", pDialog->GetPreview()->GetText());
		AssertFalse(pDialog->IsChosen());

		//The list has the keys: down previews the next, whole.
		pDialogWindow->GetFocus()->SetFocus(pDialog->GetList());
		pDialogWindow->InputCommand(CIC_Down, true);
		pDialogWindow->InputCommand(CIC_Down, true);
		AssertInt(2, pDialog->GetList()->GetSelected());
		AssertString("  int x;\n\tint y;\n", pDialog->GetPreview()->GetText());

		//Enter chooses it.
		pDialogWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pDialog->IsChosen());
		AssertString("  int x;\n\tint y;\n", pDialog->GetChosen());

		//Several rows: what would be pasted is previewed, their texts in the list's order with a line feed between.
		pDialog->Start(pHistory);
		AssertFalse(pDialog->IsChosen());
		pDialogWindow->InputCommand(CIC_Down, true);
		pDialogWindow->InputCommand(CIC_SelectUp, true);
		AssertInt(2, pDialog->GetList()->NumSelected());
		AssertInt(0, pDialog->GetList()->GetSelected());
		AssertString("second\nfirst", pDialog->GetPreview()->GetText());
		AssertTrue(pDialog->Approve());
		AssertString("second\nfirst", pDialog->GetChosen());

		//What is typed filters the list, case not mattering, and shows over it; the first row left is selected.
		pDialog->Start(pHistory);
		pDialogWindow->SetWindowSize(600, 400);
		pDialogWindow->Layout();
		AssertString("", pDialog->GetFilter());
		AssertInt(0, pDialog->GetFilterLabel()->GetActualSize().y);
		pDialogWindow->InputPrintable('i', true);
		pDialogWindow->InputPrintable('N', true);
		AssertString("iN", pDialog->GetFilter());
		AssertString("Search for: iN", pDialog->GetFilterLabel()->GetText());
		pDialogWindow->Layout();
		AssertTrue(pDialog->GetFilterLabel()->GetActualSize().y > 0);
		AssertString("int x; int y;", PrintPasteHistoryRows(pDialog, &sz));
		AssertSize(2, pDialog->GetRowEntry(0));
		AssertInt(0, pDialog->GetList()->GetSelected());
		AssertString("  int x;\n\tint y;\n", pDialog->GetPreview()->GetText());

		//Backspace takes a character off; a digit typed after something is part of the filter.
		pDialogWindow->InputCommand(CIC_Backspace, true);
		AssertString("i", pDialog->GetFilter());
		AssertString("first|int x; int y;", PrintPasteHistoryRows(pDialog, &sz));
		pDialogWindow->InputPrintable('1', true);
		AssertString("i1", pDialog->GetFilter());
		AssertInt(0, pDialog->GetList()->NumRows());
		AssertFalse(pDialog->Approve());
		AssertFalse(pDialog->IsChosen());
		pDialogWindow->InputCommand(CIC_Backspace, true);

		//Enter chooses from what is listed.
		pDialogWindow->InputCommand(CIC_Down, true);
		pDialogWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pDialog->IsChosen());
		AssertString("  int x;\n\tint y;\n", pDialog->GetChosen());

		//Escape clears what was typed, and only with nothing typed cancels the dialog.
		pDialog->Start(pHistory);
		pDialogWindow->InputPrintable('f', true);
		AssertInt(1, pDialog->GetList()->NumRows());
		pDialog->GetDialog()->Close("");
		pDialogWindow->InputCommand(CIC_ClearSelection, true);
		AssertString("", pDialog->GetFilter());
		AssertInt(4, pDialog->GetList()->NumRows());
		AssertString("", pDialog->GetDialog()->GetClicked());
		pDialogWindow->Layout();
		AssertInt(0, pDialog->GetFilterLabel()->GetActualSize().y);
		pDialogWindow->InputCommand(CIC_ClearSelection, true);
		AssertString("Cancel", pDialog->GetDialog()->GetClicked());
		AssertFalse(pDialog->IsChosen());

		//With nothing typed, 1 to 9 chooses that row at once; a digit past the rows does nothing.
		pDialog->Start(pHistory);
		pDialogWindow->InputPrintable('9', true);
		AssertFalse(pDialog->IsChosen());
		AssertString("", pDialog->GetFilter());
		pDialogWindow->InputPrintable('2', true);
		AssertTrue(pDialog->IsChosen());
		AssertString("first", pDialog->GetChosen());

		//Delete takes the selected entries out of the history; the row that comes up to their place is selected.
		pDialog->Start(pHistory);
		pDialogWindow->InputCommand(CIC_Down, true);
		pDialogWindow->InputCommand(CIC_SelectDown, true);
		pDialogWindow->InputCommand(CIC_Delete, true);
		AssertSize(2, pHistory->NumEntries());
		AssertString("second", pHistory->GetText(0));
		AssertString(szLong.Text(), pHistory->GetText(1));
		AssertInt(2, pDialog->GetList()->NumRows());
		AssertInt(1, pDialog->GetList()->GetSelected());
		AssertString(szLong.Text(), pDialog->GetPreview()->GetText());
		pDialogWindow->InputCommand(CIC_SelectAll, true);
		pDialogWindow->InputCommand(CIC_Delete, true);
		AssertSize(0, pHistory->NumEntries());
		AssertInt(0, pDialog->GetList()->NumRows());
		AssertString("", pDialog->GetPreview()->GetText());

		//Nothing selected, nothing chosen: the dialog would stay open.
		AssertFalse(pDialog->Approve());
		AssertFalse(pDialog->IsChosen());

		szLong.Kill();
		sz.Kill();
		pHistory = NULL;
		ORoot()->Remove(pDialog);
		pDialog = NULL;
		pDialogWindow = NULL;
		sLook.Kill();
		pTheme = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A form with a text field, shown over the test's window, whose field
// pastes from the history: the chooser is shown over the form.
//
//////////////////////////////////////////////////////////////////////////
class CTestPasteOverDialog
{
public:
	SDialogLook					sLook;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CWindow>				pOwner;
	Ptr<CDialog>				pForm;
	Ptr<CTextField>				pField;
	Ptr<CPasteHistoryDialog>	pChooser;
	int32						iFormTicks;
	int32						iChooserTicks;
	CChars						szPasted;

	//The form's first tick copies the field's text, which is all selected, and asks to paste from the history; the
	//chooser is shown before its second, which reads what was pasted and closes the form.
	void FormTick(void)
	{
		iFormTicks++;
		if (iFormTicks == 1)
		{
			AssertTrue(pForm->GetWindow()->GetFocus()->GetFocussedComponent() == pField);
			pForm->GetWindow()->InputCommand(CIC_Copy, true);
			AssertString("form text", pOwner->GetClipboard()->GetHistory()->GetText(0));
			AssertTrue(pForm->GetWindow()->GetClipboard()->GetHistory() == pOwner->GetClipboard()->GetHistory());
			pForm->GetWindow()->InputCommand(CIC_PasteFromHistory, true);
			AssertSize(1, pForm->GetWindow()->NumPosted());
			pForm->GetWindow()->RequestTick(0);
		}
		else
		{
			szPasted.Set(pField->GetText());
			pForm->Close("OK");
		}
	}

	//The chooser's first tick chooses its second row.
	void ChooserTick(void)
	{
		iChooserTicks++;
		AssertInt(2, pChooser->GetList()->NumRows());
		pChooser->GetDialog()->GetWindow()->InputPrintable('2', true);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PasteOverDialogOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CTestPasteOverDialog*	pcTest;

	if (iFrame != 0)
	{
		return false;
	}
	pcTest = (CTestPasteOverDialog*)pvContext;
	pWindow->GetClipboard()->SetText("owner text");
	pcTest->pChooser = OTMallocHeldByRoot<CPasteHistoryDialog>(pWindow, &pcTest->sLook, pcTest->pTheme->GetFont());
	pcTest->pChooser->GetDialog()->SetTicker(pcTest, &CTestPasteOverDialog::ChooserTick);
	pWindow->GetClipboard()->GetHistory()->SetChooser(&pcTest->pChooser);

	pcTest->pForm = OTMallocHeldByRoot<CDialog>(pWindow, &pcTest->sLook, "Form");
	pcTest->pField = pcTest->pForm->AddTextField("Name:", "form text");
	pcTest->pForm->SetTicker(pcTest, &CTestPasteOverDialog::FormTick);
	AssertTrue(pcTest->pForm->Show());

	//The chooser was shown once, over the form; what it chose replaced the field's selected text and is the newest.
	AssertInt(2, pcTest->iFormTicks);
	AssertInt(1, pcTest->iChooserTicks);
	AssertString("owner text", pcTest->szPasted.Text());
	AssertString("owner text", pWindow->GetClipboard()->GetHistory()->GetText(0));
	AssertString("form text", pWindow->GetClipboard()->GetHistory()->GetText(1));

	pWindow->GetClipboard()->GetHistory()->SetChooser(NULL);
	pcTest->pChooser->GetDialog()->ClearTicker();
	pcTest->pForm->ClearTicker();
	ORoot()->Remove(pcTest->pChooser);
	ORoot()->Remove(pcTest->pForm);
	pcTest->pChooser = NULL;
	pcTest->pField = NULL;
	pcTest->pForm = NULL;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Paste from History in a dialog's text field: the dialog shares its
// owner's history, and the chooser is shown over the dialog.
//
//////////////////////////////////////////////////////////////////////////
void TestPasteHistoryDialogOverDialog(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CScriptFramesTick>	pTick;
		CTestPasteOverDialog	cTest;

		cTest.iFormTicks = 0;
		cTest.iChooserTicks = 0;
		cTest.szPasted.Init();
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CScriptFramesTick>(PasteOverDialogOwnerFrames, &cTest);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Paste Owner", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		cTest.pOwner = pTestWindow;
		cTest.pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		cTest.sLook.Init(&cTest.pTheme, &cTest.pTheme->GetFont());

		pTestWindow->Show();

		cTest.szPasted.Kill();
		cTest.sLook.Kill();
		cTest.pTheme = NULL;
		cTest.pOwner = NULL;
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
void TestPasteHistoryDialog(void)
{
	BeginTests();
	ObjectsInit();

	TestPasteHistoryDialogChoose();
	TestPasteHistoryDialogOverDialog();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/GoToDialog.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"


Ptr<CFont>		GenerateMenuFont(Ptr<CWindow> pWindow);
Ptr<CFontFamily>	CreateMonoTextAreaFamily(float32 fDefaultPixelSize);


static const char*	gaszTestGoToClasses[] = { "CTextArea", "CTextField", "CTabbedContainer", "CListContainer", "CGoToDialog" };
static const char*	gaszTestGoToFiles[] = { "/Code/WindowLib/TextArea.cpp", "/Code/WindowLib/TextField.h", "/Code/BaseLib/TextFile.cpp" };


//////////////////////////////////////////////////////////////////////////
//
// Classes in tab 0, files in tab 1.
//
//////////////////////////////////////////////////////////////////////////
class CTestGoToSelected
{
public:
	CGoToDialog*	mpcDialog;
	int				miSelected;
	CChars			mszName;

	void Init(CGoToDialog* pcDialog) { mpcDialog = pcDialog; miSelected = 0; mszName.Init(); }
	void Kill(void) { mszName.Kill(); }
	void Selected(void)
	{
		miSelected++;
		mszName.Set(mpcDialog->GetSelectedItem() ? mpcDialog->GetSelectedItem()->szName.Text() : "");
	}
};


class CTestGoToSearcher : public CGoToSearcher
{
public:
	size	muiSearches;
	size	muiSelect;  //The row each search asks to be selected.

	void Open(void) {}

	void GoToSearch(size uiTab, CNameMatcher* pcMatcher, CGoToItems* pcDest) override
	{
		SNameMatch	sMatch;
		size		i;

		muiSearches++;
		pcDest->SetSelected(muiSelect);
		if (uiTab == 0)
		{
			for (i = 0; i < sizeof(gaszTestGoToClasses) / sizeof(char*); i++)
			{
				if (pcMatcher->Match(gaszTestGoToClasses[i], &sMatch))
				{
					pcDest->Add(gaszTestGoToClasses[i], "WindowLib", 0, i, &sMatch);
				}
			}
		}
		else
		{
			for (i = 0; i < sizeof(gaszTestGoToFiles) / sizeof(char*); i++)
			{
				if (pcMatcher->MatchPath(gaszTestGoToFiles[i], &sMatch))
				{
					pcDest->Add(strrchr(gaszTestGoToFiles[i], '/') + 1, gaszTestGoToFiles[i], 1, i, &sMatch);
				}
			}
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The results' names as "a,b,c".
//
//////////////////////////////////////////////////////////////////////////
static char* PrintGoToResults(Ptr<CGoToDialog> pDialog, CChars* pszDest)
{
	size	i;

	pszDest->Clear();
	for (i = 0; i < pDialog->NumResults(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(",");
		}
		pszDest->Append(pDialog->GetResult(i)->szName.Text());
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Typing finds and orders the results, the keys move through them and
// the tabs, and enter chooses, without the dialog being shown.
//
//////////////////////////////////////////////////////////////////////////
void TestGoToDialogSearch(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		SDialogLook					sLook;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CGoToDialog>			pDialog;
		Ptr<CWindow>				pDialogWindow;
		CTestGoToSearcher			cSearcher;
		Ptr<CCommandSet>			pCommands;
		CChars						szResults;
		CTestGoToSelected			cSelected;
		size						i;

		szResults.Init();
		cSearcher.muiSearches = 0;
		cSearcher.muiSelect = 0;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Go To Owner", &pNativeFactory, pTick, OMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		sLook.Init(&pTheme, &pTheme->GetFont());

		pDialog = OMalloc<CGoToDialog>(pTestWindow, &sLook, "Go to", &cSearcher, pTheme->GetFont());
		ORoot()->Add(pDialog);
		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("Go.Class", "Class...", "Control+N", Ptr<CImageCel>(), &cSearcher, &CTestGoToSearcher::Open);
		pCommands->Add("Go.File", "File...", "Control+Shift+N", Ptr<CImageCel>(), &cSearcher, &CTestGoToSearcher::Open)->AddKeys("Control+Alt+Shift+N");
		AssertSize(0, pDialog->AddTab("Classes", pCommands->Find("Go.Class")));
		AssertSize(1, pDialog->AddTab("Files", pCommands->Find("Go.File")));
		pDialogWindow = pDialog->GetDialog()->GetWindow();

		//Started on Classes with what was typed last, selected; everything it matches is found, the best first.
		pDialog->Start(0, "ta");
		AssertSize(0, pDialog->GetTab());
		AssertString("CTabbedContainer,CTextArea", PrintGoToResults(pDialog, &szResults));
		AssertInt(0, pDialog->GetSelected());
		AssertInt(2, pDialog->GetList()->NumRows());

		//Typing replaces the selected text, and searches as it goes.
		pDialogWindow->GetFocus()->SetFocus(pDialog->GetField());
		pDialogWindow->InputPrintable('C', true);
		pDialogWindow->InputPrintable('T', true);
		AssertString("CT", pDialog->GetPattern());
		AssertString("CTextArea,CTextField,CTabbedContainer,CGoToDialog", PrintGoToResults(pDialog, &szResults));
		pDialogWindow->InputPrintable('F', true);
		AssertString("CTextField", PrintGoToResults(pDialog, &szResults));
		pDialogWindow->InputCommand(CIC_Backspace, true);
		pDialogWindow->InputCommand(CIC_Backspace, true);
		pDialogWindow->InputCommand(CIC_Backspace, true);
		AssertSize(5, pDialog->NumResults());

		//Down and up move through them, going round at the ends.
		pDialogWindow->InputCommand(CIC_Down, true);
		AssertInt(1, pDialog->GetSelected());
		pDialogWindow->InputCommand(CIC_Up, true);
		pDialogWindow->InputCommand(CIC_Up, true);
		AssertInt(4, pDialog->GetSelected());
		pDialogWindow->InputCommand(CIC_Down, true);
		AssertInt(0, pDialog->GetSelected());

		//The searcher can ask for another row than the best to be selected; one past the results is the best.
		cSearcher.muiSelect = 1;
		pDialog->SetText("ta");
		AssertInt(1, pDialog->GetSelected());
		pDialog->SetText("CTF");
		AssertInt(0, pDialog->GetSelected());
		cSearcher.muiSelect = 0;
		pDialog->SetText("");
		AssertSize(5, pDialog->NumResults());

		//Tab goes to Files, the text kept; shift tab back.
		pDialog->SetText("tf");
		pDialogWindow->InputCommand(CIC_Tab, true);
		AssertSize(1, pDialog->GetTab());
		AssertString("tf", pDialog->GetPattern());
		AssertString("TextField.h,TextFile.cpp", PrintGoToResults(pDialog, &szResults));
		pDialog->SetText("wl/t");
		AssertString("TextField.h,TextArea.cpp", PrintGoToResults(pDialog, &szResults));
		pDialogWindow->InputCommand(CIC_BackTab, true);
		AssertSize(0, pDialog->GetTab());

		//The keys that open the dialog on a tab go to it while it is open, searching for the text typed; any of a
		//command's keys do, and other keys do nothing.
		pDialog->SetText("tf");
		AssertTrue(pDialogWindow->InputKeys("Control+Shift+N"));
		AssertSize(1, pDialog->GetTab());
		AssertString("tf", pDialog->GetPattern());
		AssertString("TextField.h,TextFile.cpp", PrintGoToResults(pDialog, &szResults));
		AssertTrue(pDialogWindow->GetFocus()->GetFocussedComponent() == pDialog->GetField());
		AssertTrue(pDialogWindow->InputKeys("Control+N"));
		AssertSize(0, pDialog->GetTab());
		AssertString("CTextField", PrintGoToResults(pDialog, &szResults));
		AssertTrue(pDialogWindow->InputKeys("Control+Alt+Shift+N"));
		AssertSize(1, pDialog->GetTab());
		AssertFalse(pDialogWindow->InputKeys("Control+B"));
		AssertSize(1, pDialog->GetTab());
		AssertTrue(pDialogWindow->InputKeys("Control+N"));

		//A line after the name.
		pDialog->SetText("CListContainer:42");
		AssertString("CListContainer", PrintGoToResults(pDialog, &szResults));
		AssertInt(42, pDialog->GetLine());
		pDialog->SetText("CListContainer:");
		AssertString("CListContainer", PrintGoToResults(pDialog, &szResults));
		AssertInt(-1, pDialog->GetLine());

		//Enter chooses the selected result.
		AssertTrue(pDialog->GetChosen() == NULL);
		pDialogWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pDialog->GetChosen() != NULL);
		AssertString("CListContainer", pDialog->GetChosen()->szName.Text());
		AssertSize(3, pDialog->GetChosen()->uiData);

		//Nothing matched, nothing chosen.
		pDialog->Start(0, "zzz");
		AssertSize(0, pDialog->NumResults());
		AssertFalse(pDialog->Approve());
		AssertTrue(pDialog->GetChosen() == NULL);

		//A double click on a result chooses it, as OK does.
		pDialog->Start(0, "CListContainer");
		pDialog->ResultActivated();
		AssertTrue(pDialog->GetChosen() != NULL);
		AssertString("CListContainer", pDialog->GetChosen()->szName.Text());

		//Only the best are listed.
		pDialog->Start(0, "");
		for (i = 0; i < pDialog->NumResults(); i++)
		{
			AssertTrue(pDialog->GetResult(i)->sMatch.uiNumRanges == 0);
		}
		AssertInt((int32)pDialog->NumResults(), pDialog->GetList()->NumRows());

		//The selected event is called as the results are found and as another is selected; the selected item is the
		//list's row's.
		cSelected.Init(&pDialog);
		pDialog->GetSelectedEvent()->Add(&cSelected, &CTestGoToSelected::Selected);
		pDialog->Start(0, "C");
		AssertTrue(cSelected.miSelected >= 1);
		AssertTrue(pDialog->GetSelectedItem() != NULL);
		AssertString(pDialog->GetResult(0)->szName.Text(), cSelected.mszName.Text());
		AssertTrue(pDialog->NumResults() >= 2);
		i = (size)cSelected.miSelected;
		pDialog->Down();
		AssertInt((int)i + 1, cSelected.miSelected);
		AssertString(pDialog->GetResult(1)->szName.Text(), cSelected.mszName.Text());
		pDialog->Start(0, "NothingIsNamedThis");
		AssertTrue(pDialog->GetSelectedItem() == NULL);
		AssertString("", cSelected.mszName.Text());
		pDialog->GetSelectedEvent()->Remove(&cSelected);
		cSelected.Kill();

		ORoot()->Remove(pDialog);
		pDialog = NULL;
		pDialogWindow = NULL;
		pCommands = NULL;
		sLook.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		szResults.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A Go to dialog with a preview has it under its results, and is that
// much taller.
//
//////////////////////////////////////////////////////////////////////////
void TestGoToDialogPreview(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		SDialogLook					sLook;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CGoToDialog>			pDialog;
		CTestGoToSearcher			cSearcher;

		cSearcher.muiSearches = 0;
		cSearcher.muiSelect = 0;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Go To Owner", &pNativeFactory, pTick, OMalloc<CClearCanvasDraw>(JEWEL_EDITOR), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		sLook.Init(&pTheme, &pTheme->GetFont());

		pDialog = OMalloc<CGoToDialog>(pTestWindow, &sLook, "Go to", &cSearcher, pTheme->GetFont());
		ORoot()->Add(pDialog);
		pDialog->AddTab("Classes");
		AssertTrue(pDialog->GetPreview().IsNull());
		pDialog->AddPreview(pTheme->GetFont(), CreateMonoTextAreaFamily(14.0f));
		AssertTrue(pDialog->GetPreview().IsNotNull());
		pDialog->AddPreview(pTheme->GetFont(), CreateMonoTextAreaFamily(14.0f));
		pDialog->Start(0, "List");
		AssertTrue(pDialog->NumResults() > 0);
		AssertInt(GO_TO_DIALOG_PREVIEW, pDialog->GetPreview()->GetDesiredSize().y);

		ORoot()->Remove(pDialog);
		pDialog = NULL;
		sLook.Kill();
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
void TestGoToDialog(void)
{
	BeginTests();
	ObjectsInit();

	TestGoToDialogSearch();
	TestGoToDialogPreview();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/Form.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/JewelTheme.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestMenu.h"


//////////////////////////////////////////////////////////////////////////
//
// A window holding a form, in the dark Jewel theme, laid out at a size.
//
//////////////////////////////////////////////////////////////////////////
class CTestFormWindow
{
public:
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CWindowTheme>			pTheme;
	SDialogLook					sLook;
	Ptr<CGridContainer>			pOuter;
	Ptr<CForm>					pForm;
	int32						iRowGap;
	int32						iLabelGap;

	void Init(void)
	{
		CPointer	pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 400, 300, (char*)NULL);
		pWindow = OTMallocHeldByRoot<CWindow>("Form Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));
		sLook.Init(&pTheme, &pTheme->GetFont());
		//The form at its own height at the top, as a dialog's is, with what is left under it.
		pOuter = OTMalloc<CGridContainer>(pWindow);
		pForm = OTMalloc<CForm>(pWindow, &sLook);
		pOuter->AddComponent(pForm, 0, 0, 1, 1, 1, 0);
		pOuter->AddComponent(Part(1, 1), 0, 1, 1, 1, 1, 1);
		pWindow->SetContainer(pOuter);
		pWindow->SetWindowSize(400, 300);
		iRowGap = pTheme->GetMetric(TM_DialogRowGap);
		iLabelGap = pTheme->GetMetric(TM_DialogLabelGap);
	}

	void Kill(void)
	{
		pForm = NULL;
		pOuter = NULL;
		sLook.Kill();
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pNativeFactory = NULL;
	}

	void Layout(void)
	{
		pWindow->Layout();
	}

	//How wide a form's label of szText is: its text and the gap.
	int32 LabelWidth(const char* szText)
	{
		return pForm->CreateLabel(szText, false)->GetRequiredSize().x + iLabelGap;
	}

	Ptr<CFillContainer> Part(int32 iWidth, int32 iHeight)
	{
		Ptr<CFillContainer>	pPart;

		pPart = OTMalloc<CFillContainer>(pWindow);
		pPart->SetDesiredSize(iWidth, iHeight);
		return pPart;
	}

	int32 Left(Ptr<CComponent> pComponent) { return pComponent->GetPosition().x - pForm->GetPosition().x; }
	int32 Top(Ptr<CComponent> pComponent) { return pComponent->GetPosition().y - pForm->GetPosition().y; }
	int32 Right(Ptr<CComponent> pComponent) { return Left(pComponent) + pComponent->GetActualSize().x; }
	int32 Width(void) { return pForm->GetActualSize().x; }
};


//////////////////////////////////////////////////////////////////////////
//
// Rows as a dialog's: every label as wide as the widest and the gap, the
// editors in the next column taking the rest, a check box and a line of
// text in the editors' column, an editor with no label across the form,
// TM_DialogRowGap between rows and none above the first.
//
//////////////////////////////////////////////////////////////////////////
void TestFormRows(void)
{
	CTestFormWindow		cTest;
	Ptr<CTextField>		pName;
	Ptr<CTextField>		pLonger;
	Ptr<CCheckBox>		pTick;
	Ptr<CLabel>			pText;
	Ptr<CFillContainer>	pAcross;
	int32				iColumn;
	int32				iStart;
	int32				iSize;
	int32				iRowStart;

	cTest.Init();
	pName = cTest.pForm->AddTextField("Name", "Clock");
	pLonger = cTest.pForm->AddTextField("Longer Name", "Tick");
	pTick = cTest.pForm->AddCheckBox("Inverse Out", false);
	pText = cTest.pForm->AddText("An error", true);
	pAcross = cTest.Part(-1, 20);
	AssertInt(4, cTest.pForm->AddRow(NULL, pAcross));
	AssertInt(5, cTest.pForm->NumRows());
	AssertTrue(cTest.pForm->GetFirstEditor() == pName);
	cTest.Layout();

	iColumn = cTest.LabelWidth("Longer Name");
	AssertInt(400, cTest.Width());
	AssertInt(iColumn, cTest.Left(pName));
	AssertInt(iColumn, cTest.Left(pLonger));
	AssertInt(iColumn, cTest.Left(pTick));
	AssertInt(iColumn, cTest.Left(pText));
	AssertInt(400, cTest.Right(pName));
	AssertInt(400, cTest.Right(pLonger));
	AssertInt(0, cTest.Left(pAcross));
	AssertInt(400, cTest.Right(pAcross));

	//Grid row 2r is row r's gap, 2r + 1 its pairs: none above the first, TM_DialogRowGap above the others.
	AssertTrue(cTest.pForm->GetTrackBounds(false, 1, &iRowStart, &iSize));
	AssertInt(cTest.pForm->GetPosition().y, iRowStart);
	AssertFalse(cTest.pForm->GetTrackBounds(false, 0, &iStart, &iSize) && (iSize != 0));
	AssertTrue(cTest.pForm->GetTrackBounds(false, 2, &iStart, &iSize));
	AssertInt(cTest.iRowGap, iSize);
	AssertTrue(cTest.pForm->GetTrackBounds(false, 8, &iStart, &iSize));
	AssertInt(cTest.iRowGap, iSize);
	AssertTrue(cTest.Top(pLonger) > cTest.Top(pName) + cTest.iRowGap);
	AssertTrue(cTest.Top(pAcross) > cTest.Top(pText));

	pName = NULL;
	pLonger = NULL;
	pTick = NULL;
	pText = NULL;
	pAcross = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// More pairs on a row: each after TM_DialogLabelGap, and each column of
// labels lined up down the form; a row of one unlabelled editor goes
// across every column.
//
//////////////////////////////////////////////////////////////////////////
void TestFormPairs(void)
{
	CTestFormWindow		cTest;
	Ptr<CFillContainer>	pA;
	Ptr<CFillContainer>	pB;
	Ptr<CFillContainer>	pC;
	Ptr<CFillContainer>	pD;
	Ptr<CFillContainer>	pE;
	Ptr<CFillContainer>	pAcross;
	int32				iRow;
	int32				iFirst;
	int32				iSecond;
	int32				iThird;

	cTest.Init();
	pA = cTest.Part(-1, 20);
	pB = cTest.Part(-1, 20);
	pC = cTest.Part(-1, 20);
	pD = cTest.Part(-1, 20);
	pE = cTest.Part(-1, 20);
	pAcross = cTest.Part(-1, 20);
	iRow = cTest.pForm->AddRow("A", pA);
	cTest.pForm->AddPair(iRow, "Bee", pB);
	cTest.pForm->AddPair(iRow, "C", pC);
	iRow = cTest.pForm->AddRow("Dee", pD);
	cTest.pForm->AddPair(iRow, "E", pE);
	cTest.pForm->AddRow(NULL, pAcross);
	cTest.Layout();

	iFirst = cTest.LabelWidth("Dee");
	iSecond = cTest.LabelWidth("Bee");
	iThird = cTest.LabelWidth("C");
	AssertInt(iFirst, cTest.Left(pA));
	AssertInt(iFirst, cTest.Left(pD));
	AssertInt(cTest.Right(pA) + cTest.iLabelGap + iSecond, cTest.Left(pB));
	AssertInt(cTest.Left(pB), cTest.Left(pE));
	AssertInt(cTest.Right(pB), cTest.Right(pE));
	AssertInt(cTest.Right(pB) + cTest.iLabelGap + iThird, cTest.Left(pC));
	AssertInt(400, cTest.Right(pC));
	AssertInt(0, cTest.Left(pAcross));
	AssertInt(400, cTest.Right(pAcross));

	pA = NULL;
	pB = NULL;
	pC = NULL;
	pD = NULL;
	pE = NULL;
	pAcross = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// Build Configurations' rows: every first label a width given, a right
// part TM_DialogLabelGap after the editor and as wide as it wants, an
// unlabelled editor with a right part in the first pair's columns, and
// across the form again once its right part is taken off.
//
//////////////////////////////////////////////////////////////////////////
void TestFormRightParts(void)
{
	CTestFormWindow		cTest;
	Ptr<CFillContainer>	pField;
	Ptr<CFillContainer>	pPlace;
	Ptr<CFillContainer>	pCheck;
	Ptr<CFillContainer>	pCheckPlace;
	int32				iRow;

	cTest.Init();
	cTest.pForm->SetLabelWidth(100);
	pField = cTest.Part(-1, 20);
	pPlace = cTest.Part(30, 20);
	pCheck = cTest.Part(-1, 20);
	pCheckPlace = cTest.Part(30, 20);
	iRow = cTest.pForm->AddRow("Opt", pField);
	cTest.pForm->AddPair(iRow, NULL, pPlace);
	iRow = cTest.pForm->AddRow(NULL, pCheck);
	cTest.pForm->AddPair(iRow, NULL, pCheckPlace);
	cTest.Layout();

	AssertInt(100, cTest.Left(pField));
	AssertInt(cTest.Right(pField) + cTest.iLabelGap, cTest.Left(pPlace));
	AssertInt(30, pPlace->GetActualSize().x);
	AssertInt(400, cTest.Right(pPlace));
	AssertInt(0, cTest.Left(pCheck));
	AssertInt(cTest.Right(pField), cTest.Right(pCheck));
	AssertInt(cTest.Left(pPlace), cTest.Left(pCheckPlace));

	//Taken off, the row's editor goes across the form again; the first pair can't be taken off.
	AssertTrue(cTest.pForm->RemovePair(iRow, pCheckPlace));
	AssertFalse(cTest.pForm->RemovePair(iRow, pCheck));
	cTest.Layout();
	AssertTrue(pCheckPlace->GetParent().IsNull());
	AssertInt(0, cTest.Left(pCheck));
	AssertInt(400, cTest.Right(pCheck));

	//And put on again.
	cTest.pForm->AddPair(iRow, NULL, pCheckPlace);
	cTest.Layout();
	AssertInt(cTest.Right(pField), cTest.Right(pCheck));
	AssertInt(cTest.Left(pPlace), cTest.Left(pCheckPlace));

	pField = NULL;
	pPlace = NULL;
	pCheck = NULL;
	pCheckPlace = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// A row hidden takes no room: the rows under it move up by its height
// and its gap, and it comes back where it was.  The first row hidden
// takes the next one's gap.
//
//////////////////////////////////////////////////////////////////////////
void TestFormHiddenRows(void)
{
	CTestFormWindow		cTest;
	Ptr<CTextField>		pA;
	Ptr<CTextField>		pB;
	Ptr<CTextField>		pC;
	int32				iTopB;
	int32				iTopC;

	cTest.Init();
	pA = cTest.pForm->AddTextField("A", "a");
	pB = cTest.pForm->AddTextField("B", "b");
	pC = cTest.pForm->AddTextField("C", "c");
	cTest.Layout();
	iTopB = cTest.Top(pB);
	iTopC = cTest.Top(pC);
	AssertTrue(iTopC > iTopB);

	cTest.pForm->HideRow(1);
	cTest.Layout();
	AssertFalse(cTest.pForm->IsRowShown(1));
	AssertTrue(pB->GetParent().IsNull());
	AssertInt(iTopB, cTest.Top(pC));

	cTest.pForm->ShowRow(1);
	cTest.Layout();
	AssertTrue(cTest.pForm->IsRowShown(1));
	AssertInt(iTopB, cTest.Top(pB));
	AssertInt(iTopC, cTest.Top(pC));

	//The first row hidden, B is at the form's top: no gap above it, as no shown row is.
	AssertInt(0, cTest.Top(pA));
	cTest.pForm->HideRow(0);
	cTest.Layout();
	AssertTrue(pA->GetParent().IsNull());
	AssertInt(0, cTest.Top(pB));
	AssertInt(iTopC - iTopB, cTest.Top(pC));
	cTest.pForm->ShowRow(0);
	cTest.Layout();
	AssertInt(iTopB, cTest.Top(pB));

	pA = NULL;
	pB = NULL;
	pC = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// An editor that doesn't stretch, before another pair, keeps its width:
// the next pair follows it and takes the rest (File Templates' Scheme
// and Author).
//
//////////////////////////////////////////////////////////////////////////
void TestFormFixedEditor(void)
{
	CTestFormWindow		cTest;
	Ptr<CFillContainer>	pScheme;
	Ptr<CFillContainer>	pAuthor;
	int32				iRow;

	cTest.Init();
	pScheme = cTest.Part(50, 20);
	pScheme->SetAlignment(CSH_Left, CSV_Center);
	pAuthor = cTest.Part(-1, 20);
	iRow = cTest.pForm->AddRow("Scheme", pScheme);
	cTest.pForm->AddPair(iRow, "Author", pAuthor);
	cTest.Layout();

	AssertInt(cTest.LabelWidth("Scheme"), cTest.Left(pScheme));
	AssertInt(50, pScheme->GetActualSize().x);
	AssertInt(cTest.Right(pScheme) + cTest.iLabelGap + cTest.LabelWidth("Author"), cTest.Left(pAuthor));
	AssertInt(400, cTest.Right(pAuthor));

	pScheme = NULL;
	pAuthor = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// An editor that doesn't stretch keeps its share before a right part:
// a form of check boxes and their places isn't centred, the places at
// its right edge (Build Configurations' sections).
//
//////////////////////////////////////////////////////////////////////////
void TestFormFixedEditorRightPart(void)
{
	CTestFormWindow		cTest;
	Ptr<CFillContainer>	pCheck;
	Ptr<CFillContainer>	pPlace;
	int32				iRow;

	cTest.Init();
	pCheck = cTest.Part(50, 20);
	pCheck->SetAlignment(CSH_Left, CSV_Center);
	pPlace = cTest.Part(30, 20);
	iRow = cTest.pForm->AddRow(NULL, pCheck);
	cTest.pForm->AddPair(iRow, NULL, pPlace);
	cTest.Layout();
	AssertInt(0, cTest.Left(pCheck));
	AssertInt(400, cTest.Right(pPlace));

	pCheck = NULL;
	pPlace = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// A row gap given (SetRowGap) in place of the theme's.
//
//////////////////////////////////////////////////////////////////////////
void TestFormRowGap(void)
{
	CTestFormWindow		cTest;
	Ptr<CFillContainer>	pA;
	Ptr<CFillContainer>	pB;

	cTest.Init();
	cTest.pForm->SetRowGap(cTest.iRowGap + 5);
	pA = cTest.Part(-1, 20);
	pB = cTest.Part(-1, 20);
	cTest.pForm->AddRow(NULL, pA);
	cTest.pForm->AddRow(NULL, pB);
	cTest.Layout();
	AssertInt(0, cTest.Top(pA));
	AssertInt(20 + cTest.iRowGap + 5, cTest.Top(pB));

	pA = NULL;
	pB = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


struct STestFormClicks
{
	int32	iClicks;

	void	Clicked(CForm* pcForm) { iClicks++; }
};


//////////////////////////////////////////////////////////////////////////
//
// A section's rows take no room while it is closed, and its title, a
// button, opens it.  A row hidden in one stays hidden when it is opened,
// and the rows after EndSection are in none.
//
//////////////////////////////////////////////////////////////////////////
void TestFormSection(void)
{
	CTestFormWindow		cTest;
	Ptr<CTextField>		pA;
	Ptr<CTextField>		pB;
	Ptr<CTextField>		pC;
	Ptr<CTextField>		pD;
	int32				iSection;
	int32				iUnder;
	STestFormClicks		sClicks;

	sClicks.iClicks = 0;
	cTest.Init();
	cTest.pForm->GetSectionEvent()->Add(&sClicks, &STestFormClicks::Clicked);
	pA = cTest.pForm->AddTextField("A", "a");
	iSection = cTest.pForm->AddSection("More", false);
	pB = cTest.pForm->AddTextField("B", "b");
	pC = cTest.pForm->AddTextField("C", "c");
	cTest.pForm->EndSection();
	pD = cTest.pForm->AddTextField("D", "d");
	AssertInt(1, iSection);
	AssertInt(5, cTest.pForm->NumRows());
	AssertTrue(cTest.pForm->GetSectionButton(0).IsNull());
	AssertFalse(cTest.pForm->IsSectionOpen(0));
	cTest.Layout();
	AssertTrue(pB->GetParent().IsNull());
	AssertTrue(pC->GetParent().IsNull());
	iUnder = cTest.Top(pD);
	AssertInt(cTest.Top(cTest.pForm->GetSectionButton(iSection)) + cTest.pForm->GetSectionButton(iSection)->GetActualSize().y + cTest.iRowGap, iUnder);
	AssertInt(400, cTest.Right(cTest.pForm->GetSectionButton(iSection)));

	cTest.pForm->GetSectionButton(iSection)->Click();
	AssertInt(1, sClicks.iClicks);
	AssertTrue(cTest.pForm->IsSectionOpen(iSection));
	AssertPointer(&cTest.pTheme->GetImage(TI_DownChevron), &cTest.pForm->GetSectionButton(iSection)->GetIcon());
	cTest.Layout();
	AssertInt(iUnder, cTest.Top(pB));
	AssertTrue(cTest.Top(pC) > cTest.Top(pB));
	AssertTrue(cTest.Top(pD) > cTest.Top(pC));

	//A row hidden while its section is closed isn't there when it is opened.
	cTest.pForm->GetSectionButton(iSection)->Click();
	AssertInt(2, sClicks.iClicks);
	cTest.pForm->HideRow(2);
	cTest.Layout();
	AssertInt(iUnder, cTest.Top(pD));
	cTest.pForm->SetSectionOpen(iSection, true);
	AssertInt(2, sClicks.iClicks);  //Not a click.
	cTest.Layout();
	AssertTrue(pB->GetParent().IsNull());
	AssertInt(iUnder, cTest.Top(pC));

	//The title hidden, its rows go with it.
	cTest.pForm->HideRow(iSection);
	cTest.Layout();
	AssertTrue(pC->GetParent().IsNull());
	AssertInt(cTest.Top(pA) + pA->GetActualSize().y + cTest.iRowGap, cTest.Top(pD));

	//Emptied, the next row is in no section.
	cTest.pForm->RemoveAllRows();
	cTest.pForm->AddSection("Again", false);
	cTest.pForm->RemoveAllRows();
	pA = cTest.pForm->AddTextField("A", "a");
	cTest.Layout();
	AssertTrue(pA->GetParent().IsNotNull());
	AssertTrue(cTest.pForm->GetSectionEvent()->Remove(&sClicks));

	pA = NULL;
	pB = NULL;
	pC = NULL;
	pD = NULL;
	cTest.Kill();
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestForm(void)
{
	BeginTests();
	ObjectsInit();

	TestFormRows();
	TestFormPairs();
	TestFormRightParts();
	TestFormHiddenRows();
	TestFormSection();
	TestFormRowGap();
	TestFormFixedEditor();
	TestFormFixedEditorRightPart();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


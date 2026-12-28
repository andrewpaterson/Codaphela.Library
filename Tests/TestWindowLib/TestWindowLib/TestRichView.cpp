#include <stdlib.h>
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/RichView.h"
#include "WindowLib/RichDiagram.h"
#include "InputLib/Input.h"
#include "TestLib/Assert.h"
#include "TestWindow.h"
#include "ComponentInputTestDevices.h"
#include "TestLabel.h"
#include "TestTextArea.h"


int32 CountPixelsNot(Ptr<CWindow> pWindow, CInt32Rect* pcRect, ARGB32 sColour);


//////////////////////////////////////////////////////////////////////////
//
// Liberation Sans with the characters a page uses, the list markers and
// a collapsible's arrows too.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFontFamily> CreateRichViewFamily(void)
{
	Ptr<CFontFamily>	pFamily;

	pFamily = OTMalloc<CFontFamily>("Liberation Sans", " !#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_abcdefghijklmnopqrstuvwxyz\xE2\x80\xA2\xE2\x97\xA6\xE2\x96\xB8\xE2\x96\xBE", 16.0f, CCO_RGB);
	AssertTrue(pFamily->SetFace(FS_Regular, "Input" _FS_ "Fonts" _FS_ "LiberationSans-Regular.ttf"));
	AssertTrue(pFamily->SetFace(FS_Bold, "Input" _FS_ "Fonts" _FS_ "LiberationSans-Bold.ttf"));
	AssertTrue(pFamily->SetFace(FS_Italic, "Input" _FS_ "Fonts" _FS_ "LiberationSans-Italic.ttf"));
	AssertTrue(pFamily->SetFace(FS_BoldItalic, "Input" _FS_ "Fonts" _FS_ "LiberationSans-BoldItalic.ttf"));
	return pFamily;
}


//////////////////////////////////////////////////////////////////////////
//
// A page of each kind of block, its source lines moved down by iShift:
//
//  0     # Rich View
//  2-3   A paragraph, bold, a link and code.
//  5-7   A list of three, the second with a list of its own.
//  9-12  A table: a heading row and two rows.
//  14-18 Code.
//  20-21 A quote.
//  23-25 A note.
//  27-29 A collapsible, closed.
//  31    A rule.
//  33-34 A paragraph.
//
//////////////////////////////////////////////////////////////////////////
CRichDocument* MakeTestRichDocument(int32 iShift)
{
	CRichDocument*	pcDocument;
	CRichBlock*		pcRoot;
	CRichBlock*		pcBlock;
	CRichBlock*		pcList;
	CRichBlock*		pcItem;
	CRichBlock*		pcRow;
	int32			iLink;

	pcDocument = NewMalloc<CRichDocument>();
	pcDocument->Init();
	pcRoot = pcDocument->GetRoot();

	pcBlock = pcRoot->AddChild(RBK_Heading, 0 + iShift, 0 + iShift);
	pcBlock->iLevel = 1;
	pcBlock->AddText("Rich View");

	iLink = pcDocument->AddLink("page.md#anchor");
	pcBlock = pcRoot->AddChild(RBK_Paragraph, 2 + iShift, 3 + iShift);
	pcBlock->AddText("Some ");
	pcBlock->AddText("bold", RRS_Bold);
	pcBlock->AddText(" text, ");
	pcBlock->AddText("a link", 0, iLink);
	pcBlock->AddText(" and ");
	pcBlock->AddText("CRichView", RRS_Code);
	pcBlock->AddText(" in a paragraph long enough to wrap when the view is narrow.");

	pcList = pcRoot->AddChild(RBK_List, 5 + iShift, 7 + iShift);
	pcItem = pcList->AddChild(RBK_ListItem, 5 + iShift, 5 + iShift);
	pcItem->AddChild(RBK_Paragraph, 5 + iShift, 5 + iShift)->AddText("First");
	pcItem = pcList->AddChild(RBK_ListItem, 6 + iShift, 7 + iShift);
	pcItem->AddChild(RBK_Paragraph, 6 + iShift, 6 + iShift)->AddText("Second");
	pcBlock = pcItem->AddChild(RBK_List, 7 + iShift, 7 + iShift);
	pcBlock->iLevel = 1;
	pcBlock = pcBlock->AddChild(RBK_ListItem, 7 + iShift, 7 + iShift);
	pcBlock->AddChild(RBK_Paragraph, 7 + iShift, 7 + iShift)->AddText("Inner");

	pcBlock = pcRoot->AddChild(RBK_Table, 9 + iShift, 12 + iShift);
	pcRow = pcBlock->AddChild(RBK_TableRow, 9 + iShift, 10 + iShift);
	pcRow->bHeader = true;
	pcRow->AddChild(RBK_TableCell, 9 + iShift, 9 + iShift)->AddText("Name");
	pcRow->AddChild(RBK_TableCell, 9 + iShift, 9 + iShift)->AddText("What it is");
	pcRow = pcBlock->AddChild(RBK_TableRow, 11 + iShift, 11 + iShift);
	pcRow->AddChild(RBK_TableCell, 11 + iShift, 11 + iShift)->AddText("LDA");
	pcRow->AddChild(RBK_TableCell, 11 + iShift, 11 + iShift)->AddText("Loads the accumulator from memory.");
	pcRow = pcBlock->AddChild(RBK_TableRow, 12 + iShift, 12 + iShift);
	pcRow->AddChild(RBK_TableCell, 12 + iShift, 12 + iShift)->AddText("STA");
	pcRow->AddChild(RBK_TableCell, 12 + iShift, 12 + iShift)->AddText("Stores it.");

	pcBlock = pcRoot->AddChild(RBK_Code, 14 + iShift, 18 + iShift);
	pcBlock->szTitle.Append("asm");
	pcBlock->AddText("\tLDA #$01\n\tSTA $D020\n\tRTS");
	pcBlock->AddColour(1, 3, 0xFF4080FF);

	pcBlock = pcRoot->AddChild(RBK_Quote, 20 + iShift, 21 + iShift);
	pcBlock->AddChild(RBK_Paragraph, 20 + iShift, 21 + iShift)->AddText("A quote from somewhere.");

	pcBlock = pcRoot->AddChild(RBK_Box, 23 + iShift, 25 + iShift);
	pcBlock->szKind.Append("note");
	pcBlock->szTitle.Append("Note");
	pcBlock->AddChild(RBK_Paragraph, 24 + iShift, 25 + iShift)->AddText("Inside the note.");

	pcBlock = pcRoot->AddChild(RBK_Collapsible, 27 + iShift, 29 + iShift);
	pcBlock->szKind.Append("details");
	pcBlock->szTitle.Append("More");
	pcBlock->AddChild(RBK_Paragraph, 28 + iShift, 29 + iShift)->AddText("Shown when open.");

	pcRoot->AddChild(RBK_Rule, 31 + iShift, 31 + iShift);

	pcBlock = pcRoot->AddChild(RBK_Paragraph, 33 + iShift, 34 + iShift);
	pcBlock->AddText("The end.");
	return pcDocument;
}


//////////////////////////////////////////////////////////////////////////
//
// One paragraph, all of it a link.
//
//////////////////////////////////////////////////////////////////////////
static CRichDocument* MakeTestLinkDocument(const char* szTarget)
{
	CRichDocument*	pcDocument;

	pcDocument = NewMalloc<CRichDocument>();
	pcDocument->Init();
	pcDocument->GetRoot()->AddChild(RBK_Paragraph, 0, 0)->AddText("Home", (uint8)0, pcDocument->AddLink(szTarget));
	return pcDocument;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
class CTestRichViewListener
{
public:
	int		miPressed;
	CChars	mszTarget;

	void Init(void) { miPressed = 0; mszTarget.Init(); }
	void Kill(void) { mszTarget.Kill(); }
	void LinkPressed(CRichView* pcView, const char* szTarget) { miPressed++; mszTarget.Set(szTarget); }
};


//////////////////////////////////////////////////////////////////////////
//
// The index of the first text area showing a block of eKind whose first
// line is iLine, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int FindTestRichViewArea(Ptr<CRichView> pView, ERichBlockKind eKind, int32 iLine)
{
	size	i;

	for (i = 0; i < pView->NumTextAreas(); i++)
	{
		if ((pView->GetTextAreaBlock(i)->eKind == eKind) && (pView->GetTextAreaBlock(i)->iFirstLine == iLine))
		{
			return (int)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each block is laid out under the one before; a narrower view wraps the
// paragraph onto more rows.  A source line's height maps back to it.
//
//////////////////////////////////////////////////////////////////////////
void TestRichViewLayout(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>		pTestWindow;
		Ptr<CFillContainer>	pFill;
		Ptr<CRichView>		pView;
		CChars				szPrint;
		CTextArea*			pcParagraph;
		int					iArea;
		int32				iWideHeight;
		int32				iLine;
		int32				iLastY;
		int32				y;
		size				i;
		int32				aiLines[] = { 0, 2, 5, 6, 7, 9, 11, 12, 14, 20, 23, 27, 31, 33 };

		cWindow.Init("Rich View Window", 500, 300);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pView = OTMalloc<CRichView>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()), CreateRichViewFamily(), CreateMonoTextAreaFamily(14.0f));
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pView);
		pView->SetDocument(MakeTestRichDocument(0));
		AssertSize(1, pView->NumBuilds());
		pTestWindow->Layout();

		//RICH_VIEW_PICTURE=file saves the window as it now is, to look at.
		pTestWindow->Paint();
		if (getenv("RICH_VIEW_PICTURE") != NULL)
		{
			SavePNG(pTestWindow->GetCanvas()->ReadPixels(), getenv("RICH_VIEW_PICTURE"));
		}
		if (getenv("RICH_VIEW_PRINT") != NULL)
		{
			szPrint.Init();
			pView->Print(&szPrint);
			szPrint.DumpKill();
		}

		//Each block's first line is lower than the one before's; each maps back to its line.
		iLastY = -1;
		for (i = 0; i < sizeof(aiLines) / sizeof(int32); i++)
		{
			y = pView->FindLineY(aiLines[i]);
			AssertTrue(y > iLastY);
			AssertInt(aiLines[i], pView->FindLineAtY(y));
			iLastY = y;
		}

		//A line no block is made from is at the next block's top.
		AssertInt(pView->FindLineY(2), pView->FindLineY(1));
		AssertInt(pView->FindLineY(33), pView->FindLineY(32));

		//The heading is taller than a line of the paragraph.
		iArea = FindTestRichViewArea(pView, RBK_Paragraph, 2);
		AssertTrue(iArea >= 0);
		pcParagraph = pView->GetTextArea(iArea);
		AssertTrue(pView->GetTextArea(FindTestRichViewArea(pView, RBK_Heading, 0))->GetActualSize().y > pcParagraph->GetFont()->GetLineHeight());

		//The table's cells, the code and the boxes' text are text areas too; the closed collapsible's inside isn't.
		AssertTrue(FindTestRichViewArea(pView, RBK_TableCell, 11) >= 0);
		AssertTrue(FindTestRichViewArea(pView, RBK_Code, 14) >= 0);
		AssertTrue(FindTestRichViewArea(pView, RBK_Paragraph, 24) >= 0);
		AssertTrue(FindTestRichViewArea(pView, RBK_Collapsible, 27) >= 0);
		AssertInt(-1, FindTestRichViewArea(pView, RBK_Paragraph, 28));

		//Narrower, the paragraph wraps onto more rows.
		iWideHeight = pcParagraph->GetActualSize().y;
		pView->SetDesiredSize(250, -1);
		pView->SetAlignment(CSH_Left, CSV_Stretch);
		pTestWindow->Layout();
		AssertTrue(pcParagraph->GetActualSize().y > iWideHeight);
		for (i = 0; i < sizeof(aiLines) / sizeof(int32); i++)
		{
			AssertInt(aiLines[i], pView->FindLineAtY(pView->FindLineY(aiLines[i])));
		}

		//Scrolled to the table, the table's first line is at the top.
		pView->ScrollToLine(9);
		pTestWindow->Layout();
		iLine = pView->GetTopLine();
		AssertInt(9, iLine);

		pcParagraph = NULL;
		pView = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A plain click on a link calls the view's link event with its target; a
// drag over it selects instead.  A click on a collapsible's title opens
// it at the next tick.  The same document again keeps what was made,
// taking only its lines.
//
//////////////////////////////////////////////////////////////////////////
void TestRichViewPress(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CRichView>				pView;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CTestRichViewListener		cListener;
		Ptr<CMenuContainer>			pMenu;
		CTextArea*					pcArea;
		SRichRun*					psRun;
		size						uiStart;
		size						uiEnd;
		int32						x;
		int32						y;
		int32						iTitleY;

		cWindow.Init("Rich View Window", 500, 300);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pView = OTMalloc<CRichView>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()), CreateRichViewFamily(), CreateMonoTextAreaFamily(14.0f));
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pView);
		pView->SetDocument(MakeTestRichDocument(0));
		pTestWindow->Layout();
		cListener.Init();
		pView->GetLinkEvent()->Add(&cListener, &CTestRichViewListener::LinkPressed);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);

		//The link's middle.
		pcArea = pView->GetTextArea(FindTestRichViewArea(pView, RBK_Paragraph, 2));
		psRun = pView->GetTextAreaBlock(FindTestRichViewArea(pView, RBK_Paragraph, 2))->GetRun(3);
		AssertInt(0, psRun->iLink);
		AssertSize(1, pcArea->NumLinkRanges());
		x = pcArea->GetPosition().x + pcArea->GetPositionX(psRun->uiStart + 2, false);
		y = pcArea->GetPosition().y + 4;
		pTestWindow->PointerMoved(x, y);
		AssertInt(NC_Hand, pcArea->GetCursor());
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		AssertString("page.md#anchor", cListener.mszTarget.Text());

		//The right button on the link opens nothing until the view has a link menu, then that, with the link's target
		//kept for it, and presses nothing.  Beside the link, on the same text, it doesn't open it.
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertString("", pView->GetMenuLink());
		pMenu = OTMalloc<CMenuContainer>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pMenu->AddItem("Open Elsewhere");
		pView->SetLinkMenu(pMenu);
		pTestWindow->PointerMoved(pcArea->GetPosition().x + 1, y);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertFalse(pMenu->IsOpen());
		AssertString("", pView->GetMenuLink());
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertString("page.md#anchor", pView->GetMenuLink());
		AssertInt(1, cListener.miPressed);
		pMenu->Close();
		AssertFalse(pMenu->IsOpen());

		//A drag from the paragraph's start selects within it and follows nothing.
		pTestWindow->PointerMoved(pcArea->GetPosition().x + 1, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		AssertTrue(pcArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(0, uiStart);
		AssertSize(psRun->uiStart + 2, uiEnd);

		//The collapsible's title opens it at the next tick.
		AssertSize(1, pView->NumBuilds());
		pcArea = pView->GetTextArea(FindTestRichViewArea(pView, RBK_Collapsible, 27));
		pView->ScrollToLine(27);
		pTestWindow->Layout();
		iTitleY = pcArea->GetPosition().y;
		AssertTrue(iTitleY < 300);
		pTestWindow->PointerMoved(pcArea->GetPosition().x + 4, iTitleY + 4);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(1, pView->NumBuilds());
		pTestWindow->RunPosted();
		AssertSize(2, pView->NumBuilds());
		AssertTrue(pView->GetDocument()->GetRoot()->GetChild(7)->bOpen);
		AssertTrue(FindTestRichViewArea(pView, RBK_Paragraph, 28) >= 0);
		pTestWindow->Layout();
		AssertInt(1, cListener.miPressed);

		//The same document (its collapsible closed), then with its lines one lower, keeps what was made: the
		//collapsible stays open.
		pView->SetDocument(MakeTestRichDocument(0));
		AssertSize(2, pView->NumBuilds());
		pView->SetDocument(MakeTestRichDocument(1));
		AssertSize(2, pView->NumBuilds());
		AssertInt(10, pView->GetDocument()->GetRoot()->GetChild(3)->iFirstLine);
		AssertTrue(pView->GetDocument()->GetRoot()->GetChild(7)->bOpen);
		pTestWindow->Layout();
		AssertInt(10, pView->FindLineAtY(pView->FindLineY(10)));

		//The same text with a link that goes somewhere else is another document.
		pView->SetDocument(MakeTestLinkDocument("h5"));
		AssertSize(3, pView->NumBuilds());
		pView->SetDocument(MakeTestLinkDocument("h5"));
		AssertSize(3, pView->NumBuilds());
		pView->SetDocument(MakeTestLinkDocument("h6"));
		AssertSize(4, pView->NumBuilds());
		AssertString("h6", pView->GetDocument()->GetLink(0));

		//As no document is.
		pView->SetDocument(NULL);
		AssertSize(5, pView->NumBuilds());
		AssertSize(0, pView->NumTextAreas());

		pTestWindow->SetComponentInput(NULL);
		pView->GetLinkEvent()->Remove(&cListener);
		cListener.Kill();
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		pcArea = NULL;
		pMenu = NULL;
		pView = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram block is drawn as a flowchart as the website draws it: the
// compiler page's, too wide left to right for the site's column, turned
// top to bottom; its boxes and lines SupportLib's diagram's, each box's
// text painted inside it.  Without diagram fonts, and a diagram with no
// nodes, is its source.
//
//////////////////////////////////////////////////////////////////////////
void TestRichViewFlowchart(void)
{
	STestWindow		cWindow;
	CDiagramFonts	cFonts;

	cFonts.Init();
	AssertTrue(cFonts.Load(DF_Text, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 400.0f));
	AssertTrue(cFonts.Load(DF_Code, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 400.0f));
	AssertTrue(cFonts.Load(DF_CodeBold, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 700.0f));
	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CRichView>				pView;
		Ptr<CScrollPane>			pScroll;
		Ptr<CRichDiagram>			pChart;
		CRichDocument*				pcDocument;
		CRichBlock*					pcBlock;
		CDiagram*					pcDiagram;
		SDiagramBox*				psBox;
		SDiagramText*				psText;
		SInt32Vec2					sChart;
		SInt32Vec2					sTopLeft;
		SInt32Vec2					sBottomRight;
		CInt32Rect					cText;
		size						i;
		static const char*			aszLabels[] = { "C++ sources\n.cpp .h", "Preprocessor", "Parser\nsyntax tree", "Generator\nclasses, templates,\noverloads, types",
													"IR front end\nfunction bodies to IR", "Optimiser\nand inliner", "W65C816\nback end", "65C64\nback end",
													"W65C816\nassembler", "65C64\nassembler", ".asm sources", "Objects", "Libc65 and\nruntime", "Linker",
													"Executable, ROM image,\nmodule or loaded program" };
		static const int32			aiEdges[][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 5, 7 }, { 6, 8 }, { 7, 9 }, { 10, 8 },
													 { 10, 9 }, { 8, 11 }, { 9, 11 }, { 12, 13 }, { 11, 13 }, { 13, 14 } };

		cWindow.Init("Rich View Window", 640, 300);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pView = OTMalloc<CRichView>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()), CreateRichViewFamily(), CreateMonoTextAreaFamily(14.0f));
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pView->SetDiagramFonts(&cFonts);
		pFill->AddComponent(pView);

		pcDocument = NewMalloc<CRichDocument>();
		pcDocument->Init();
		pcBlock = pcDocument->GetRoot()->AddChild(RBK_Heading, 0, 0);
		pcBlock->iLevel = 2;
		pcBlock->AddText("Inside");
		pcBlock = pcDocument->GetRoot()->AddChild(RBK_Diagram, 2, 20);
		pcBlock->eDirection = GD_LeftToRight;
		pcBlock->AddText("flowchart LR");
		for (i = 0; i < sizeof(aszLabels) / sizeof(aszLabels[0]); i++)
		{
			pcBlock->AddNode("n", aszLabels[i]);
		}
		for (i = 0; i < sizeof(aiEdges) / sizeof(aiEdges[0]); i++)
		{
			pcBlock->AddEdge(aiEdges[i][0], aiEdges[i][1]);
		}
		pcBlock = pcDocument->GetRoot()->AddChild(RBK_Diagram, 22, 24);
		pcBlock->AddText("sequenceDiagram\n  A->>B: hello");
		pcBlock = pcDocument->GetRoot()->AddChild(RBK_Diagram, 26, 30);
		pcBlock->AddText("classDiagram\n  CBlockMap <|-- CSpriteMap");
		pcDiagram = pcBlock->AddDiagram();
		pcDiagram->AddClassBox("CBlockMap", "CBlockMap", NULL, false, DBS_Box);
		pcDiagram->AddClassBox("CSpriteMap", "CSpriteMap", NULL, false, DBS_Centre);
		pcDiagram->AddMember(1, "+Clear()", false, NULL);
		pcDiagram->AddLine(0, 1, DLS_Base, DA_None, DA_HollowTriangle);
		pView->SetDocument(pcDocument);
		pTestWindow->Layout();

		//The flowchart, in its pane, laid out as the site's column has it.
		pScroll = pView->GetBody()->GetComponent(1)->GetComponent(0);
		pChart = pScroll->GetContent();
		AssertSize(15, pChart->NumNodes());
		pcDiagram = pChart->GetDiagram();
		AssertSize(15, pcDiagram->NumBoxes());
		AssertSize(16, pcDiagram->NumLines());
		AssertTrue(pChart->Fits());
		AssertInt(GD_TopToBottom, pChart->GetLaidOutDirection());
		AssertSize(3, pcDiagram->NumShown(3));
		AssertString("overloads, types", pcDiagram->GetShown(3, 2)->szText.Text());
		AssertTrue(pChart->GetActualSize().x <= 640);
		AssertInt(pChart->GetDraw()->GetPixelSize().x, pChart->GetActualSize().x);
		AssertInt(pChart->GetActualSize().y, pScroll->GetActualSize().y);
		AssertInt(pChart->GetDraw()->GetPixelSize().y, pScroll->GetActualSize().y);

		//Each box's first line of text painted inside it.
		pTestWindow->Paint();
		sChart = pChart->GetPosition();
		for (i = 0; i < pcDiagram->NumBoxes(); i++)
		{
			psBox = pcDiagram->GetBox(i);
			AssertTrue(psBox->bPlaced);
			psText = pcDiagram->GetShown(i, 0);
			sTopLeft = pChart->GetDraw()->ToPixels(SInt32Vec2(psBox->sPosition.x + DIAGRAM_PADDING_X, psBox->sPosition.y + psText->iTop));
			sBottomRight = pChart->GetDraw()->ToPixels(SInt32Vec2(psBox->sPosition.x + psBox->sSize.x - DIAGRAM_PADDING_X, psBox->sPosition.y + psText->iTop + psText->iHeight));
			if (sChart.y + sBottomRight.y > 300)
			{
				//Below the window: not painted.
				continue;
			}
			cText.Init(sChart.x + sTopLeft.x, sChart.y + sTopLeft.y, sChart.x + sBottomRight.x, sChart.y + sBottomRight.y);
			AssertTrue(CountPixelsNot(pTestWindow, &cText, pView->GetColours()->sDiagramBox) > 20);
		}

		//The sequence diagram, not read, is its source.
		AssertTrue(FindTestRichViewArea(pView, RBK_Diagram, 22) >= 0);

		//The class diagram, made whole by its maker, is drawn as it is: its base above, not turned.
		pScroll = pView->GetBody()->GetComponent(3)->GetComponent(0);
		pChart = pScroll->GetContent();
		pcDiagram = pChart->GetDiagram();
		AssertSize(2, pcDiagram->NumBoxes());
		AssertSize(1, pcDiagram->NumLines());
		AssertSize(3, pcDiagram->GetBox(1)->asTexts.NumElements());
		AssertInt(GD_TopToBottom, pChart->GetLaidOutDirection());
		AssertTrue(pcDiagram->GetBox(0)->sPosition.y + pcDiagram->GetBox(0)->sSize.y <= pcDiagram->GetBox(1)->sPosition.y);
		AssertInt(DA_HollowTriangle, pcDiagram->GetLine(0)->uiTail);

		//RICH_VIEW_FLOWCHART_PICTURE=file saves the window as it now is, to look at.
		if (getenv("RICH_VIEW_FLOWCHART_PICTURE") != NULL)
		{
			SavePNG(pTestWindow->GetCanvas()->ReadPixels(), getenv("RICH_VIEW_FLOWCHART_PICTURE"));
		}

		//Without diagram fonts the flowchart is its source.
		pView->SetDiagramFonts(NULL);
		pTestWindow->Layout();
		AssertTrue(FindTestRichViewArea(pView, RBK_Diagram, 2) >= 0);

		pChart = NULL;
		pScroll = NULL;
		pView = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of box uiBox of pChart's diagram as a small rectangle in its
// window, where its fill is painted.
//
//////////////////////////////////////////////////////////////////////////
static CInt32Rect SlideBoxMiddle(Ptr<CRichDiagram> pChart, size uiBox)
{
	SDiagramBox*	psBox;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sCanvas;
	CInt32Rect		cRect;

	psBox = pChart->GetDiagram()->GetBox(uiBox);
	sMiddle = pChart->GetDraw()->ToPixels(SInt32Vec2(psBox->sPosition.x + psBox->sSize.x / 2, psBox->sPosition.y + psBox->sSize.y * 3 / 4));
	sCanvas = pChart->GetComponent(0)->GetPosition();
	cRect.Init(sCanvas.x + sMiddle.x - 4, sCanvas.y + sMiddle.y - 4, sCanvas.x + sMiddle.x + 4, sCanvas.y + sMiddle.y + 4);
	return cRect;
}


//////////////////////////////////////////////////////////////////////////
//
// The two rectangles share no pixel.
//
//////////////////////////////////////////////////////////////////////////
static bool SlideRectsApart(CInt32Rect* pcFirst, CInt32Rect* pcSecond)
{
	return (pcFirst->GetLeft() + pcFirst->GetWidth() <= pcSecond->GetLeft()) || (pcSecond->GetLeft() + pcSecond->GetWidth() <= pcFirst->GetLeft()) ||
		   (pcFirst->GetTop() + pcFirst->GetHeight() <= pcSecond->GetTop()) || (pcSecond->GetTop() + pcSecond->GetHeight() <= pcFirst->GetTop());
}


//////////////////////////////////////////////////////////////////////////
//
// A box of a diagram built by hand, placed at x, y (units), 640 by 320.
//
//////////////////////////////////////////////////////////////////////////
static void AddSlideBox(CDiagram* pcDiagram, const char* szName, int32 x, int32 y)
{
	SDiagramBox*	psBox;

	psBox = pcDiagram->GetBox(pcDiagram->AddClassBox(szName, szName, NULL, false, DBS_Box));
	psBox->sPosition = SInt32Vec2(x, y);
	psBox->sSize = SInt32Vec2(640, 320);
	psBox->bPlaced = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram replaced after StartSlide slides to the new one: at its start
// the box in both is where it was and the box only before is drawn, the
// box only now isn't; at its end each is where the new diagram has it
// and the box only before is gone.  The canvas holds both pictures while
// it slides, and only the new one's after.
//
//////////////////////////////////////////////////////////////////////////
void TestRichViewSlide(void)
{
	STestWindow		cWindow;
	CDiagramFonts	cFonts;

	cFonts.Init();
	AssertTrue(cFonts.Load(DF_Text, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 400.0f));
	AssertTrue(cFonts.Load(DF_Code, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 400.0f));
	AssertTrue(cFonts.Load(DF_CodeBold, "Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf", 700.0f));
	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CRichDiagram>			pChart;
		SRichDiagramColours			sColours;
		CDiagram*					pcDiagram;
		CInt32Rect					cOldA;
		CInt32Rect					cOldB;
		CInt32Rect					cNewB;
		CInt32Rect					cNewC;
		SInt32Vec2					sBefore;
		SInt32Vec2					sAfter;

		cWindow.Init("Rich Diagram Slide Window", 640, 300);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		sColours.sBackground = Set32BitColour((uint8)0, (uint8)0, (uint8)0);
		sColours.sText = Set32BitColour((uint8)255, (uint8)255, (uint8)255);
		sColours.sBox = Set32BitColour((uint8)0, (uint8)0, (uint8)255);
		sColours.sBorder = Set32BitColour((uint8)255, (uint8)255, (uint8)0);
		sColours.sLine = Set32BitColour((uint8)0, (uint8)255, (uint8)0);
		sColours.sCentre = Set32BitColour((uint8)0, (uint8)0, (uint8)128);
		sColours.sMinor = Set32BitColour((uint8)128, (uint8)128, (uint8)128);
		sColours.sFolded = Set32BitColour((uint8)64, (uint8)64, (uint8)64);
		pChart = OTMalloc<CRichDiagram>(pTestWindow, &cFonts, GD_TopToBottom, false, &sColours, 16.0f);
		pChart->SetAlignment(CSH_Center, CSV_Center);
		pFill->AddComponent(pChart);

		//A and B side by side.
		pcDiagram = pChart->GetDiagram();
		AddSlideBox(pcDiagram, "A", 0, 0);
		AddSlideBox(pcDiagram, "B", 1280, 0);
		pcDiagram->AddLine(0, 1, DLS_Uses, DA_Open);
		pChart->Placed();
		pTestWindow->Layout();
		pTestWindow->Paint();
		cOldA = SlideBoxMiddle(pChart, 0);
		cOldB = SlideBoxMiddle(pChart, 1);
		AssertTrue(CountPixelsNot(pTestWindow, &cOldA, sColours.sBox) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cOldB, sColours.sBox) == 0);
		sBefore = pChart->GetDraw()->GetPixelSize();

		//Without a slide time StartSlide does nothing.
		pChart->StartSlide();
		AssertFalse(pChart->IsSliding());

		//Replaced by B over C: it slides.
		pChart->SetSlideTime(300);
		pChart->StartSlide();
		AssertTrue(pChart->IsSliding());
		pcDiagram->Kill();
		pcDiagram->Init();
		AddSlideBox(pcDiagram, "B", 0, 0);
		AddSlideBox(pcDiagram, "C", 0, 640);
		pcDiagram->AddLine(0, 1, DLS_Uses, DA_Open);
		pChart->Placed();
		pTestWindow->Layout();
		sAfter = pChart->GetDraw()->GetPixelSize();
		AssertInt((sBefore.x > sAfter.x) ? sBefore.x : sAfter.x, pChart->GetComponent(0)->GetActualSize().x);
		AssertInt((sBefore.y > sAfter.y) ? sBefore.y : sAfter.y, pChart->GetComponent(0)->GetActualSize().y);
		cNewB = SlideBoxMiddle(pChart, 0);
		cNewC = SlideBoxMiddle(pChart, 1);
		AssertTrue(SlideRectsApart(&cNewB, &cOldB));
		AssertTrue(SlideRectsApart(&cNewB, &cOldA));
		AssertTrue(SlideRectsApart(&cNewC, &cOldA));
		AssertTrue(SlideRectsApart(&cNewC, &cOldB));

		//At its start: B where it was, A still there, C not yet.
		pChart->GetDraw()->SetSlide(0.0);
		pTestWindow->Paint();
		AssertTrue(CountPixelsNot(pTestWindow, &cOldB, sColours.sBox) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cOldA, sColours.sBox) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cNewB, sColours.sBackground) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cNewC, sColours.sBackground) == 0);

		//At its end: B and C where the new diagram has them, A gone.
		pChart->GetDraw()->SetSlide(1.0);
		pTestWindow->Paint();
		AssertTrue(CountPixelsNot(pTestWindow, &cNewB, sColours.sBox) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cNewC, sColours.sBox) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cOldA, sColours.sBackground) == 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cOldB, sColours.sBackground) == 0);

		//Finished, the canvas is the new picture's size, and a box is hit where it is drawn.
		pChart->FinishSlide();
		AssertFalse(pChart->IsSliding());
		pTestWindow->Layout();
		AssertInt(sAfter.x, pChart->GetComponent(0)->GetActualSize().x);
		AssertInt(sAfter.y, pChart->GetComponent(0)->GetActualSize().y);
		pTestWindow->Paint();
		cNewB = SlideBoxMiddle(pChart, 0);
		AssertTrue(CountPixelsNot(pTestWindow, &cNewB, sColours.sBox) == 0);

		pChart = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Coloured text leaves the text on both sides of it as it was.
//
//////////////////////////////////////////////////////////////////////////
static void TestRichBlockColouredText(void)
{
	CRichBlock	cBlock;

	cBlock.Init(RBK_Paragraph, 0, 0);
	cBlock.AddText("Plain ", (uint8)0);
	cBlock.AddColouredText("", 0, 0, JEWEL_RED);
	AssertSize(1, cBlock.NumRuns());
	cBlock.AddColouredText("red", 3, 0, JEWEL_RED);
	cBlock.AddText(" plain", (uint8)0);
	cBlock.AddText(" too", (uint8)0);
	AssertString("Plain red plain too", cBlock.szText.Text());
	AssertSize(3, cBlock.NumRuns());
	AssertFalse(cBlock.GetRun(0)->bColour);
	AssertSize(6, cBlock.GetRun(0)->uiLength);
	AssertTrue(cBlock.GetRun(1)->bColour);
	AssertSize(6, cBlock.GetRun(1)->uiStart);
	AssertSize(3, cBlock.GetRun(1)->uiLength);
	AssertInt(JEWEL_RED, cBlock.GetRun(1)->sColour);
	AssertFalse(cBlock.GetRun(2)->bColour);
	AssertSize(10, cBlock.GetRun(2)->uiLength);
	cBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestRichView(void)
{
	BeginTests();
	ObjectsInit();

	TestRichBlockColouredText();
	TestRichViewLayout();
	TestRichViewPress();
	TestRichViewFlowchart();
	TestRichViewSlide();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/FontColours.h"
#include "TestLib/Assert.h"
#include "WindowLib/Window.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestMenu.h"
#include "TestLabel.h"
#include "TestScrollPane.h"


int32 CountPixelsNot(Ptr<CWindow> pWindow, CInt32Rect* pcRect, ARGB32 sColour);


//////////////////////////////////////////////////////////////////////////
//
// Logs the selection changing and nodes being activated.
//
//////////////////////////////////////////////////////////////////////////
class CTestTreeListener
{
public:
	CChars*		mpszLog;

	void Init(CChars* pszLog)
	{
		mpszLog = pszLog;
	}

	void SelectionChanged(void)
	{
		mpszLog->Append("Selected;");
	}

	void ItemActivated(void)
	{
		mpszLog->Append("Activated;");
	}

	void NodeExpanded(CTreeContainer* pcTree, int32 iNode)
	{
		mpszLog->Append("Expanded ");
		mpszLog->Append(iNode);
		mpszLog->Append(';');

		//A listener can give the node its children as it opens.
		if (!pcTree->HasChildren(iNode))
		{
			pcTree->AddNode(iNode, "Found");
		}
	}

	void CellChecked(CTreeContainer* pcTree, int32 iNode)
	{
		mpszLog->Append("Cell ")->Append(iNode)->Append(",")->Append(pcTree->GetCheckedColumn())->Append(";");
	}

	void NodeDropped(CTreeContainer* pcTree, int32 iNode)
	{
		mpszLog->Append("Dropped ")->Append(iNode)->Append(";");
	}

	void NodeChecked(CTreeContainer* pcTree, int32 iNode)
	{
		mpszLog->Append("Checked ");
		mpszLog->Append(iNode);
		mpszLog->Append(';');
	}

	void NodeShowing(CTreeContainer* pcTree, int32 iNode)
	{
		mpszLog->Append("Showing ");
		mpszLog->Append(iNode);
		mpszLog->Append(';');

		//A listener can give the node its parts as its row is first made: the first character in the tree's font.
		pcTree->ClearNodeRanges(iNode);
		pcTree->AddNodeRange(iNode, 0, 1, mpFont);
	}

	Ptr<CFont>	mpFont;
};


//////////////////////////////////////////////////////////////////////////
//
// The rows' nodes as a string: "0,1,4".
//
//////////////////////////////////////////////////////////////////////////
char* TreeRows(Ptr<CTreeContainer> pTree, CChars* psz)
{
	int32	iRow;

	psz->Clear();
	pTree->UpdateRows();
	for (iRow = 0; iRow < pTree->NumRows(); iRow++)
	{
		if (iRow > 0)
		{
			psz->Append(',');
		}
		psz->Append(pTree->GetRowNode(iRow));
	}
	return psz->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree like Solution Explorer's: a project with filters and files.
// Only the nodes at the top and in open nodes are rows.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeNodes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CFont>				pFont;
		size					uiStart;
		size					uiLength;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		CChars					sz;
		int32					iProject;
		int32					iSource;
		int32					iMap;
		int32					iTile;
		int32					iMain;
		int32					iHeader;
		int32					iTop;
		int32					iHeight;
		SInt32Vec2				sPosition;
		Ptr<CWindowTheme>		pTheme;

		szLog.Init();
		sz.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);  //Its chevrons.
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->GetSelectionEvent()->Add(&cListener, &CTestTreeListener::SelectionChanged);
		pTree->GetActivationEvent()->Add(&cListener, &CTestTreeListener::ItemActivated);
		pTestWindow->SetContainer(pTree);

		iProject = pTree->AddNode(TREE_NO_NODE, "Project", NULL, 100);
		iSource = pTree->AddNode(iProject, "Source");
		iMap = pTree->AddNode(iSource, "Map");
		iTile = pTree->AddNode(iMap, "TileLayerCel.cpp", NULL, 7);
		iMain = pTree->AddNode(iSource, "Main.cpp");
		iHeader = pTree->AddNode(TREE_NO_NODE, "Header.h");
		AssertInt(6, pTree->NumNodes());
		AssertInt(TREE_NO_NODE, pTree->AddNode(42, "Nowhere"));

		//The nodes.
		AssertInt(0, pTree->GetNodeDepth(iProject));
		AssertInt(2, pTree->GetNodeDepth(iMap));
		AssertInt(iMap, pTree->GetNodeParent(iTile));
		AssertInt(TREE_NO_NODE, pTree->GetNodeParent(iHeader));
		AssertInt(iMap, pTree->GetFirstChild(iSource));
		AssertInt(iMain, pTree->GetNextSibling(iMap));
		AssertInt(TREE_NO_NODE, pTree->GetNextSibling(iMain));
		AssertTrue(pTree->HasChildren(iSource));
		AssertFalse(pTree->HasChildren(iTile));
		AssertLong(7, pTree->GetNodeData(iTile));
		AssertLong(100, pTree->GetNodeData(iProject));
		AssertString("TileLayerCel.cpp", pTree->GetNodeText(iTile, &sz));
		sz.Clear();
		AssertInt(iMain, pTree->FindNode(iSource, "Main.cpp"));
		AssertInt(iHeader, pTree->FindNode(TREE_NO_NODE, "Header.h"));
		AssertInt(TREE_NO_NODE, pTree->FindNode(iSource, "Header.h"));

		//A node's name is in the theme's font unless it is given one; NULL gives it back.
		pFont = ReadLabelFont();
		AssertTrue(pTree->GetNodeFont(iMain).IsNull());
		pTree->SetNodeFont(iMain, pFont);
		AssertTrue(pTree->GetNodeFont(iMain) == pFont);
		AssertTrue(pTree->GetNodeFont(iTile).IsNull());
		pTree->SetNodeFont(iMain, NULL);
		AssertTrue(pTree->GetNodeFont(iMain).IsNull());
		pTree->SetNodeFont(42, pFont);

		//Parts of a node's name can have fonts of their own: a node's ranges are added together, in the order of its
		//text, without overlapping, and must be in the name.  (Main.cpp's name is 8 characters.)
		AssertSize(0, pTree->NumNodeRanges(iMain));
		AssertFalse(pTree->GetNodeRange(iMain, 0, &uiStart, &uiLength));
		AssertFalse(pTree->AddNodeRange(iMain, 0, 0, pFont));
		AssertFalse(pTree->AddNodeRange(iMain, 0, 9, pFont));
		AssertFalse(pTree->AddNodeRange(iMain, 8, 1, pFont));
		AssertFalse(pTree->AddNodeRange(iMain, 0, 4, NULL));
		AssertFalse(pTree->AddNodeRange(42, 0, 4, pFont));
		AssertTrue(pTree->AddNodeRange(iMain, 0, 4, pFont));
		AssertFalse(pTree->AddNodeRange(iMain, 3, 2, pFont));
		AssertTrue(pTree->AddNodeRange(iMain, 5, 3, pFont));
		AssertSize(2, pTree->NumNodeRanges(iMain));
		AssertTrue(pTree->GetNodeRange(iMain, 1, &uiStart, &uiLength));
		AssertSize(5, uiStart);
		AssertSize(3, uiLength);
		AssertTrue(pTree->GetNodeRangeFont(iMain, 1) == pFont);
		AssertTrue(pTree->GetNodeRangeFont(iMain, 2).IsNull());
		AssertFalse(pTree->GetNodeRange(iMain, 2, &uiStart, &uiLength));

		//Another node's ranges; after them the first's can't be added to.
		AssertTrue(pTree->AddNodeRange(iTile, 0, 1, pFont));
		AssertFalse(pTree->AddNodeRange(iMain, 4, 1, pFont));
		AssertSize(1, pTree->NumNodeRanges(iTile));
		AssertSize(2, pTree->NumNodeRanges(iMain));
		AssertSize(0, pTree->NumNodeRanges(iProject));
		pFont = NULL;

		//Closed, only the nodes at the top are rows.
		AssertString("0,5", TreeRows(pTree, &sz));
		pTree->SetExpanded(iProject, true);
		AssertString("0,1,5", TreeRows(pTree, &sz));

		//Selecting a node opens the nodes it is in.
		AssertTrue(pTree->SelectNode(iTile));
		AssertTrue(pTree->IsExpanded(iSource));
		AssertTrue(pTree->IsExpanded(iMap));
		AssertString("0,1,2,3,4,5", TreeRows(pTree, &sz));
		AssertInt(iTile, pTree->GetSelectedNode());
		AssertInt(3, pTree->GetSelected());
		AssertInt(3, pTree->FindNodeRow(iTile));

		//Closing a node hides what is in it, and the selection goes to the node it was in.
		pTree->SetExpanded(iSource, false);
		AssertString("0,1,5", TreeRows(pTree, &sz));
		AssertInt(iSource, pTree->GetSelectedNode());
		AssertInt(-1, pTree->FindNodeRow(iTile));

		//Map stayed open: opening Source shows it open.
		pTree->Toggle(iSource);
		AssertString("0,1,2,3,4,5", TreeRows(pTree, &sz));

		//Activating a node with children opens or closes it, and the listeners are told; a node without is only told.
		szLog.Clear();
		pTree->SelectNode(iMap);
		pTree->Activate();
		AssertFalse(pTree->IsExpanded(iMap));
		AssertString("0,1,2,4,5", TreeRows(pTree, &sz));
		pTree->SelectNode(iMain);
		pTree->Activate();
		AssertString("0,1,2,4,5", TreeRows(pTree, &sz));
		AssertString("Selected;Activated;Selected;Activated;", szLog.Text());

		//Left closes an open node or goes to the node it is in; right opens a closed node or goes into an open one.
		pTree->SelectNode(iMain);
		pTree->Left();
		AssertInt(iSource, pTree->GetSelectedNode());
		pTree->Left();
		AssertFalse(pTree->IsExpanded(iSource));
		AssertInt(iSource, pTree->GetSelectedNode());
		pTree->Left();
		AssertInt(iProject, pTree->GetSelectedNode());
		pTree->Right();
		AssertInt(iSource, pTree->GetSelectedNode());
		pTree->Right();
		AssertTrue(pTree->IsExpanded(iSource));
		pTree->Right();
		AssertInt(iMap, pTree->GetSelectedNode());

		//A press on a chevron opens or closes its node; on the name it only selects.
		pTree->ExpandAll();
		AssertString("0,1,2,3,4,5", TreeRows(pTree, &sz));
		pTestWindow->Layout();
		sPosition = pTree->GetPosition();
		AssertTrue(pTree->GetRowBounds(1, &iTop, &iHeight));
		AssertTrue(pTree->IsOverChevron(1, 16 + 2));
		AssertFalse(pTree->IsOverChevron(1, 2));
		AssertFalse(pTree->IsOverChevron(3, 48 + 2));
		pTree->ActivateComponent(16 + 2, iTop - sPosition.y + 2);
		AssertInt(iSource, pTree->GetSelectedNode());
		AssertFalse(pTree->IsExpanded(iSource));
		AssertString("0,1,5", TreeRows(pTree, &sz));
		pTree->ActivateComponent(100, iTop - sPosition.y + 2);
		AssertFalse(pTree->IsExpanded(iSource));
		pTree->CollapseAll();
		AssertString("0,5", TreeRows(pTree, &sz));

		pTree->RemoveAllNodes();
		AssertInt(0, pTree->NumNodes());
		AssertInt(0, pTree->NumRows());
		AssertInt(TREE_NO_NODE, pTree->GetSelectedNode());

		pTree->GetSelectionEvent()->Remove(&cListener);
		pTree->GetActivationEvent()->Remove(&cListener);
		pTree = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		sz.Kill();
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree only has components for the rows in view.  Each shows its
// row's node: a chevron if the node has children, its icon, and its name
// in a label, or in a label for each part in a font of its own.  The
// tree is as wide as its widest row, which it works out from the fonts:
// the same as the row's labels are laid out to.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeRowComponents(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTreeRow>			pRow;
		Ptr<CFont>				pFont;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CImageCel>			pIcon;
		int32					iProject;
		int32					iSource;
		int32					iMain;
		int32					iHeader;
		int32					iTop;
		int32					iHeight;
		int32					iWidth;
		int32					iWidest;
		int32					i;
		size					uiName;
		const char*				aszNames[] = { "Main.cpp", "a b  c", "12: int F(void) { return G(1, 2) + 3; }", "\tTabbed\ttext", "", "x" };

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Rows Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFont = ReadLabelFont();
		pTheme = CreateTestTheme(pFont);
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pIcon = pTheme->GetImage(TI_DownChevron);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pTree);

		//Before it is laid out the tree has no components for its rows, and doesn't know where they are.
		iProject = pTree->AddNode(TREE_NO_NODE, "Project");
		iSource = pTree->AddNode(iProject, "Source", pIcon);
		iMain = pTree->AddNode(iSource, "Main.cpp");
		iHeader = pTree->AddNode(TREE_NO_NODE, "Header.h", pIcon);
		AssertTrue(pTree->AddNodeRange(iMain, 0, 4, pFont));
		AssertTrue(pTree->AddNodeRange(iMain, 5, 3, pFont));
		AssertSize(0, pTree->NumRowComponents());
		AssertFalse(pTree->GetRowBounds(0, &iTop, &iHeight));
		AssertTrue(pTree->GetRowComponent(0).IsNull());

		//Laid out, closed: a row for each node at the top, each with its component.
		pTestWindow->Layout();
		AssertInt(2, pTree->NumRows());
		AssertTrue(pTree->GetRowBounds(1, &iTop, &iHeight));
		AssertInt(pTree->GetPosition().y + iHeight, iTop);
		pRow = pTree->GetRowComponent(0);
		AssertTrue(pRow.IsNotNull());
		AssertInt(iProject, pRow->GetNode());
		AssertTrue(pRow->HasChevron());
		AssertFalse(pRow->HasIcon());
		AssertSize(1, pRow->NumLabels());
		AssertString("Project", pRow->GetLabel(0)->GetText());
		AssertInt(pTree->GetPosition().y, pRow->GetPosition().y);
		AssertInt(iHeight, pRow->GetActualSize().y);
		pRow = pTree->GetRowComponent(1);
		AssertInt(iHeader, pRow->GetNode());
		AssertFalse(pRow->HasChevron());
		AssertTrue(pRow->HasIcon());
		AssertString("Header.h", pRow->GetLabel(0)->GetText());
		AssertInt(iTop, pRow->GetPosition().y);
		AssertTrue(pTree->GetRowComponent(2).IsNull());

		//Opened, the rows below move down: each row's component shows the node that is now its row's.  A name with
		//ranges has a label for each range and for the text between them.
		pTree->ExpandAll();
		pTestWindow->Layout();
		AssertInt(4, pTree->NumRows());
		AssertInt(iSource, pTree->GetRowComponent(1)->GetNode());
		AssertTrue(pTree->GetRowComponent(1)->HasChevron());
		AssertTrue(pTree->GetRowComponent(1)->HasIcon());
		pRow = pTree->GetRowComponent(2);
		AssertInt(iMain, pRow->GetNode());
		AssertSize(3, pRow->NumLabels());
		AssertString("Main", pRow->GetLabel(0)->GetText());
		AssertString(".", pRow->GetLabel(1)->GetText());
		AssertString("cpp", pRow->GetLabel(2)->GetText());
		AssertTrue(pRow->GetLabel(3).IsNull());
		AssertInt(iHeader, pTree->GetRowComponent(3)->GetNode());
		AssertString("Header.h", pTree->GetRowComponent(3)->GetLabel(0)->GetText());

		//Each label is where the one before it ends, the first after the indent (two deep), the chevron's gap and no icon.
		AssertInt(pRow->GetLabel(0)->GetPosition().x + pRow->GetLabel(0)->GetActualSize().x, pRow->GetLabel(1)->GetPosition().x);
		AssertInt(pRow->GetLabel(1)->GetPosition().x + pRow->GetLabel(1)->GetActualSize().x, pRow->GetLabel(2)->GetPosition().x);
		AssertInt(pTree->GetPosition().x + 2 * pTheme->GetMetric(TM_TreeIndent) + pTheme->GetMetric(TM_TreeChevronWidth), pRow->GetLabel(0)->GetPosition().x);

		//The tree is as wide as its widest row needs and as tall as its rows: what it works out from the fonts is what
		//the rows' components need.
		iWidest = 0;
		for (i = 0; i < pTree->NumRows(); i++)
		{
			pRow = pTree->GetRowComponent(i);
			pRow->SetRequiredSize();
			iWidth = pRow->GetRequiredSize().x;
			if (iWidth > iWidest)
			{
				iWidest = iWidth;
			}
		}
		AssertInt(iWidest, pTree->GetDesiredSize().x);
		AssertInt(4 * iHeight, pTree->GetDesiredSize().y);

		//Closed again, the components of the rows that went show no node, and are kept for when rows come back.
		pTree->CollapseAll();
		pTestWindow->Layout();
		AssertInt(2, pTree->NumRows());
		AssertInt(iHeader, pTree->GetRowComponent(1)->GetNode());
		AssertTrue(pTree->GetRowComponent(2).IsNull());
		AssertSize(pTree->NumRowComponents() + 2, pTree->NumComponents());

		//One node of each name, alone: as wide as its component needs, whatever is in the name.
		for (uiName = 0; uiName < sizeof(aszNames) / sizeof(aszNames[0]); uiName++)
		{
			pTree->RemoveAllNodes();
			pTree->AddNode(TREE_NO_NODE, aszNames[uiName], (uiName & 1) ? pIcon : Ptr<CImageCel>());
			pTestWindow->Layout();
			pRow = pTree->GetRowComponent(0);
			AssertTrue(pRow.IsNotNull());
			pRow->SetRequiredSize();
			AssertInt(pRow->GetRequiredSize().x, pTree->GetDesiredSize().x);
		}

		pRow = NULL;
		pIcon = NULL;
		pFont = NULL;
		pTree = NULL;
		pTheme = NULL;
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
// The showing event is called the first time each node's row is made,
// only for the nodes in view, and the ranges its listener gives the
// node then are the row's labels.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeShowingEvent(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CScrollPane>		pScrollPane;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		CChars					szName;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CTreeRow>			pRow;
		Ptr<CFont>				pFont;
		int32					i;
		int32					iFirst;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Showing Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFont = ReadLabelFont();
		pTheme = CreateTestTheme(pFont);
		CJewelTheme::SetImages(pTheme, pTestWindow);
		cListener.mpFont = GenerateMenuFont(pTestWindow);
		pScrollPane = OTMalloc<CScrollPane>(pTestWindow, CreateScrollPaneTheme(CreateScrollBarImages()));
		pTestWindow->SetContainer(pScrollPane);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->SetAlignment(CSH_Stretch, CSV_Top);
		pTree->GetShowingEvent()->Add(&cListener, &CTestTreeListener::NodeShowing);
		pScrollPane->SetContent(pTree);

		iFirst = TREE_NO_NODE;
		for (i = 0; i < 100; i++)
		{
			szName.Init("Node ");
			szName.Append(i);
			if (i == 0)
			{
				iFirst = pTree->AddNode(TREE_NO_NODE, szName.Text());
				AssertTrue(pTree->AddNodeRange(iFirst, 5, 1, pFont));
			}
			else
			{
				pTree->AddNode(TREE_NO_NODE, szName.Text());
			}
			szName.Kill();
		}
		AssertString("", szLog.Text());

		//Laid out, only the rows in view are made, each node's showing called once; its ranges are the listener's.
		pTestWindow->Layout();
		AssertTrue(szLog.StartsWith("Showing 0;Showing 1;"));
		AssertFalse(szLog.Contains("Showing 99;"));
		pRow = pTree->GetRowComponent(0);
		AssertTrue(pRow.IsNotNull());
		AssertSize(2, pRow->NumLabels());
		AssertString("N", pRow->GetLabel(0)->GetText());
		AssertTrue(pRow->GetLabel(0)->GetFont() == cListener.mpFont);
		AssertString("ode 0", pRow->GetLabel(1)->GetText());
		szLog.Clear();
		pTestWindow->Layout();
		AssertString("", szLog.Text());

		//Scrolled to the end, the nodes come into view are told; those told before aren't again.
		pScrollPane->SetScrollPosition(0, pTree->GetDesiredSize().y);
		pTestWindow->Layout();
		AssertTrue(szLog.Contains("Showing 99;"));
		AssertFalse(szLog.Contains("Showing 0;"));
		pScrollPane->SetScrollPosition(0, 0);
		szLog.Clear();
		pTestWindow->Layout();
		AssertString("", szLog.Text());

		//Its ranges cleared, a node's name is in its own font.
		pTree->ClearNodeRanges(iFirst);
		pTestWindow->Layout();
		AssertSize(1, pTree->GetRowComponent(0)->NumLabels());

		pRow = NULL;
		cListener.mpFont = NULL;
		pFont = NULL;
		pTree = NULL;
		pScrollPane = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A struck through node, as IntelliJ strikes out an excluded usage: a
// line one pixel high across each part of its name, in that part's
// font's colour, a third of the ascent above the baseline.  Its width
// doesn't change, and struck through no more its lines aren't drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeStruckNodes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTreeRow>			pRow;
		Ptr<CFont>				pFont;
		Ptr<CFont>				pRed;
		Ptr<CFontColours>		pColours;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CLabel>				pLabel;
		Ptr<CCanvas>			pStrike;
		ARGB32					sRed;
		CInt32Rect				cLine;
		int32					iExcluded;
		int32					iKept;
		int32					iWidth;
		int32					iAscent;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Struck Window", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x2B, (uint8)0x2D, (uint8)0x30)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFont = ReadLabelFont();
		pTheme = CreateTestTheme(pFont);
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pColours = OTMalloc<CFontColours>(pFont);
		sRed = Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)255);
		pRed = pColours->GetFont(sRed);
		AssertInt(sRed, pRed->GetColour());
		AssertInt(FONT_COLOURS_WHITE, pFont->GetColour());
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pTree);

		iExcluded = pTree->AddNode(TREE_NO_NODE, "12: Excluded line");
		AssertTrue(pTree->AddNodeRange(iExcluded, 4, 8, pRed));
		iKept = pTree->AddNode(TREE_NO_NODE, "13: Kept line");
		AssertFalse(pTree->IsNodeStruck(iExcluded));
		AssertFalse(pTree->IsNodeStruck(TREE_NO_NODE));
		pTestWindow->Layout();
		iWidth = pTree->GetDesiredSize().x;
		pRow = pTree->GetRowComponent(0);
		AssertInt(iExcluded, pRow->GetNode());
		AssertSize(3, pRow->NumLabels());
		AssertFalse(pRow->IsStruck());
		AssertTrue(pRow->GetStrike(0).IsNull());

		//Struck through: a line for each label, the range's red, the others the label's font's colour.
		pTree->SetNodeStruck(iExcluded, true);
		AssertTrue(pTree->IsNodeStruck(iExcluded));
		AssertFalse(pTree->IsNodeStruck(iKept));
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertInt(iWidth, pTree->GetDesiredSize().x);
		AssertTrue(pRow->IsStruck());
		AssertFalse(pTree->GetRowComponent(1)->IsStruck());
		AssertTrue(pTree->GetRowComponent(1)->GetStrike(0).IsNull());

		pLabel = pRow->GetLabel(1);
		AssertString("Excluded", pLabel->GetText());
		pStrike = pRow->GetStrike(1);
		AssertTrue(pStrike.IsNotNull());
		iAscent = pRed->GetAscent();
		AssertInt(pLabel->GetPosition().x, pStrike->GetPosition().x);
		AssertInt(pLabel->GetActualSize().x, pStrike->GetActualSize().x);
		AssertInt(1, pStrike->GetActualSize().y);
		AssertInt(pLabel->GetPosition().y + iAscent - iAscent / 3, pStrike->GetPosition().y);
		AssertTrue(pRow->IsChildDrawn(&pStrike));
		cLine.Init(pStrike->GetPosition().x, pStrike->GetPosition().y, pStrike->GetPosition().x + pStrike->GetActualSize().x, pStrike->GetPosition().y + 1);
		AssertTrue(cLine.GetWidth() > 0);
		AssertInt(0, CountPixelsNot(pTestWindow, &cLine, sRed));
		AssertTrue(pRow->GetStrike(0).IsNotNull());
		AssertTrue(pRow->GetStrike(2).IsNotNull());
		AssertInt(pRow->GetLabel(2)->GetPosition().x, pRow->GetStrike(2)->GetPosition().x);

		//Struck through no more: the lines aren't drawn, and the text there is the text's own.
		pTree->SetNodeStruck(iExcluded, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertFalse(pRow->IsStruck());
		AssertTrue(pRow->GetStrike(1).IsNull());
		AssertFalse(pRow->IsChildDrawn(&pStrike));
		AssertTrue(CountPixelsNot(pTestWindow, &cLine, sRed) > 0);

		pStrike = NULL;
		pLabel = NULL;
		pRow = NULL;
		pRed = NULL;
		pColours = NULL;
		pFont = NULL;
		pTree = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//Draws a block of its own colour the size of the space, 24 wide for the first node, none for the second and 40 for the
//others, and a stroke past the edges.
class CTestTreeRowDraw : public CTreeRowDraw
{
CONSTRUCTABLE(CTestTreeRowDraw);
DESTRUCTABLE(CTestTreeRowDraw);
public:
	ARGB32	msColour;

	void	Init(ARGB32 sColour) { PreInit(); CTreeRowDraw::Init(); msColour = sColour; PostInit(); }
	void	Class(void) override { CTreeRowDraw::Class(); U_UInt32(msColour); }

	int32	GetRowDrawWidth(int32 iNode) override { return (iNode == 0) ? 24 : ((iNode == 1) ? 0 : 40); }

	void	DrawRow(int32 iNode, CImageDraw* pcDraw, SInt32Vec2 sOrigin, int32 iHeight) override
	{
		pcDraw->SetColour(msColour);
		pcDraw->DrawRectangle(sOrigin.x, sOrigin.y, sOrigin.x + GetRowDrawWidth(iNode), sOrigin.y + iHeight);
		pcDraw->DrawStroke(sOrigin.x + 5, sOrigin.y - 50, sOrigin.x + 100, sOrigin.y + 100, 2);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The owner's drawing before the names: each node's as wide as it says,
// its name moved along by it, and nothing drawn past the space.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeRowDraw(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTreeRow>			pRow;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		Ptr<CWindowTheme>		pTheme;
		ARGB32					sRed;
		CInt32Rect				cSpace;
		int32					iLeft;
		int32					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Draw Window", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x2B, (uint8)0x2D, (uint8)0x30)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pTree);
		pTree->AddNode(TREE_NO_NODE, "First");
		pTree->AddNode(TREE_NO_NODE, "Second");
		pTree->AddNode(TREE_NO_NODE, "Third");
		pTestWindow->Layout();
		iLeft = pTree->GetNameLeft(0);
		AssertTrue(pTree->GetRowComponent(0)->GetDrawing().IsNull());

		sRed = Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)255);
		pTree->SetRowDraw(OTMalloc<CTestTreeRowDraw>(sRed));
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertInt(iLeft + 24, pTree->GetNameLeft(0));
		AssertInt(iLeft, pTree->GetNameLeft(1));
		AssertInt(iLeft + 40, pTree->GetNameLeft(2));
		AssertTrue(pTree->GetRowComponent(1)->GetDrawing().IsNull());
		for (i = 0; i < 3; i += 2)
		{
			pRow = pTree->GetRowComponent(i);
			AssertInt(pRow->GetPosition().x + iLeft + ((i == 0) ? 24 : 40), pRow->GetLabel(0)->GetPosition().x);
			pRow->GetDrawing()->GetActualBounds(&cSpace);
			AssertInt((i == 0) ? 24 : 40, cSpace.GetWidth());
			AssertInt(pRow->GetActualSize().y, cSpace.GetHeight());
			AssertInt(0, CountPixelsNot(pTestWindow, &cSpace, sRed));

			//Past it, the row's own: nothing red.
			cSpace.Init(cSpace.GetLeft() - 3, cSpace.GetTop(), cSpace.GetLeft(), cSpace.GetBottom());
			AssertInt(cSpace.GetWidth() * cSpace.GetHeight(), CountPixelsNot(pTestWindow, &cSpace, sRed));
		}

		//Another in its place.
		pTree->SetRowDraw(OTMalloc<CTestTreeRowDraw>(Set32BitColour((uint8)0, (uint8)255, (uint8)0, (uint8)255)));
		pTestWindow->Layout();
		pTestWindow->Paint();
		pTree->GetRowComponent(2)->GetDrawing()->GetActualBounds(&cSpace);
		AssertInt(0, CountPixelsNot(pTestWindow, &cSpace, Set32BitColour((uint8)0, (uint8)255, (uint8)0, (uint8)255)));

		//None again.
		pTree->SetRowDraw(NULL);
		pTestWindow->Layout();
		AssertInt(iLeft, pTree->GetNameLeft(0));
		AssertFalse(pTree->GetRowComponent(0)->IsChildDrawn(&pTree->GetRowComponent(0)->GetDrawing()));

		pTestWindow->Kill();
	}
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A hundred thousand nodes, all open, in a scroll pane: the tree is as
// tall as all of them, but has no more components than the rows the
// scroll pane shows, however far it is scrolled.  Rows are found, shown
// and selected by where their heights put them.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeManyRows(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CScrollPane>		pScrollPane;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTreeRow>			pRow;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;
		Ptr<CWindowTheme>		pTheme;
		CChars					sz;
		int32					iRoot;
		int32					iTop;
		int32					iHeight;
		int32					iShown;
		int32					i;
		size					uiComponents;
		SInt32Vec2				sPosition;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Many Rows Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pScrollPane = OTMalloc<CScrollPane>(pTestWindow, CreateScrollPaneTheme(CreateScrollBarImages()));
		pTestWindow->SetContainer(pScrollPane);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->SetAlignment(CSH_Stretch, CSV_Top);
		pScrollPane->SetContent(pTree);

		sz.Init();
		iRoot = pTree->AddNode(TREE_NO_NODE, "Root");
		for (i = 1; i < 100000; i++)
		{
			sz.Clear();
			sz.Append("Node ");
			sz.Append(i);
			pTree->AddNode(iRoot, sz.Text(), NULL, i);
		}
		pTree->SetExpanded(iRoot, true);
		pTestWindow->Layout();
		AssertInt(100000, pTree->NumRows());
		AssertTrue(pTree->GetRowBounds(0, &iTop, &iHeight));
		AssertInt(100000 * iHeight, pTree->GetDesiredSize().y);

		//As many components as rows the 200 high window shows (made a few at a time), and no more.
		iShown = (200 + iHeight - 1) / iHeight;
		uiComponents = pTree->NumRowComponents();
		AssertTrue((uiComponents >= (size)iShown) && (uiComponents < (size)iShown + 8));
		AssertSize(uiComponents + 2, pTree->NumComponents());
		AssertInt(0, pTree->GetRowComponent(0)->GetNode());
		AssertString("Node 1", pTree->GetRowComponent(1)->GetLabel(0)->GetText());
		AssertTrue(pTree->GetRowComponent(iShown - 1).IsNotNull());
		AssertTrue(pTree->GetRowComponent(iShown).IsNull());
		AssertTrue(pTree->GetRowComponent(99999).IsNull());

		//The last row shown: the same components now show the last rows, where their heights put them.
		AssertTrue(pTree->Select(99999));
		pTree->ShowRow(99999);
		pTestWindow->Layout();
		AssertInt(100000 * iHeight - 200, pScrollPane->GetScrollPosition().y);
		AssertSize(uiComponents, pTree->NumRowComponents());
		AssertSize(uiComponents + 2, pTree->NumComponents());
		pRow = pTree->GetRowComponent(99999);
		AssertTrue(pRow.IsNotNull());
		AssertString("Node 99999", pRow->GetLabel(0)->GetText());
		AssertInt(200 - iHeight, pRow->GetPosition().y);
		AssertTrue(pTree->GetRowBounds(99999, &iTop, &iHeight));
		AssertInt(200 - iHeight, iTop);
		AssertTrue(pTree->GetRowComponent(0).IsNull());
		AssertTrue(pTree->GetRowComponent(99999 - iShown).IsNull());
		AssertTrue(pTree->GetRowComponent(99999 - iShown + 2).IsNotNull());

		//The row at a point is found from its height, and a press there selects it.
		sPosition = pTree->GetPosition();
		AssertInt(99999, pTree->FindRowAt(50, 200 - 1));
		AssertInt(99998, pTree->FindRowAt(50, 200 - iHeight - 1));
		AssertInt(-1, pTree->FindRowAt(50, 200));
		pTree->ActivateComponent(50, 200 - iHeight - 1 - sPosition.y);
		AssertInt(99998, pTree->GetSelected());
		AssertLong(99998, pTree->GetNodeData(pTree->GetSelectedNode()));

		//The keys move the selection over rows that have no components until they are scrolled to.
		pTree->DocumentHome();
		pTestWindow->Layout();
		AssertInt(0, pTree->GetSelected());
		AssertInt(0, pScrollPane->GetScrollPosition().y);
		AssertInt(0, pTree->GetRowComponent(0)->GetNode());
		pTree->PageDown();
		pTree->PageDown();
		pTestWindow->Layout();
		AssertTrue(pTree->GetSelected() > iShown);
		AssertTrue(pTree->GetRowComponent(pTree->GetSelected()).IsNotNull());
		AssertInt(pTree->GetSelected(), pTree->GetRowComponent(pTree->GetSelected())->GetNode());
		AssertSize(uiComponents, pTree->NumRowComponents());

		//Closed, there is one row, and the rest of the components show no node.
		pTree->SetExpanded(iRoot, false);
		pTestWindow->Layout();
		AssertInt(1, pTree->NumRows());
		AssertInt(iRoot, pTree->GetSelectedNode());
		AssertInt(iHeight, pTree->GetDesiredSize().y);
		AssertInt(iRoot, pTree->GetRowComponent(0)->GetNode());
		AssertTrue(pTree->GetRowComponent(1).IsNull());
		AssertSize(uiComponents, pTree->NumRowComponents());

		sz.Kill();
		pRow = NULL;
		pTree = NULL;
		pScrollPane = NULL;
		pTheme = NULL;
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
// Typing finds a row of a tree by its node's text: only the nodes that
// can be seen are found.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTypeToFind(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CScrollPane>		pScrollPane;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;
		CChars					sz;
		int32					iProject;
		int32					iSource;
		int32					iMap;
		int32					iMain;
		int32					iHeader;

		sz.Init();
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Find Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pScrollPane = OTMalloc<CScrollPane>(pTestWindow, CreateScrollPaneTheme(CreateScrollBarImages()));
		pTestWindow->SetContainer(pScrollPane);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pScrollPane->SetContent(pTree);

		iProject = pTree->AddNode(TREE_NO_NODE, "Project");
		iSource = pTree->AddNode(iProject, "Source");
		iMap = pTree->AddNode(iSource, "Map.cpp");
		iMain = pTree->AddNode(iSource, "Main.cpp");
		iHeader = pTree->AddNode(iProject, "Header.h");
		pTree->SetExpanded(iProject, true);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTree);

		AssertTrue(pTree->GetRowText(1, &sz));
		AssertString("Source", sz.Text());
		AssertFalse(pTree->GetRowText(3, &sz));

		//Source is closed, so Main.cpp in it isn't a row and isn't found: "m" finds nothing but "h" finds the header.
		pTree->SetTypeToFind(true);
		pTree->SelectNode(iProject);
		pTestWindow->InputPrintable('m', true);
		AssertTrue(pTree->IsFinding());
		AssertFalse(pTree->IsFindMatched());
		AssertInt(iProject, pTree->GetSelectedNode());
		pTestWindow->InputCommand(CIC_Backspace, true);
		AssertFalse(pTree->IsFinding());
		pTestWindow->InputPrintable('h', true);
		AssertTrue(pTree->IsFindMatched());
		AssertInt(iHeader, pTree->GetSelectedNode());
		AssertTrue(pScrollPane->GetNote() == pTree->GetFindNote());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pTree->IsFinding());

		//Open, its files are found, the next with down.
		pTree->SetExpanded(iSource, true);
		pTree->SelectNode(iProject);
		pTestWindow->InputPrintable('m', true);
		AssertInt(iMap, pTree->GetSelectedNode());
		pTestWindow->InputPrintable('a', true);
		AssertInt(iMap, pTree->GetSelectedNode());
		pTestWindow->InputCommand(CIC_Down, true);
		AssertInt(iMain, pTree->GetSelectedNode());
		pTestWindow->InputPrintable('i', true);
		AssertString("mai", pTree->GetFindText());
		AssertInt(iMain, pTree->GetSelectedNode());
		pTree->StopFinding();
		AssertTrue(pScrollPane->GetNote().IsNull());

		sz.Kill();
		pTree = NULL;
		pScrollPane = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The expanded event is called when a node is opened: by SetExpanded, by
// Toggle, by the right key; not when it is closed, opened again while
// open, or by ExpandAll.  A listener that adds the node's children then
// has them shown.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeExpandedEvent(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		CChars					sz;
		int32					iCaller;
		int32					iLeaf;
		Ptr<CWindowTheme>		pTheme;

		szLog.Init();
		sz.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->GetExpandedEvent()->Add(&cListener, &CTestTreeListener::NodeExpanded);
		pTestWindow->SetContainer(pTree);

		iCaller = pTree->AddNode(TREE_NO_NODE, "Caller");
		pTree->AddNode(iCaller, "...");
		iLeaf = pTree->AddNode(TREE_NO_NODE, "Leaf");
		pTestWindow->Layout();
		AssertString("0,2", TreeRows(pTree, &sz));
		AssertString("", szLog.Text());

		//Opened: told once; closed and opened while open: not told.
		pTree->SetExpanded(iCaller, true);
		AssertString("Expanded 0;", szLog.Text());
		AssertString("0,1,2", TreeRows(pTree, &sz));
		pTree->SetExpanded(iCaller, true);
		pTree->SetExpanded(iCaller, false);
		AssertString("Expanded 0;", szLog.Text());

		//Toggle and the right key open too.
		pTree->Toggle(iCaller);
		AssertString("Expanded 0;Expanded 0;", szLog.Text());
		pTree->Toggle(iCaller);
		pTree->SelectNode(iCaller);
		pTestWindow->GetFocus()->SetFocus(pTree);
		pTestWindow->InputCommand(CIC_Right, true);
		AssertTrue(pTree->IsExpanded(iCaller));
		AssertString("Expanded 0;Expanded 0;Expanded 0;", szLog.Text());

		//A node with no children yet is given them by the listener as it is opened, and they are rows.
		szLog.Clear();
		AssertFalse(pTree->HasChildren(iLeaf));
		pTree->SetExpanded(iLeaf, true);
		AssertString("Expanded 2;", szLog.Text());
		AssertTrue(pTree->HasChildren(iLeaf));
		AssertString("0,1,2,3", TreeRows(pTree, &sz));

		//ExpandAll opens without telling.
		pTree->CollapseAll();
		szLog.Clear();
		pTree->ExpandAll();
		AssertString("", szLog.Text());
		AssertString("0,1,2,3", TreeRows(pTree, &sz));

		//Enter on a node with children closes it, and opens it again, telling the listeners it was activated each time;
		//once activation doesn't toggle it only tells them, and the left key still closes the node.
		pTree->GetActivationEvent()->Add(&cListener, &CTestTreeListener::ItemActivated);
		AssertTrue(pTree->IsActivationToggles());
		pTree->SelectNode(iCaller);
		szLog.Clear();
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertFalse(pTree->IsExpanded(iCaller));
		AssertString("Activated;", szLog.Text());
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pTree->IsExpanded(iCaller));
		AssertString("Activated;Expanded 0;Activated;", szLog.Text());
		pTree->SetActivationToggles(false);
		AssertFalse(pTree->IsActivationToggles());
		szLog.Clear();
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertTrue(pTree->IsExpanded(iCaller));
		AssertString("Activated;", szLog.Text());
		pTestWindow->InputCommand(CIC_Left, true);
		AssertFalse(pTree->IsExpanded(iCaller));
		pTree->GetActivationEvent()->Remove(&cListener);

		pTree->GetExpandedEvent()->Remove(&cListener);
		sz.Kill();
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// * opens every closed node in view by a level, each press a level more,
// telling the expanded event's listeners of each; with nothing closed in
// view it does nothing.  While a row is being found by typing, * is typed.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeExpandLevel(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		CTestTreeListener		cListener;
		SDataTestRefWindow		cData;
		CPointer				pNull;
		CChars					szLog;
		CChars					sz;
		int32					iProject;
		int32					iSource;
		int32					iInclude;
		int32					iOther;
		int32					iNotes;
		Ptr<CWindowTheme>		pTheme;

		szLog.Init();
		sz.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->GetExpandedEvent()->Add(&cListener, &CTestTreeListener::NodeExpanded);
		pTestWindow->SetContainer(pTree);

		iProject = pTree->AddNode(TREE_NO_NODE, "Project");		//0
		iSource = pTree->AddNode(iProject, "Source");			//1
		pTree->AddNode(iSource, "Map.cpp");						//2
		pTree->AddNode(iSource, "Main.cpp");					//3
		iInclude = pTree->AddNode(iProject, "Include");			//4
		pTree->AddNode(iInclude, "Header.h");					//5
		iOther = pTree->AddNode(TREE_NO_NODE, "Other");			//6
		iNotes = pTree->AddNode(iOther, "Notes");				//7
		pTree->AddNode(iNotes, "Notes.txt");					//8
		pTestWindow->Layout();
		pTree->SelectNode(iProject);
		pTestWindow->GetFocus()->SetFocus(pTree);
		AssertString("0,6", TreeRows(pTree, &sz));

		pTestWindow->InputPrintable('*', true);
		AssertString("0,1,4,6,7", TreeRows(pTree, &sz));
		AssertString("Expanded 0;Expanded 6;", szLog.Text());
		AssertFalse(pTree->IsExpanded(iSource));
		pTestWindow->InputPrintable('*', true);
		AssertString("0,1,2,3,4,5,6,7,8", TreeRows(pTree, &sz));
		AssertString("Expanded 0;Expanded 6;Expanded 1;Expanded 4;Expanded 7;", szLog.Text());
		AssertSize(0, pTree->ExpandLevel());
		AssertString("Expanded 0;Expanded 6;Expanded 1;Expanded 4;Expanded 7;", szLog.Text());

		//A node closed inside an open one opens with the next press; one closed inside a closed one waits for another.
		pTree->SetExpanded(iSource, false);
		pTree->SetExpanded(iOther, false);
		AssertString("0,1,4,5,6", TreeRows(pTree, &sz));
		szLog.Clear();
		AssertSize(2, pTree->ExpandLevel());
		AssertString("Expanded 1;Expanded 6;", szLog.Text());
		AssertString("0,1,2,3,4,5,6,7,8", TreeRows(pTree, &sz));

		//While finding, * is part of the pattern.
		pTree->CollapseAll();
		pTree->SetTypeToFind(true);
		pTestWindow->InputPrintable('o', true);
		pTestWindow->InputPrintable('*', true);
		AssertString("o*", pTree->GetFindText());
		AssertString("0,6", TreeRows(pTree, &sz));
		pTree->StopFinding();
		pTestWindow->InputPrintable('*', true);
		AssertFalse(pTree->IsFinding());
		AssertString("0,1,4,6,7", TreeRows(pTree, &sz));

		pTree->GetExpandedEvent()->Remove(&cListener);
		sz.Kill();
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A node can have a check box, between its chevron and its icon, which
// moves its name along.  A press on the box or space on the selected node
// ticks or clears it and tells the checked event's listeners; setting it
// from code doesn't tell them, and space on a node without a box
// activates it as in a list.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeCheckBoxes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTreeRow>			pRow;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		Ptr<CWindowTheme>		pTheme;
		CColourFormatHelper		cFormat;
		SInt32Vec2				sPosition;
		int32					iFile;
		int32					iFirst;
		int32					iSecond;
		int32					iNameLeft;
		int32					iWidth;
		int32					iBox;
		int32					iTop;
		int32					iHeight;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Check Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTestWindow->GetColourFormat(&cFormat);
		pTheme->SetCheckBoxImages(CJewelImageGenerator::CreateCheckBoxImages(&cFormat));
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->GetCheckedEvent()->Add(&cListener, &CTestTreeListener::NodeChecked);
		pTree->GetActivationEvent()->Add(&cListener, &CTestTreeListener::ItemActivated);
		pTestWindow->SetContainer(pTree);

		iFile = pTree->AddNode(TREE_NO_NODE, "Shapes.cpp");
		iFirst = pTree->AddNode(iFile, "12: Draw();");
		iSecond = pTree->AddNode(iFile, "40: Fill();");
		pTree->SetExpanded(iFile, true);
		pTestWindow->Layout();
		iNameLeft = pTree->GetNameLeft(iFirst);
		iWidth = pTree->GetDesiredSize().x;
		AssertFalse(pTree->IsNodeCheckable(iFirst));
		AssertFalse(pTree->IsNodeChecked(iFirst));

		//Given boxes, set from code: no one is told, the names move along by the box and its gap.
		iBox = pTheme->GetCheckBoxImages()->GetCel(false, CBS_Normal)->GetSubImage()->GetFullWidth() + pTheme->GetMetric(TM_CheckBoxGap);
		pTree->SetNodeChecked(iFirst, true);
		pTree->SetNodeChecked(iSecond, false);
		pTestWindow->Layout();
		AssertString("", szLog.Text());
		AssertTrue(pTree->IsNodeCheckable(iFirst));
		AssertTrue(pTree->IsNodeChecked(iFirst));
		AssertTrue(pTree->IsNodeCheckable(iSecond));
		AssertFalse(pTree->IsNodeChecked(iSecond));
		AssertFalse(pTree->IsNodeCheckable(iFile));
		AssertInt(iNameLeft + iBox, pTree->GetNameLeft(iFirst));
		AssertInt(iWidth + iBox, pTree->GetDesiredSize().x);
		pRow = pTree->GetRowComponent(1);
		AssertInt(iFirst, pRow->GetNode());
		AssertTrue(pRow->HasCheck());
		AssertFalse(pTree->GetRowComponent(0)->HasCheck());
		AssertInt(pTree->GetNameLeft(iFirst), pRow->GetLabel(0)->GetPosition().x - pTree->GetPosition().x);

		//A press on the second's box ticks it and tells; a press on its name only selects.
		sPosition = pTree->GetPosition();
		AssertTrue(pTree->GetRowBounds(2, &iTop, &iHeight));
		AssertFalse(pTree->IsOverCheck(0, 16 + 16 + 2));
		AssertTrue(pTree->IsOverCheck(2, 16 + 16 + 2));
		AssertFalse(pTree->IsOverCheck(2, 16 + 2));
		pTree->ActivateComponent(16 + 16 + 2, iTop - sPosition.y + 2);
		AssertTrue(pTree->IsNodeChecked(iSecond));
		AssertInt(iSecond, pTree->GetSelectedNode());
		AssertString("Checked 2;", szLog.Text());
		pTree->ActivateComponent(200, iTop - sPosition.y + 2);
		AssertTrue(pTree->IsNodeChecked(iSecond));
		AssertString("Checked 2;", szLog.Text());

		//Space clears the selected node's box; on the file's row, with none, it activates it.
		pTestWindow->GetFocus()->SetFocus(pTree);
		szLog.Clear();
		pTestWindow->InputCommand(CIC_Space, true);
		AssertFalse(pTree->IsNodeChecked(iSecond));
		AssertString("Checked 2;", szLog.Text());
		pTree->SelectNode(iFile);
		szLog.Clear();
		pTestWindow->InputCommand(CIC_Space, true);
		AssertString("Activated;", szLog.Text());

		//Taken away, the name goes back.
		pTree->RemoveNodeCheck(iFirst);
		pTestWindow->Layout();
		AssertFalse(pTree->IsNodeCheckable(iFirst));
		AssertFalse(pTree->IsNodeChecked(iFirst));
		AssertInt(iNameLeft, pTree->GetNameLeft(iFirst));
		AssertFalse(pTree->ToggleNodeChecked(iFirst));
		AssertTrue(pTree->ToggleNodeChecked(iSecond));
		AssertTrue(pTree->IsNodeChecked(iSecond));

		pTree->GetActivationEvent()->Remove(&cListener);
		pTree->GetCheckedEvent()->Remove(&cListener);
		szLog.Kill();
		pRow = NULL;
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tree several of whose rows can be selected, in a theme with check
// boxes.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CTreeContainer> TestTreeOfSeveral(Ptr<CWindow> pWindow, Ptr<CWindowTheme>& pTheme)
{
	Ptr<CTreeContainer>	pTree;
	CColourFormatHelper	cFormat;

	pTheme = CreateTestTheme(ReadLabelFont());
	CJewelTheme::SetImages(pTheme, pWindow);
	pWindow->GetColourFormat(&cFormat);
	pTheme->SetCheckBoxImages(CJewelImageGenerator::CreateCheckBoxImages(&cFormat));
	pTree = OTMalloc<CTreeContainer>(pWindow, pTheme);
	pTree->SetMultiSelect(true);
	return pTree;
}


//////////////////////////////////////////////////////////////////////////
//
// Nested check boxes: a node stands for the boxes under it, given one
// when they have been made, ticked while they all are and partly while
// some are, however deep.  Ticking it ticks them all, a partly ticked one
// too, and clearing it clears them; the listeners are told once.  A node
// under it without a box is left out of it.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeNestedChecks(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		Ptr<CWindowTheme>		pTheme;
		CColourFormatHelper		cFormat;
		int32					iRoot;
		int32					iFolder;
		int32					iFirst;
		int32					iSecond;
		int32					iThird;
		int32					iPlain;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Nested Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTestWindow->GetColourFormat(&cFormat);
		pTheme->SetCheckBoxImages(CJewelImageGenerator::CreateCheckBoxImages(&cFormat));
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->SetChecksNested(true);
		pTree->GetCheckedEvent()->Add(&cListener, &CTestTreeListener::NodeChecked);
		pTestWindow->SetContainer(pTree);

		iRoot = pTree->AddNode(TREE_NO_NODE, "Changes");
		iFolder = pTree->AddNode(iRoot, "Folder");
		iFirst = pTree->AddNode(iFolder, "A.cpp");
		iSecond = pTree->AddNode(iFolder, "B.cpp");
		iThird = pTree->AddNode(iRoot, "C.cpp");
		iPlain = pTree->AddNode(iRoot, "3 more");
		pTree->SetNodeChecked(iFirst, true);
		pTree->SetNodeChecked(iSecond, false);
		pTree->SetNodeChecked(iThird, true);
		AssertFalse(pTree->IsNodeCheckable(iRoot));
		pTree->UpdateNestedChecks();
		pTree->ExpandAll();
		pTestWindow->Layout();
		AssertTrue(pTree->IsNodeCheckable(iRoot));
		AssertFalse(pTree->IsNodeChecked(iFolder));
		AssertTrue(pTree->IsNodePartlyChecked(iFolder));
		AssertTrue(pTree->IsNodePartlyChecked(iRoot));
		AssertFalse(pTree->IsNodeCheckable(iPlain));
		AssertTrue(pTree->GetRowComponent(0)->HasCheck());

		//The last one under it ticked: all of it is.
		AssertTrue(pTree->ToggleNodeChecked(iSecond));
		AssertTrue(pTree->IsNodeChecked(iFolder));
		AssertFalse(pTree->IsNodePartlyChecked(iFolder));
		AssertTrue(pTree->IsNodeChecked(iRoot));
		AssertString("Checked 3;", szLog.Text());

		//Cleared from the top, then a partly ticked node ticks what is left.
		szLog.Clear();
		AssertTrue(pTree->ToggleNodeChecked(iRoot));
		AssertFalse(pTree->IsNodeChecked(iFirst));
		AssertFalse(pTree->IsNodeChecked(iThird));
		AssertFalse(pTree->IsNodeChecked(iRoot));
		AssertFalse(pTree->IsNodePartlyChecked(iRoot));
		AssertString("Checked 0;", szLog.Text());
		AssertTrue(pTree->ToggleNodeChecked(iFirst));
		AssertTrue(pTree->IsNodePartlyChecked(iRoot));
		AssertTrue(pTree->ToggleNodeChecked(iFolder));
		AssertTrue(pTree->IsNodeChecked(iSecond));
		AssertFalse(pTree->IsNodeChecked(iThird));
		AssertTrue(pTree->IsNodeChecked(iFolder));
		AssertTrue(pTree->IsNodePartlyChecked(iRoot));
		AssertFalse(pTree->IsNodePartlyChecked(-1));

		pTree->GetCheckedEvent()->Remove(&cListener);
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer at x across the tree and the middle of iRow, or under the
// last row for one past it.
//
//////////////////////////////////////////////////////////////////////////
static void TestTreePoint(Ptr<CWindow> pWindow, Ptr<CTreeContainer> pTree, int32 iRow, int32 x)
{
	int32	iTop;
	int32	iHeight;

	AssertTrue(pTree->GetRowBounds(0, &iTop, &iHeight));
	pWindow->PointerMoved(pTree->GetPosition().x + x, iTop + iRow * iHeight + iHeight / 2);
}


static void TestTreePress(Ptr<CWindow> pWindow, Ptr<CTreeContainer> pTree, int32 iRow, int32 x)
{
	TestTreePoint(pWindow, pTree, iRow, x);
	pWindow->InputCommand(CIC_ActivateComponent, true);
}


static void TestTreeClick(Ptr<CWindow> pWindow, Ptr<CTreeContainer> pTree, int32 iRow, int32 x)
{
	TestTreePress(pWindow, pTree, iRow, x);
	pWindow->InputCommand(CIC_ExecuteComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Cells that are check boxes: a press on one ticks it, selects nothing
// and tells of it, one beside it selects the row, and setting one tells
// nobody.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeCellCheckBoxes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		Ptr<CWindowTheme>		pTheme;
		CColourFormatHelper		cFormat;
		Ptr<CTreeRow>			pRow;
		CArrayInt				aiLefts;
		CArrayInt				aiWidths;
		int32					iFirst;
		int32					iSecond;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTheme = CreateTestTheme(ReadLabelFont());
		CJewelTheme::SetImages(pTheme, pTestWindow);
		pTestWindow->GetColourFormat(&cFormat);
		pTheme->SetCheckBoxImages(CJewelImageGenerator::CreateCheckBoxImages(&cFormat));
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		pTree->GetCellCheckedEvent()->Add(&cListener, &CTestTreeListener::CellChecked);
		pTestWindow->SetContainer(pTree);
		AssertTrue(pTree->SetNumColumns(2));
		aiLefts.Init();
		aiWidths.Init();
		aiLefts.Add(100);
		aiLefts.Add(150);
		aiWidths.Add(40);
		aiWidths.Add(40);
		pTree->SetColumnBounds(90, &aiLefts, &aiWidths);
		aiWidths.Kill();
		aiLefts.Kill();
		iFirst = pTree->AddNode(TREE_NO_NODE, "Box01");
		iSecond = pTree->AddNode(TREE_NO_NODE, "Sphere01");
		pTree->SetCellText(iFirst, 0, "text");
		pTree->SetCellChecked(iFirst, 1, false);
		pTree->SetCellChecked(iSecond, 0, true);
		pTree->SetCellChecked(iSecond, 1, false);
		pTree->SetCellChecked(iSecond, 2, true);  //No such column.
		pTestWindow->Layout();
		AssertString("", szLog.Text());
		AssertFalse(pTree->IsCellCheckable(iFirst, 0));
		AssertFalse(pTree->IsCellChecked(iFirst, 0));
		AssertTrue(pTree->IsCellCheckable(iFirst, 1));
		AssertTrue(pTree->IsCellChecked(iSecond, 0));
		AssertFalse(pTree->IsCellCheckable(iSecond, 2));

		pRow = pTree->GetRowComponent(0);
		AssertTrue(pRow->GetCellCheck(0).IsNull());
		AssertTrue(pRow->IsChildDrawn(&pRow->GetCell(0)));
		AssertFalse(pRow->IsChildDrawn(&pRow->GetCell(1)));
		AssertTrue(pRow->IsChildDrawn(&pRow->GetCellCheck(1)));
		AssertInt(150, pRow->GetCellCheck(1)->GetPosition().x - pTree->GetPosition().x);
		pRow = pTree->GetRowComponent(1);
		AssertTrue(pRow->GetCellCheck(0)->GetCel() == pTheme->GetCheckBoxImages()->GetCel(true, CBS_Normal));
		AssertTrue(pRow->GetCellCheck(1)->GetCel() == pTheme->GetCheckBoxImages()->GetCel(false, CBS_Normal));

		TestTreeClick(pTestWindow, pTree, 1, 152);
		AssertString("Cell 1,1;", szLog.Text());
		AssertTrue(pTree->IsCellChecked(iSecond, 1));
		AssertInt(-1, pTree->GetSelected());
		TestTreeClick(pTestWindow, pTree, 1, 102);
		AssertString("Cell 1,1;Cell 1,0;", szLog.Text());
		AssertFalse(pTree->IsCellChecked(iSecond, 0));
		pTestWindow->Layout();
		AssertTrue(pTree->GetRowComponent(1)->GetCellCheck(0)->GetCel() == pTheme->GetCheckBoxImages()->GetCel(false, CBS_Normal));

		//The text's cell and beside a box are the row.
		szLog.Clear();
		TestTreeClick(pTestWindow, pTree, 0, 102);
		AssertInt(iFirst, pTree->GetSelectedNode());
		TestTreeClick(pTestWindow, pTree, 1, 185);
		AssertInt(iSecond, pTree->GetSelectedNode());
		AssertString("", szLog.Text());

		pTree->RemoveAllNodes();
		iFirst = pTree->AddNode(TREE_NO_NODE, "Again");
		AssertFalse(pTree->IsCellCheckable(iFirst, 1));

		pTree->GetCellCheckedEvent()->Remove(&cListener);
		pRow = NULL;
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Several nodes selected: one in a node that's closed stays selected and
// is seen again when it's opened, telling nobody; a plain press unselects
// it, and one with Control doesn't.  The right button on one of several
// keeps them all.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSelectedNodes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		Ptr<CWindowTheme>		pTheme;
		SComponentInputEvent	sEvent;
		CArrayInt				aiNodes;
		int32					iParent;
		int32					iChild;
		int32					iOther;
		int32					iLast;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTree = TestTreeOfSeveral(pTestWindow, pTheme);
		pTree->GetSelectionEvent()->Add(&cListener, &CTestTreeListener::SelectionChanged);
		pTestWindow->SetContainer(pTree);
		iParent = pTree->AddNode(TREE_NO_NODE, "Table");
		iChild = pTree->AddNode(iParent, "Leg");
		iOther = pTree->AddNode(TREE_NO_NODE, "Chair");
		iLast = pTree->AddNode(TREE_NO_NODE, "Lamp");
		pTree->SetExpanded(iParent, true);
		pTestWindow->Layout();

		//Set by its owner, who isn't told.
		aiNodes.Init();
		aiNodes.Add(iOther);
		aiNodes.Add(iChild);
		pTree->SetSelectedNodes(&aiNodes);
		AssertInt(2, pTree->NumSelected());
		AssertTrue(pTree->IsNodeSelected(iChild));
		AssertTrue(pTree->IsNodeSelected(iOther));
		AssertFalse(pTree->IsNodeSelected(iParent));
		AssertInt(iChild, pTree->GetSelectedNode());
		pTree->SetExpanded(iParent, false);
		AssertInt(2, pTree->NumSelected());
		AssertTrue(pTree->IsNodeSelected(iChild));
		AssertTrue(pTree->IsNodeSelected(iOther));
		AssertFalse(pTree->IsNodeSelected(iParent));
		AssertInt(TREE_NO_NODE, pTree->GetSelectedNode());
		aiNodes.ReInit();
		pTree->GetSelectedNodes(&aiNodes);
		AssertSize(2, aiNodes.NumElements());
		AssertInt(iOther, (int32)aiNodes.GetValue(0));
		AssertInt(iChild, (int32)aiNodes.GetValue(1));
		pTree->SetExpanded(iParent, true);
		AssertTrue(pTree->IsRowSelected(1));
		AssertTrue(pTree->IsRowSelected(2));
		AssertString("", szLog.Text());

		//Set while its parent's closed; Control adds to it, a plain press doesn't keep it.
		pTree->SetExpanded(iParent, false);
		aiNodes.ReInit();
		aiNodes.Add(iChild);
		pTree->SetSelectedNodes(&aiNodes);
		AssertInt(1, pTree->NumSelected());
		AssertFalse(pTree->IsExpanded(iParent));
		pTree->ToggleRow(2);
		AssertInt(2, pTree->NumSelected());
		AssertTrue(pTree->IsNodeSelected(iChild));
		AssertTrue(pTree->IsNodeSelected(iLast));
		szLog.Clear();
		TestTreeClick(pTestWindow, pTree, 2, 60);
		AssertInt(1, pTree->NumSelected());
		AssertFalse(pTree->IsNodeSelected(iChild));
		AssertTrue(pTree->IsNodeSelected(iLast));
		AssertString("Selected;", szLog.Text());

		//The right button.
		pTree->ToggleRow(1);
		memset(&sEvent, 0, sizeof(sEvent));
		sEvent.x = 60;
		sEvent.y = pTree->GetActualSize().y / 2;  //Of three rows, the middle one.
		pTree->ContextMenuClick(&sEvent);
		AssertInt(2, pTree->NumSelected());
		sEvent.y = 2;
		pTree->ContextMenuClick(&sEvent);
		AssertInt(1, pTree->NumSelected());
		AssertTrue(pTree->IsNodeSelected(iParent));

		aiNodes.ReInit();
		pTree->SetSelectedNodes(&aiNodes);
		AssertInt(0, pTree->NumSelected());
		AssertInt(-1, pTree->GetSelected());
		aiNodes.Kill();
		pTree->RemoveAllNodes();
		AssertInt(0, pTree->NumSelected());

		pTree->GetSelectionEvent()->Remove(&cListener);
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows dragged: a press that moves a little is a click, one that moves on
// is a drag, which the row it's over shows, and a drop tells of that row,
// of none under the last, and nothing outside the scroll pane or on
// itself.  One of several pressed keeps them until it's let go.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeDraggedRows(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTreeContainer>		pTree;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CTestTreeListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CScrollPane>		pPane;
		int32					i;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTree = TestTreeOfSeveral(pTestWindow, pTheme);
		pTree->SetAlignment(CSH_Stretch, CSV_Top);
		pTree->GetDroppedEvent()->Add(&cListener, &CTestTreeListener::NodeDropped);
		pPane = OTMalloc<CScrollPane>(pTestWindow, CreateScrollPaneTheme(CreateScrollBarImages()));
		pPane->SetContent(pTree);
		pPane->SetAlignment(CSH_Stretch, CSV_Stretch);
		pPane->SetInsets(0, 0, 0, 20);
		pTestWindow->SetContainer(pPane);
		for (i = 0; i < 4; i++)
		{
			pTree->AddNode(TREE_NO_NODE, "Box");
		}
		pTestWindow->Layout();

		//Not until it's asked for.
		TestTreePress(pTestWindow, pTree, 0, 60);
		TestTreePoint(pTestWindow, pTree, 2, 60);
		AssertFalse(pTree->IsDraggingRows());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTree->SetRowsDraggable(true);

		TestTreePress(pTestWindow, pTree, 0, 60);
		TestTreePoint(pTestWindow, pTree, 0, 63);
		AssertFalse(pTree->IsDraggingRows());
		TestTreePoint(pTestWindow, pTree, 2, 60);
		AssertTrue(pTree->IsDraggingRows());
		AssertInt(2, pTree->GetHover());
		AssertInt(0, pTree->GetSelectedNode());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertFalse(pTree->IsDraggingRows());
		AssertString("Dropped 2;", szLog.Text());
		AssertInt(0, pTree->GetSelectedNode());

		//Several: the press keeps them, and so does the drop.
		pTree->ToggleRow(1);
		szLog.Clear();
		TestTreePress(pTestWindow, pTree, 0, 60);
		AssertInt(2, pTree->NumSelected());
		TestTreePoint(pTestWindow, pTree, 5, 60);
		AssertTrue(pTree->IsDraggingRows());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertString("Dropped -1;", szLog.Text());
		AssertInt(2, pTree->NumSelected());

		//On one of themselves, or outside the pane, nothing.
		szLog.Clear();
		TestTreePress(pTestWindow, pTree, 0, 60);
		TestTreePoint(pTestWindow, pTree, 1, 60);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		TestTreePress(pTestWindow, pTree, 0, 60);
		pTestWindow->PointerMoved(60, 400);
		AssertTrue(pTree->IsDraggingRows());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertFalse(pTree->IsDraggingRows());
		AssertString("", szLog.Text());
		AssertInt(2, pTree->NumSelected());

		//Let go where it was pressed, it's selected alone.
		TestTreeClick(pTestWindow, pTree, 0, 60);
		AssertInt(1, pTree->NumSelected());
		AssertInt(0, pTree->GetSelectedNode());

		//Those between aren't selected by a press on one of several.
		pTree->ToggleRow(3);
		TestTreePress(pTestWindow, pTree, 0, 60);
		AssertInt(2, pTree->NumSelected());
		TestTreePoint(pTestWindow, pTree, 2, 60);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertString("Dropped 2;", szLog.Text());
		AssertInt(2, pTree->NumSelected());
		AssertFalse(pTree->IsRowSelected(1));
		szLog.Clear();

		//Past the last row in view the tree scrolls.
		for (i = 0; i < 40; i++)
		{
			pTree->AddNode(TREE_NO_NODE, "Box");
		}
		pTestWindow->Layout();
		TestTreePress(pTestWindow, pTree, 0, 60);
		for (i = 0; i < 6; i++)
		{
			pTestWindow->PointerMoved(60 + i, 199);
		}
		AssertTrue(pPane->GetScrollPosition().y > 0);
		pTestWindow->PointerMoved(60, 50);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(StringStartsWith(szLog.Text(), "Dropped "));

		pTree->GetDroppedEvent()->Remove(&cListener);
		pPane = NULL;
		szLog.Kill();
		pTheme = NULL;
		pTree = NULL;
		pTick = NULL;
		pTestWindow = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTree(void)
{
	BeginTests();
	ObjectsInit();

	TestTreeNodes();
	TestTreeRowComponents();
	TestTreeStruckNodes();
	TestTreeRowDraw();
#ifndef NO_816	//Its 100000 rows are more than a size counts on the W65C816.
	TestTreeManyRows();
#endif
	TestTreeTypeToFind();
	TestTreeExpandedEvent();
	TestTreeExpandLevel();
	TestTreeShowingEvent();
	TestTreeCheckBoxes();
	TestTreeNestedChecks();
	TestTreeCellCheckBoxes();
	TestTreeSelectedNodes();
	TestTreeDraggedRows();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


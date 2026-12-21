#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/FontReader.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/MenuBar.h"
#include "WindowLib/Button.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/Label.h"
#include "WindowLib/MenuItem.h"
#include "WindowLib/TreeContainer.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertGeometric.h"
#include "TestLib/AssertFile.h"
#include "DarkForest.h"
#include "ComponentInputTestDevices.h"
#include "TestMenu.h"
#include "TestLabel.h"
#include "TestScrollPane.h"


//////////////////////////////////////////////////////////////////////////
//
// A test theme with Jewel's icons and menu bar buttons, and its menu
// style (CWindowTheme::GetMenuStyle), read from it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWindowTheme> CreateMenuTestTheme(Ptr<CWindow> pWindow, Ptr<CFont> pFont)
{
	Ptr<CWindowTheme>	pTheme;

	pTheme = CreateTestTheme(pFont);
	pWindow->HoldTheme(pTheme);
	CJewelTheme::SetImages(pTheme, pWindow);
	pTheme->SetMenuStyle(OTMalloc<CMenuStyle>(pTheme));
	return pTheme;
}


#define AssertLog(e)	AssertString(e, szLog.Text()); szLog.Clear()


//////////////////////////////////////////////////////////////////////////
//
// Logs "Clicked:text;".
//
//////////////////////////////////////////////////////////////////////////
class CTestMenuListener
{
public:
	CChars*		mpszLog;
	const char*	mszPrefix;

	void Init(CChars* pszLog)
	{
		mpszLog = pszLog;
		mszPrefix = "Clicked:";
	}

	void MenuItemClicked(CMenuItem* pcItem)
	{
		mpszLog->Append(mszPrefix);
		mpszLog->Append(pcItem->GetText());
		mpszLog->Append(";");
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Inter at 13 pixels in IntelliJ's dark theme's light grey, the printable
// ASCII characters rasterised from the TrueType font into a font in the
// window's colour order.  Like ReadLabelFont it turns object validation
// off while the glyphs are made; ValidateLabelObjects turns it back on.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> GenerateMenuFont(Ptr<CWindow> pWindow)
{
	CTrueTypeFont			cTrueTypeFont;
	CTrueTypeFontFactory	cFactory;
	CImageColourRGB			cColour;
	Ptr<CFontDescription>	pDescription;
	Ptr<CImage>				pImage;
	Ptr<CFont>				pFont;
	char					szCharacters[96];
	int						i;

	gcObjects.DisableValidation();

	for (i = 0; i < 95; i++)
	{
		szCharacters[i] = (char)(' ' + i);
	}
	szCharacters[95] = '\0';

	cTrueTypeFont.Init();
	AssertTrue(cTrueTypeFont.Load((char*)"Input" _FS_ "TrueTypeFont" _FS_ "InterVariable.ttf"));
	cColour.Init(0xDF / 255.0f, 0xE1 / 255.0f, 0xE5 / 255.0f);
	cFactory.Init(&cTrueTypeFont, 13.0f);
	pDescription = cFactory.Describe(LT_Transient, (char*)"Inter 13", szCharacters);
	pImage = cFactory.Rasterise(LT_Transient, pDescription, &cColour);
	AssertTrue(pImage.IsNotNull());
	pImage = CImageColourConverter::ConvertColour(LT_Transient, pImage, pWindow->GetColourOrder());
	pFont = OPMalloc<CFont>(pDescription, pImage);
	cColour.Kill();
	cFactory.Kill();
	cTrueTypeFont.Kill();
	return pFont;
}


//////////////////////////////////////////////////////////////////////////
//
// The menus used by every test.  File has icons on some of its items, a
// sub menu and a separator.  Edit has neither icons nor a sub menu.
//
//////////////////////////////////////////////////////////////////////////
struct STestMenus
{
	Ptr<CWindowTheme>	pTheme;
	Ptr<CMenuStyle>		pStyle;
	Ptr<CMenuBar>		pBar;
	Ptr<CMenuContainer>	pFile;
	Ptr<CMenuContainer>	pRecent;
	Ptr<CMenuContainer>	pEdit;
	Ptr<CMenuBarItem>	pFileItem;
	Ptr<CMenuBarItem>	pEditItem;
	Ptr<CCanvas>		pBelow;  //The rest of the window, under the bar.

	void Kill(void)
	{
		pTheme = NULL;
		pStyle = NULL;
		pBar = NULL;
		pFile = NULL;
		pRecent = NULL;
		pEdit = NULL;
		pFileItem = NULL;
		pEditItem = NULL;
		pBelow = NULL;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The bar is along the top of the window and the rest of the window is a
// plain canvas.
//
//////////////////////////////////////////////////////////////////////////
void CreateTestMenus(Ptr<CWindow> pWindow, STestMenus* psMenus)
{
	CColourFormatHelper		cHelper;
	Ptr<CGridContainer>		pGrid;

	pWindow->GetColourFormat(&cHelper);
	psMenus->pTheme = CreateMenuTestTheme(pWindow, GenerateMenuFont(pWindow));
	psMenus->pStyle = psMenus->pTheme->GetMenuStyle();

	//Made held by the bar and the File menu's item (CMenuBar::CreateMenu, CMenuContainer::AddSubMenu).
	psMenus->pBar = OTMalloc<CMenuBar>(pWindow, psMenus->pTheme);
	psMenus->pFile = psMenus->pBar->CreateMenu("File");
	psMenus->pFileItem = psMenus->pBar->GetItem(0);
	psMenus->pFile->AddItem("New", ReadDarkForestCel("Pine.png", &cHelper));
	psMenus->pFile->AddItem("Open", ReadDarkForestCel("Wolf.png", &cHelper));
	psMenus->pRecent = psMenus->pFile->AddSubMenu("Recent");
	psMenus->pRecent->AddItem("One");
	psMenus->pRecent->AddItem("Two");
	psMenus->pFile->AddSeparator();
	psMenus->pFile->AddItem("Exit", ReadDarkForestCel("Moon.png", &cHelper));

	psMenus->pEdit = psMenus->pBar->CreateMenu("Edit");
	psMenus->pEditItem = psMenus->pBar->GetItem(1);
	psMenus->pEdit->AddItem("Undo");
	psMenus->pEdit->AddItem("Redo");
	psMenus->pEdit->AddSeparator();
	psMenus->pEdit->AddItem("Copy");
	psMenus->pEdit->AddItem("Paste");

	pGrid = OTMalloc<CGridContainer>(pWindow);
	pWindow->SetContainer(pGrid);
	psMenus->pBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	pGrid->AddComponent(psMenus->pBar, 0, 0, 1, 1, 1, 0);
	psMenus->pBelow = OTMalloc<CCanvas>(pWindow, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22)));
	pGrid->AddComponent(psMenus->pBelow, 0, 1, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of row iRow of pMenu, in window client space.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 MenuRowCentre(Ptr<CMenuContainer> pMenu, int32 iRow)
{
	int32	iTop;
	int32	iHeight;

	AssertTrue(pMenu->GetTrackBounds(false, iRow, &iTop, &iHeight));
	return SInt32Vec2(pMenu->GetPosition().x + pMenu->GetActualSize().x / 2, iTop + iHeight / 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 ComponentCentre(Ptr<CComponent> pComponent)
{
	return SInt32Vec2(pComponent->GetPosition().x + pComponent->GetActualSize().x / 2, pComponent->GetPosition().y + pComponent->GetActualSize().y / 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MoveTo(Ptr<CWindow> pWindow, SInt32Vec2 sPosition)
{
	pWindow->PointerMoved(sPosition.x, sPosition.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Click(Ptr<CWindow> pWindow)
{
	pWindow->InputCommand(CIC_ActivateComponent, true);
	pWindow->InputCommand(CIC_ExecuteComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Every item in a menu is three columns, the icon and chevron columns a
// fixed width, so the labels and chevrons line up whatever the icons are.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuItemColumns(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		STestMenus				sMenus;
		Ptr<CMenuItem>			pItem;
		Ptr<CPopup>				pPopup;
		CPointer				pNull;
		SInt32Vec2				sVec;
		SInt32Vec2				sMenuSize;
		size					i;
		int32					iLabelX;
		int32					iChevronX;
		int32					iTop;
		int32					iHeight;
		int32					iItemHeight;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		CreateTestMenus(pTestWindow, &sMenus);
		pTestWindow->Layout();

		pPopup = sMenus.pFile->Open(SInt32Vec2(10, 20), pNull, false);
		AssertTrue(sMenus.pFile->IsOpen());
		AssertSize(1, pTestWindow->NumPopups());

		//The popup is the menu plus the style's insets, with the menu inside them.
		sMenuSize = sMenus.pFile->GetDesiredSize();
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(10, 20, &sVec);
		sVec = pPopup->GetActualSize();
		AssertInt32Vec2(sMenuSize.x + 2, sMenuSize.y + 12, &sVec);
		sVec = sMenus.pFile->GetPosition();
		AssertInt32Vec2(11, 26, &sVec);

		AssertSize(4, sMenus.pFile->NumItems());
		AssertInt(5, sMenus.pFile->NumRows());
		AssertFalse(sMenus.pFile->IsRowEnabled(3));
		AssertTrue(sMenus.pFile->GetItemInRow(3).IsNull());
		AssertString("Exit", sMenus.pFile->GetItemInRow(4)->GetText());

		iItemHeight = sMenus.pFile->GetItem(0)->GetLabel()->GetDesiredSize().y + 10;
		iLabelX = 11 + 32;
		iChevronX = 11 + sMenuSize.x - 24;
		for (i = 0; i < sMenus.pFile->NumItems(); i++)
		{
			pItem = sMenus.pFile->GetItem(i);

			//Each item is as wide as the menu.
			sVec = pItem->GetActualSize();
			AssertInt32Vec2(sMenuSize.x, iItemHeight, &sVec);
			sVec = pItem->GetIconComponent()->GetActualSize();
			AssertInt32Vec2(32, iItemHeight, &sVec);
			AssertInt(iLabelX, pItem->GetLabel()->GetPosition().x);
			AssertInt(24, pItem->GetChevronComponent()->GetActualSize().x);
			AssertInt(iChevronX, pItem->GetChevronComponent()->GetPosition().x);
			AssertBool(i == 2, pItem->GetChevronComponent()->GetCel().IsNotNull());
			AssertBool(i != 2, pItem->GetIcon().IsNotNull());
		}

		//The separator's row is the style's separator height.
		AssertTrue(sMenus.pFile->GetTrackBounds(false, 3, &iTop, &iHeight));
		AssertInt(9, iHeight);

		//The widest label decides the menu's width.
		AssertInt(32 + sMenus.pFile->GetItem(2)->GetLabel()->GetDesiredSize().x + 24, sMenuSize.x);

		sMenus.pFile->Close();
		AssertFalse(sMenus.pFile->IsOpen());
		AssertSize(0, pTestWindow->NumPopups());

		ValidateLabelObjects();

		pItem = NULL;
		pPopup = NULL;
		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMenuBarPointer(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		STestMenus				sMenus;
		Ptr<CPopup>				pPopup;
		Ptr<CPopup>				pSubPopup;
		Ptr<CFocus>				pFocus;
		CTestMenuListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		SInt32Vec2				sVec;
		int32					iBarHeight;
		int32					iTop;
		int32					iHeight;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		CreateTestMenus(pTestWindow, &sMenus);
		sMenus.pBar->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);
		pTestWindow->Layout();

		//The bar is across the window, as tall as its buttons, with the buttons on its left.
		iBarHeight = sMenus.pFileItem->GetActualSize().y;
		sVec = sMenus.pBar->GetActualSize();
		AssertInt32Vec2(300, iBarHeight, &sVec);
		sVec = sMenus.pFileItem->GetPosition();
		AssertInt32Vec2(0, 0, &sVec);
		sVec = sMenus.pEditItem->GetPosition();
		AssertInt32Vec2(sMenus.pFileItem->GetActualSize().x, 0, &sVec);

		//Over a button it is highlighted.
		MoveTo(pTestWindow, ComponentCentre(sMenus.pFileItem));
		AssertInt(BS_MouseOver, sMenus.pFileItem->GetState());
		AssertSize(0, pTestWindow->NumPopups());

		//Pressing it opens its menu below it, which takes the keys.  It isn't drawn pushed.
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertTrue(sMenus.pFile->IsOpen());
		AssertSize(1, pTestWindow->NumPopups());
		AssertTrue(sMenus.pBar->GetOpenItem() == sMenus.pFileItem);
		AssertInt(BS_MouseOver, sMenus.pFileItem->GetState());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pFile);
		AssertInt(-1, sMenus.pFile->GetSelected());
		pPopup = pTestWindow->GetPopup(sMenus.pFile);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(0, iBarHeight, &sVec);

		//Releasing doesn't close it.  Moving off the button leaves it highlighted while its menu is open.
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(sMenus.pFile->IsOpen());
		MoveTo(pTestWindow, SInt32Vec2(250, iBarHeight / 2));
		AssertInt(BS_MouseOver, sMenus.pFileItem->GetState());

		//Moving over the next button opens its menu instead.
		MoveTo(pTestWindow, ComponentCentre(sMenus.pEditItem));
		AssertFalse(sMenus.pFile->IsOpen());
		AssertTrue(sMenus.pEdit->IsOpen());
		AssertSize(1, pTestWindow->NumPopups());
		AssertInt(BS_Normal, sMenus.pFileItem->GetState());
		AssertInt(BS_MouseOver, sMenus.pEditItem->GetState());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pEdit);

		//Moving down the menu selects the row under the pointer, but not the separator.
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pEdit, 1));
		AssertInt(1, sMenus.pEdit->GetSelected());
		AssertInt(BS_MouseOver, sMenus.pEditItem->GetState());
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pEdit, 2));
		AssertInt(1, sMenus.pEdit->GetSelected());
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pEdit, 3));
		AssertInt(3, sMenus.pEdit->GetSelected());

		//Clicking an item closes the menu and tells the bar's listeners.
		Click(pTestWindow);
		AssertLog("Clicked:Copy;");
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(sMenus.pBar->GetOpenItem().IsNull());
		AssertInt(BS_Normal, sMenus.pEditItem->GetState());

		//Pressing the button of an open menu closes it.
		MoveTo(pTestWindow, ComponentCentre(sMenus.pFileItem));
		Click(pTestWindow);
		AssertTrue(sMenus.pFile->IsOpen());
		Click(pTestWindow);
		AssertFalse(sMenus.pFile->IsOpen());
		AssertLog("");

		//Moving over an item with a sub menu opens the sub menu beside the menu, its first item level with the item.
		Click(pTestWindow);
		AssertTrue(sMenus.pFile->IsOpen());
		pPopup = pTestWindow->GetPopup(sMenus.pFile);
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pFile, 2));
		AssertInt(2, sMenus.pFile->GetSelected());
		AssertTrue(sMenus.pRecent->IsOpen());
		AssertSize(2, pTestWindow->NumPopups());
		AssertTrue(sMenus.pFile->GetOpenSubMenu() == sMenus.pRecent);
		pSubPopup = pTestWindow->GetPopup(sMenus.pRecent);
		AssertInt(pPopup->GetPosition().x + pPopup->GetActualSize().x, pSubPopup->GetPosition().x);
		AssertTrue(sMenus.pFile->GetTrackBounds(false, 2, &iTop, &iHeight));
		AssertInt(iTop, sMenus.pRecent->GetPosition().y);
		AssertInt(-1, sMenus.pRecent->GetSelected());

		//Moving to another row closes it.  Moving back opens it again.
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pFile, 1));
		AssertFalse(sMenus.pRecent->IsOpen());
		AssertSize(1, pTestWindow->NumPopups());
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pFile, 2));
		AssertTrue(sMenus.pRecent->IsOpen());

		//Moving into the sub menu leaves the menu's item selected.  Clicking a sub menu's item closes both menus and tells
		//the bar's listeners.
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pRecent, 1));
		AssertInt(1, sMenus.pRecent->GetSelected());
		AssertInt(2, sMenus.pFile->GetSelected());
		Click(pTestWindow);
		AssertLog("Clicked:Two;");
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(sMenus.pBar->GetOpenItem().IsNull());
		AssertInt(BS_Normal, sMenus.pFileItem->GetState());

		//Pressing anywhere else closes the menus without clicking anything.
		MoveTo(pTestWindow, ComponentCentre(sMenus.pFileItem));
		Click(pTestWindow);
		MoveTo(pTestWindow, MenuRowCentre(sMenus.pFile, 2));
		AssertSize(2, pTestWindow->NumPopups());
		MoveTo(pTestWindow, SInt32Vec2(290, 190));
		Click(pTestWindow);
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(sMenus.pBar->GetOpenItem().IsNull());
		AssertInt(BS_Normal, sMenus.pFileItem->GetState());
		AssertTrue(pFocus->GetFocussedComponent().IsNull());
		AssertLog("");

		//A menu opens with nothing selected however it was left.
		MoveTo(pTestWindow, ComponentCentre(sMenus.pFileItem));
		Click(pTestWindow);
		AssertInt(-1, sMenus.pFile->GetSelected());
		AssertFalse(sMenus.pRecent->IsOpen());
		sMenus.pBar->CloseMenu();
		AssertSize(0, pTestWindow->NumPopups());

		ValidateLabelObjects();

		AssertTrue(sMenus.pBar->GetItemClickEvent()->Remove(&cListener));
		pPopup = NULL;
		pSubPopup = NULL;
		pFocus = NULL;
		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMenuBarKeys(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		STestMenus				sMenus;
		Ptr<CFocus>				pFocus;
		CTestMenuListener		cListener;
		CPointer				pNull;
		CChars					szLog;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		CreateTestMenus(pTestWindow, &sMenus);
		sMenus.pBar->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);
		pTestWindow->Layout();

		//A focussed bar button moves along the bar with left and right, round from one end to the other.
		pFocus->SetFocus(sMenus.pFileItem);
		pTestWindow->InputCommand(CIC_Right, true);
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pEditItem);
		pTestWindow->InputCommand(CIC_Right, true);
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pFileItem);
		pTestWindow->InputCommand(CIC_Left, true);
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pEditItem);
		pTestWindow->InputCommand(CIC_Left, true);
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pFileItem);
		AssertSize(0, pTestWindow->NumPopups());

		//Down opens its menu with the first item selected.
		pTestWindow->InputCommand(CIC_Down, true);
		AssertTrue(sMenus.pFile->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pFile);
		AssertInt(0, sMenus.pFile->GetSelected());

		//Up and down skip the separator.
		pTestWindow->InputCommand(CIC_Down, true);
		AssertInt(1, sMenus.pFile->GetSelected());
		pTestWindow->InputCommand(CIC_End, true);
		AssertInt(4, sMenus.pFile->GetSelected());
		pTestWindow->InputCommand(CIC_Up, true);
		AssertInt(2, sMenus.pFile->GetSelected());

		//Right goes into a sub menu, left comes back out of it.
		pTestWindow->InputCommand(CIC_Right, true);
		AssertTrue(sMenus.pRecent->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pRecent);
		AssertInt(0, sMenus.pRecent->GetSelected());
		pTestWindow->InputCommand(CIC_Down, true);
		AssertInt(1, sMenus.pRecent->GetSelected());
		pTestWindow->InputCommand(CIC_Left, true);
		AssertFalse(sMenus.pRecent->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pFile);
		AssertInt(2, sMenus.pFile->GetSelected());

		//Enter on an item with a sub menu opens it too.
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertTrue(sMenus.pRecent->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pRecent);
		pTestWindow->InputCommand(CIC_Left, true);

		//Right on an item without a sub menu opens the bar's next menu, left the one before.
		pTestWindow->InputCommand(CIC_Up, true);
		AssertInt(1, sMenus.pFile->GetSelected());
		pTestWindow->InputCommand(CIC_Right, true);
		AssertFalse(sMenus.pFile->IsOpen());
		AssertTrue(sMenus.pEdit->IsOpen());
		AssertTrue(sMenus.pBar->GetOpenItem() == sMenus.pEditItem);
		AssertInt(BS_MouseOver, sMenus.pEditItem->GetState());
		AssertTrue(pFocus->GetFocussedComponent() == sMenus.pEdit);
		AssertInt(0, sMenus.pEdit->GetSelected());
		pTestWindow->InputCommand(CIC_Left, true);
		AssertTrue(sMenus.pFile->IsOpen());
		AssertInt(0, sMenus.pFile->GetSelected());

		//Enter clicks the selected item.
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Clicked:Open;");
		AssertSize(0, pTestWindow->NumPopups());

		//Space and enter on a bar button open its menu.
		pFocus->SetFocus(sMenus.pEditItem);
		pTestWindow->InputCommand(CIC_Space, true);
		AssertTrue(sMenus.pEdit->IsOpen());
		AssertInt(0, sMenus.pEdit->GetSelected());
		pTestWindow->InputCommand(CIC_Space, true);
		AssertLog("Clicked:Undo;");

		ValidateLabelObjects();

		AssertTrue(sMenus.pBar->GetItemClickEvent()->Remove(&cListener));
		pFocus = NULL;
		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// Draws a frame then moves on: over File, pressing File, then down onto
// Recent so its sub menu opens.
//
//////////////////////////////////////////////////////////////////////////
class CMenuFramesTick : public CWindowTick
{
CONSTRUCTABLE(CMenuFramesTick);
DESTRUCTABLE(CMenuFramesTick);
protected:
	int32			miFrame;
	STestMenus*		mpsMenus;

public:
	void Init(STestMenus* psMenus)
	{
		PreInit();
		CWindowTick::Init();
		miFrame = 0;
		mpsMenus = psMenus;
		PostInit();
	}

	void Class(void) override
	{
		CWindowTick::Class();
		U_Int32(miFrame);
		U_Pointer(mpsMenus);
	}

	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override
	{
		miFrame++;
		if (miFrame == 1)
		{
			MoveTo(pWindow, ComponentCentre(mpsMenus->pFileItem));
		}
		else if (miFrame == 2)
		{
			pWindow->InputCommand(CIC_ActivateComponent, true);
			pWindow->InputCommand(CIC_ExecuteComponent, true);
		}
		else if (miFrame == 3)
		{
			MoveTo(pWindow, MenuRowCentre(mpsMenus->pFile, 2));
		}
		else
		{
			pWindow->Stop();
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMenuBarFrames(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "MenuBarFrames";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CMenuFramesTick>	pTick;
		STestMenus				sMenus;
		CChars					szExpectedDirectory;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 260, 200, szDirectory);
		pTick = OTMalloc<CMenuFramesTick>(&sMenus);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Frames", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		CreateTestMenus(pTestWindow, &sMenus);

		pTestWindow->Show();
		AssertTrue(sMenus.pRecent->IsOpen());

		ValidateLabelObjects();

		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;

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
// Menus made held by what keeps them (a bar's CreateMenu, AddSubMenu, a
// context menu made with a theme) are built attached, so the window
// holds none of them (RootedBuildPlan.txt), nor, opened and closed
// again, any menu something else attached holds: closing one lets it go
// from its popup.  A menu given to AddMenu, made with a plain OPMalloc,
// is held by the window until it is added.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuHeldMenus(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		STestMenus				sMenus;
		Ptr<CMenuContainer>		pPlain;
		Ptr<CMenuBarItem>		pPlainItem;
		CPointer				pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Held Menus", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		CreateTestMenus(pTestWindow, &sMenus);
		AssertSize(0, pTestWindow->NumUnplaced());
		AssertTrue(sMenus.pFile->IsAttachedToRoot());
		AssertTrue(sMenus.pRecent->IsAttachedToRoot());
		AssertString("Recent", sMenus.pFile->GetItem(2)->GetText());
		AssertTrue(sMenus.pFile->GetItem(2)->GetSubMenu() == sMenus.pRecent);

		sMenus.pBelow->CreateContextMenu(sMenus.pTheme)->AddItem("Context");
		AssertTrue(sMenus.pBelow->GetContextMenu()->IsAttachedToRoot());
		AssertSize(0, pTestWindow->NumUnplaced());

		pPlain = OTMalloc<CMenuContainer>(pTestWindow, sMenus.pTheme);
		pPlain->AddItem("Plain");
		AssertSize(1, pTestWindow->NumUnplaced());
		pPlainItem = sMenus.pBar->AddMenu("Plain", pPlain);
		AssertSize(1, pTestWindow->NumUnplaced());
		pTestWindow->ReleaseUnplaced();
		AssertSize(0, pTestWindow->NumUnplaced());
		AssertTrue(pPlain->IsAttachedToRoot());

		pTestWindow->Layout();
		pTestWindow->Paint();
		sMenus.pBar->OpenMenu(sMenus.pFileItem, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertTrue(sMenus.pFile->IsOpen());
		sMenus.pBar->CloseMenu();
		AssertFalse(sMenus.pFile->IsOpen());
		AssertFalse(pTestWindow->IsUnplaced(sMenus.pFile));
		sMenus.pBar->OpenMenu(pPlainItem, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		sMenus.pBar->CloseMenu();
		AssertFalse(pTestWindow->IsUnplaced(pPlain));
		AssertFalse(pTestWindow->IsUnplaced(sMenus.pFile));
		pTestWindow->ReleaseUnplaced();
		AssertTrue(pPlain->IsAttachedToRoot());
		AssertTrue(sMenus.pFile->IsAttachedToRoot());

		pPlain = NULL;
		pPlainItem = NULL;
		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// A popup without a look draws nothing behind its content, so the window
// shows through content that doesn't draw.  With a look its background
// is drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestPopupDraw(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	const char*				szDirectory;

	szDirectory = "Output" _FS_ "PopupDraw";
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CIconComponent>		pContent;
		Ptr<CPopup>				pPopup;
		CPointer				pNull;
		SInsets					sInsets;
		Ptr<CImage>				pPixels;
		uint8*					puiPixel;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 100, 40, (char*)szDirectory);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Popup Window", &pNativeFactory, pNull, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0xFF, (uint8)0xFF, (uint8)0xFF)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pContent = OTMalloc<CIconComponent>(pTestWindow, Ptr<CImageCel>(), 20, 10);
		pTestWindow->Layout();

		pPopup = pTestWindow->OpenPopup(pContent, SInt32Vec2(10, 10), pNull);
		pTestWindow->Paint();
		pPixels = pTestWindow->GetCanvas()->ReadPixels();
		puiPixel = &((uint8*)pPixels->GetData())[(15 * 100 + 20) * 3];
		AssertInt(0xFF, puiPixel[0]);
		AssertInt(0xFF, puiPixel[1]);
		AssertInt(0xFF, puiPixel[2]);

		sInsets.Init();
		pPopup->SetLook(Set32BitColour((uint8)0xFF, (uint8)0, (uint8)0), &sInsets);
		pTestWindow->Paint();
		pPixels = pTestWindow->GetCanvas()->ReadPixels();
		puiPixel = &((uint8*)pPixels->GetData())[(15 * 100 + 20) * 3];
		AssertInt(0xFF, puiPixel[0]);
		AssertInt(0, puiPixel[1]);
		AssertInt(0, puiPixel[2]);

		pTestWindow->CloseAllPopups();
		pPixels = NULL;
		pPopup = NULL;
		pContent = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A context menu on a grid opens over the text area in it (which has no
// menu of its own) with the right button at the pointer, moving the text
// area's caret there unless it is in the selection, and with the
// Menu key or Shift+F10 under the text area's caret.  The keys are in the
// menu while it is open and back in the text area when it closes, however
// it closes: escape, an item clicked, or a press outside it, in its owner
// too.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuContextMenu(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CMenuStyle>			pStyle;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CMenuContainer>		pMore;
		Ptr<CMenuContainer>		pEmpty;
		Ptr<CGridContainer>		pGrid;
		Ptr<CTextArea>			pText;
		Ptr<CPopup>				pPopup;
		Ptr<CFocus>				pFocus;
		CTestMenuListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		SInt32Vec2				sPointer;
		SInt32Vec2				sVec;
		CInt32Rect				cCaret;
		size					uiActions;
		size					uiStart;
		size					uiEnd;
		size					i;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();

		pMore = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pMore->AddItem("One");
		pMore->AddItem("Two");
		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pMenu->AddItem("Cut");
		pMenu->AddItem("Copy");
		pMenu->AddSeparator();
		pMenu->AddItem("More", NULL, pMore);
		pMenu->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);
		pMore->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);

		pText = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pStyle->GetFont(), "The quick brown fox\njumps over the lazy dog.");
		pText->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pGrid->AddComponent(pText, 0, 0, 1, 1, 1, 1);
		pTestWindow->SetContainer(pGrid);
		uiActions = pGrid->NumInputActions();
		pGrid->SetContextMenu(pMenu);
		AssertTrue(pGrid->GetContextMenu() == pMenu);
		AssertSize(uiActions + 2, pGrid->NumInputActions());
		pTestWindow->Layout();

		//The right button over the text area focusses it, then the grid opens its menu at the pointer, the keys in it.
		sPointer = SInt32Vec2(40, 30);
		MoveTo(pTestWindow, sPointer);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(40, 30, &sVec);
		AssertTrue(pFocus->GetFocussedComponent() == pMenu);

		//Escape closes it and the keys go back to the text area.  The right button moved the text area's caret to the
		//pointer, as Visual Studio's does.
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pMenu->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == pText);
		AssertSize(pText->FindPositionAt(40, 30), pText->GetCaretPosition());
		AssertTrue(pText->GetCaretPosition() > 9);

		//Pressed in the selection ("The quick") the selection is kept, so the menu acts on it.  Escape closes the menu
		//and leaves the selection.
		pText->GetEditing()->DocumentHome();
		for (i = 0; i < 9; i++)
		{
			pText->GetEditing()->SelectRight();
		}
		MoveTo(pTestWindow, SInt32Vec2(3, 5));
		AssertTrue(pText->FindPositionAt(3, 5) < 9);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertTrue(pText->GetSelection(&uiStart, &uiEnd));
		AssertSize(0, uiStart);
		AssertSize(9, uiEnd);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pMenu->IsOpen());
		AssertTrue(pText->GetSelection(&uiStart, &uiEnd));

		//Pressed outside it the caret moves there and nothing is selected.
		MoveTo(pTestWindow, sPointer);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertFalse(pText->GetSelection(&uiStart, &uiEnd));
		AssertSize(pText->FindPositionAt(40, 30), pText->GetCaretPosition());
		pTestWindow->InputCommand(CIC_ClearSelection, true);

		//An item clicked with the keys closes the menu, then calls the menu's item click event.
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Clicked:Copy;");
		AssertFalse(pMenu->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//An item in a sub menu clicked with the pointer closes them both.
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		pTestWindow->Layout();
		MoveTo(pTestWindow, MenuRowCentre(pMenu, 3));
		Click(pTestWindow);
		AssertTrue(pMore->IsOpen());
		pTestWindow->Layout();
		MoveTo(pTestWindow, MenuRowCentre(pMore, 1));
		Click(pTestWindow);
		AssertLog("Clicked:Two;");
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//A press in the text area, which is in the menu's owner, closes it too.  The right button again opens it again
		//where the pointer now is.
		MoveTo(pTestWindow, sPointer);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		MoveTo(pTestWindow, SInt32Vec2(10, 10));
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertFalse(pMenu->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == pText);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(1, pTestWindow->NumPopups());
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(10, 10, &sVec);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//The Menu key (or Shift+F10) opens it under the text area's caret, not at the pointer.
		pText->GetEditing()->DocumentEnd();
		pTestWindow->Layout();
		pTestWindow->InputCommand(CIC_ContextMenuKey, true);
		AssertTrue(pMenu->IsOpen());
		pText->GetCaretBounds(&cCaret);
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(pText->GetPosition().x + cCaret.GetLeft(), pText->GetPosition().y + cCaret.GetBottom(), &sVec);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//A menu with no items doesn't open.
		pEmpty = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pGrid->SetContextMenu(pEmpty);
		AssertSize(uiActions + 2, pGrid->NumInputActions());
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//Without a menu the right button does nothing, and the grid's actions for it are gone.
		pGrid->SetContextMenu(NULL);
		AssertTrue(pGrid->GetContextMenu().IsNull());
		AssertSize(uiActions, pGrid->NumInputActions());
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(0, pTestWindow->NumPopups());
		AssertLog("");

		pMenu->GetItemClickEvent()->Remove(&cListener);
		pMore->GetItemClickEvent()->Remove(&cListener);
		pPopup = NULL;
		pFocus = NULL;
		pEmpty = NULL;
		pText = NULL;
		pGrid = NULL;
		pMenu = NULL;
		pMore = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// A tree with a context menu, as Solution Explorer's: the right button
// selects the row under the pointer before the menu opens, so the menu
// acts on it, as Windows does.  Below the rows the selection stays.  The
// Menu key opens it under the selected row.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuTreeContextMenu(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CMenuStyle>			pStyle;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CTreeContainer>		pTree;
		Ptr<CPopup>				pPopup;
		CTestMenuListener		cListener;
		CPointer				pNull;
		CChars					szLog;
		SInt32Vec2				sVec;
		int32					iFirst;
		int32					iSecond;
		int32					iTop;
		int32					iHeight;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Tree Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pMenu->AddItem("Set as Startup");
		pMenu->AddItem("Remove");
		pMenu->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);
		pTree = OTMalloc<CTreeContainer>(pTestWindow, pTheme);
		iFirst = pTree->AddNode(TREE_NO_NODE, "First");
		iSecond = pTree->AddNode(TREE_NO_NODE, "Second");
		pTree->SetContextMenu(pMenu);
		pTestWindow->SetContainer(pTree);
		pTree->SelectNode(iFirst);
		pTestWindow->Layout();

		//The right button on the second row selects it, then opens the menu at the pointer.
		AssertTrue(pTree->GetRowBounds(1, &iTop, &iHeight));
		MoveTo(pTestWindow, SInt32Vec2(20, iTop + 2));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertInt(iSecond, pTree->GetSelectedNode());
		AssertTrue(pMenu->IsOpen());
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(20, iTop + 2, &sVec);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Clicked:Remove;");
		AssertFalse(pMenu->IsOpen());
		AssertInt(iSecond, pTree->GetSelectedNode());

		//Below the rows it opens with the selection kept.
		MoveTo(pTestWindow, SInt32Vec2(20, 150));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertInt(iSecond, pTree->GetSelectedNode());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pMenu->IsOpen());

		//The Menu key opens it under the selected row, at the tree's left.
		pTree->SelectNode(iFirst);
		pTestWindow->Layout();
		AssertTrue(pTree->GetRowBounds(0, &iTop, &iHeight));
		pTestWindow->InputCommand(CIC_ContextMenuKey, true);
		AssertTrue(pMenu->IsOpen());
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(pTree->GetPosition().x, iTop + iHeight, &sVec);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pMenu->IsOpen());
		AssertInt(iFirst, pTree->GetSelectedNode());
		AssertLog("");

		pMenu->GetItemClickEvent()->Remove(&cListener);
		pPopup = NULL;
		pTree = NULL;
		pMenu = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Disables the menu's second item as the menu opens, if it should.
//
//////////////////////////////////////////////////////////////////////////
class CTestMenuOpeningListener
{
public:
	bool	mbCanRedo;
	size	muiOpenings;

	void Init(void)
	{
		mbCanRedo = false;
		muiOpenings = 0;
	}

	void MenuOpening(CMenuContainer* pcMenu)
	{
		muiOpenings++;
		pcMenu->GetItem(1)->SetEnabled(mbCanRedo);
	}
};


//Remembers what a menu was opening for.
class CTestMenuOpenerListener
{
public:
	CComponent*	mpcOpener;

	void Init(void)
	{
		mpcOpener = NULL;
	}

	void MenuOpening(CMenuContainer* pcMenu)
	{
		mpcOpener = &pcMenu->GetOpener();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ's Edit menu: shortcuts on the right in the dim font and
// items disabled, as the menu opens, when they can't be done.  The keys
// skip a disabled item and clicking it does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuEnabledAndShortcuts(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CMenuStyle>				pStyle;
		Ptr<CMenuContainer>			pMenu;
		Ptr<CMenuItem>				pUndo;
		Ptr<CMenuItem>				pRedo;
		Ptr<CFont>					pDim;
		CTestMenuListener			cListener;
		CTestMenuOpeningListener	cOpening;
		CPointer					pNull;
		CChars						szLog;

		szLog.Init();
		cListener.Init(&szLog);
		cOpening.Init();
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();
		AssertTrue(pStyle->GetDimFont() == pStyle->GetFont());
		pDim = GenerateMenuFont(pTestWindow);
		pStyle->SetDimFont(pDim);

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pUndo = pMenu->AddItem("Undo");
		pRedo = pMenu->AddItem("Redo");
		pUndo->SetShortcut("Ctrl+Z");
		pRedo->SetShortcut("Ctrl+Shift+Z");
		AssertString("Ctrl+Z", pUndo->GetShortcut());
		AssertString("Ctrl+Shift+Z", pRedo->GetShortcut());
		AssertTrue(pUndo->GetShortcutLabel()->GetFont() == pDim);
		pMenu->GetItemClickEvent()->Add(&cListener, &CTestMenuListener::MenuItemClicked);
		pMenu->GetOpeningEvent()->Add(&cOpening, &CTestMenuOpeningListener::MenuOpening);

		//Opening disables Redo, its label in the dim font and its row not selectable.  Down stops on Undo, and clicking
		//Redo does nothing.
		AssertTrue(pRedo->IsEnabled());
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertSize(1, cOpening.muiOpenings);
		AssertFalse(pRedo->IsEnabled());
		AssertFalse(pMenu->IsRowEnabled(pMenu->GetItemRow(pRedo)));
		AssertTrue(pRedo->GetLabel()->GetFont() == pDim);
		AssertTrue(pUndo->GetLabel()->GetFont() == pStyle->GetFont());
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Down, true);
		AssertInt(pMenu->GetItemRow(pUndo), pMenu->GetSelected());
		pMenu->Click(pRedo);
		AssertLog("");
		AssertTrue(pMenu->IsOpen());
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Clicked:Undo;");
		AssertFalse(pMenu->IsOpen());

		//Opened again it can be redone.
		cOpening.mbCanRedo = true;
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertSize(2, cOpening.muiOpenings);
		AssertTrue(pRedo->IsEnabled());
		AssertTrue(pRedo->GetLabel()->GetFont() == pStyle->GetFont());
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Clicked:Redo;");

		//No shortcut.
		pUndo->SetShortcut(NULL);
		AssertString("", pUndo->GetShortcut());

		pMenu->GetItemClickEvent()->Remove(&cListener);
		pMenu->GetOpeningEvent()->Remove(&cOpening);
		pUndo = NULL;
		pRedo = NULL;
		pDim = NULL;
		pMenu = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// An item given a command shows the keys the window gives it by: none
// while the window has no keys (they are given after its menus are made),
// then those it has once the menu opens, at once when it has them already.
// A shortcut given as text replaces the command's.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuItemShortcutFromCommand(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CMenuStyle>				pStyle;
		Ptr<CMenuContainer>			pMenu;
		Ptr<CMenuItem>				pWordLeft;
		Ptr<CMenuItem>				pUndo;
		Ptr<CMenuItem>				pSelectLeft;
		CPointer					pNull;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();
		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pWordLeft = pMenu->AddItem("Word Left");
		pUndo = pMenu->AddItem("Undo");
		pWordLeft->SetShortcut(CIC_WordLeft);
		pUndo->SetShortcut(CIC_Undo);
		AssertString("", pWordLeft->GetShortcut());

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);
		AssertString("", pWordLeft->GetShortcut());
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertString("Ctrl+Left", pWordLeft->GetShortcut());
		AssertString("", pUndo->GetShortcut());
		pMenu->Close();

		pSelectLeft = pMenu->AddItem("Select Left");
		pSelectLeft->SetShortcut(CIC_SelectLeft);
		AssertString("Shift+Left", pSelectLeft->GetShortcut());

		pWordLeft->SetShortcut("Ctrl+W");
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertString("Ctrl+W", pWordLeft->GetShortcut());
		pMenu->Close();
		pSelectLeft->SetShortcut(CIC_Ignored);
		AssertString("", pSelectLeft->GetShortcut());

		pTestWindow->SetComponentInput(NULL);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		pSelectLeft = NULL;
		pUndo = NULL;
		pWordLeft = NULL;
		pMenu = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// Disabling an item and disabling its row are the same: either way the
// item is drawn in the dim font, reports itself disabled and its row
// can't be selected.  Disabling the selected item clears the selection.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuItemAndRowEnabledAgree(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>		pTestWindow;
		Ptr<CWindowTheme>	pTheme;
		Ptr<CMenuStyle>		pStyle;
		Ptr<CMenuContainer>	pMenu;
		Ptr<CMenuItem>		pCut;
		Ptr<CMenuItem>		pCopy;
		Ptr<CMenuItem>		pPaste;
		Ptr<CFont>			pDim;
		CPointer			pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();
		pDim = GenerateMenuFont(pTestWindow);
		pStyle->SetDimFont(pDim);

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pCut = pMenu->AddItem("Cut");
		pCopy = pMenu->AddItem("Copy");
		pPaste = pMenu->AddItem("Paste");

		//Through the item.
		pCopy->SetEnabled(false);
		AssertFalse(pCopy->IsEnabled());
		AssertFalse(pMenu->IsRowEnabled(pMenu->GetItemRow(pCopy)));
		AssertTrue(pCopy->GetLabel()->GetFont() == pDim);
		AssertFalse(pMenu->Select(pMenu->GetItemRow(pCopy)));

		//Through the row.
		pMenu->SetRowEnabled(pMenu->GetItemRow(pCopy), true);
		AssertTrue(pCopy->IsEnabled());
		AssertTrue(pCopy->GetLabel()->GetFont() == pStyle->GetFont());
		pMenu->SetRowEnabled(pMenu->GetItemRow(pPaste), false);
		AssertFalse(pPaste->IsEnabled());
		AssertTrue(pPaste->GetLabel()->GetFont() == pDim);

		//The selected item disabled.
		AssertTrue(pMenu->Select(pMenu->GetItemRow(pCut)));
		pCut->SetEnabled(false);
		AssertInt(-1, pMenu->GetSelected());

		pCut = NULL;
		pCopy = NULL;
		pPaste = NULL;
		pDim = NULL;
		pMenu = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//An application's command for the menu tests: logs when it runs, and can be turned off.
class CTestMenuCommand
{
public:
	CChars*		mpszLog;
	bool		mbCanBuild;

	void Build(void) { mpszLog->Append("Build;"); }
	bool CanBuild(void) { return mbCanBuild; }
};


//////////////////////////////////////////////////////////////////////////
//
// A menu item made from an application command has its caption, shows its
// keys, is enabled as the menu opens only while the command can run, and
// runs it when clicked.  A tool button for the command runs it too.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuCommandItems(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>		pTestWindow;
		Ptr<CWindowTheme>	pTheme;
		Ptr<CMenuContainer>	pMenu;
		Ptr<CMenuItem>		pItem;
		Ptr<CButton>		pButton;
		Ptr<CCommandSet>	pCommands;
		Ptr<CCommand>		pBuild;
		CTestMenuCommand	cCommand;
		CPointer			pNull;
		CChars				szLog;

		szLog.Init();
		cCommand.mpszLog = &szLog;
		cCommand.mbCanBuild = true;
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));

		pCommands = OTMalloc<CCommandSet>();
		pBuild = pCommands->Add("Build", "Build Solution", "Shift+Control+B", Ptr<CImageCel>(), &cCommand, &CTestMenuCommand::Build);
		pBuild->SetEnabledCheck(&cCommand, &CTestMenuCommand::CanBuild);

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pItem = pMenu->AddItem(pBuild);
		AssertString("Build Solution", pItem->GetText());
		AssertString("Ctrl+Shift+B", pItem->GetShortcut());
		AssertTrue(pItem->GetCommand() == pBuild);

		//Clicking runs it.
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertTrue(pItem->IsEnabled());
		pMenu->Click(pItem);
		AssertLog("Build;");

		//While it can't run its item is disabled as the menu opens, and clicking it does nothing.
		cCommand.mbCanBuild = false;
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertFalse(pItem->IsEnabled());
		pMenu->Click(pItem);
		AssertLog("");
		pMenu->Close();

		//A tool button runs it, if it can run.
		pButton = OTMalloc<CButton>(pTestWindow, pTheme, "Build");
		pButton->SetCommand(pBuild);
		pButton->Click();
		AssertLog("");
		cCommand.mbCanBuild = true;
		pButton->Click();
		AssertLog("Build;");

		pButton = NULL;
		pItem = NULL;
		pBuild = NULL;
		pCommands = NULL;
		pMenu = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//An on/off command for the menu tests.
class CTestMenuToggle
{
public:
	bool	mbOn;

	void Toggle(void) { mbOn = !mbOn; }
	bool IsOn(void) { return mbOn; }
};


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of the window in pcRect aren't sColour (a 24 bit
// window, painted).
//
//////////////////////////////////////////////////////////////////////////
int32 CountPixelsNot(Ptr<CWindow> pWindow, CInt32Rect* pcRect, ARGB32 sColour)
{
	Ptr<CImage>	pPixels;
	uint8*		puiPixels;
	uint8*		puiPixel;
	int32		iWidth;
	int32		x;
	int32		y;
	int32		iCount;

	pPixels = pWindow->GetCanvas()->ReadPixels();
	puiPixels = (uint8*)pPixels->GetData();
	iWidth = pWindow->GetCanvas()->GetActualSize().x;
	iCount = 0;
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			puiPixel = &puiPixels[(y * iWidth + x) * 3];
			if ((puiPixel[0] != Get8BitRedColour(sColour)) || (puiPixel[1] != Get8BitGreenColour(sColour)) || (puiPixel[2] != Get8BitBlueColour(sColour)))
			{
				iCount++;
			}
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A menu item shows that it is on, as IntelliJ's: one with no icon has a
// tick in its icon column, one with an icon keeps it in a rounded frame of
// the menu bar's hover colour (a toolbar button's look when on).  An item
// made from a command is set from its IsChecked as the menu opens; the
// item's own icon is still its icon while the tick shows.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuCheckedItems(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>		pTestWindow;
		Ptr<CWindowTheme>	pTheme;
		Ptr<CMenuContainer>	pMenu;
		Ptr<CMenuItem>		pWrap;
		Ptr<CMenuItem>		pPreview;
		Ptr<CMenuItem>		pHand;
		Ptr<CCommandSet>	pCommands;
		Ptr<CImageCel>		pIcon;
		CTestMenuToggle		cWrap;
		CTestMenuToggle		cPreview;
		CPointer			pNull;
		CInt32Rect			cWrapIcon;
		CInt32Rect			cPreviewIcon;
		CInt32Rect			cFrameEdge;
		ARGB32				sBackground;
		ARGB32				sHover;
		int32				iPreviewPixels;
		int32				iLeft;
		int32				iTop;

		cWrap.mbOn = false;
		cPreview.mbOn = false;
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		sBackground = pTheme->GetColour(TC_MenuBackground);
		sHover = pTheme->GetColour(TC_MenuHover);
		pIcon = pTheme->GetImage(TI_Refresh);

		pCommands = OTMalloc<CCommandSet>();
		pCommands->Add("Wrap", "Soft Wrap", "", Ptr<CImageCel>(), &cWrap, &CTestMenuToggle::Toggle)->SetCheckedCheck(&cWrap, &CTestMenuToggle::IsOn);
		pCommands->Add("Preview", "Preview", "", pIcon, &cPreview, &CTestMenuToggle::Toggle)->SetCheckedCheck(&cPreview, &CTestMenuToggle::IsOn);

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pWrap = pMenu->AddItem(pCommands->Find("Wrap"));
		pPreview = pMenu->AddItem(pCommands->Find("Preview"));
		pHand = pMenu->AddItem("By Hand", Ptr<CImageCel>());

		//Off: nothing in the empty icon column, the icon on its own.
		pMenu->Open(SInt32Vec2(10, 10), NULL, false);
		AssertFalse(pWrap->IsChecked());
		AssertFalse(pPreview->IsChecked());
		AssertTrue(pWrap->GetIconComponent()->GetCel().IsNull());
		AssertTrue(pPreview->GetIconComponent()->GetCel() == pIcon);
		AssertTrue(pPreview->GetIconComponent()->GetBacking().IsNull());
		pTestWindow->Paint();
		pPreview->GetIconComponent()->GetDrawnArea(&cPreviewIcon);
		AssertTrue(cPreviewIcon.GetWidth() > 0);
		iPreviewPixels = CountPixelsNot(pTestWindow, &cPreviewIcon, sBackground);
		pMenu->Close();

		//On, as the menu opens: the tick, and the icon framed.
		cWrap.mbOn = true;
		cPreview.mbOn = true;
		pMenu->Open(SInt32Vec2(10, 10), NULL, false);
		AssertTrue(pWrap->IsChecked());
		AssertTrue(pPreview->IsChecked());
		AssertTrue(pWrap->GetIconComponent()->GetCel() == pTheme->GetImage(TI_Tick));
		AssertTrue(pWrap->GetIcon().IsNull());
		AssertTrue(pPreview->GetIconComponent()->GetCel() == pIcon);
		AssertTrue(pPreview->GetIcon() == pIcon);
		AssertTrue(pPreview->GetIconComponent()->GetBacking().IsNotNull());
		pTestWindow->Paint();
		pWrap->GetIconComponent()->GetDrawnArea(&cWrapIcon);
		AssertTrue(CountPixelsNot(pTestWindow, &cWrapIcon, sBackground) > 0);

		//The frame: the row just above the icon, inside the frame's padding, is the hover colour across the icon's
		//width, and the framed icon has more pixels that aren't the menu's background than the bare one.
		iLeft = cPreviewIcon.GetLeft() + (cPreviewIcon.GetWidth() - pIcon->GetSubImage()->GetFullWidth()) / 2;
		iTop = cPreviewIcon.GetTop() + (cPreviewIcon.GetHeight() - pIcon->GetSubImage()->GetFullHeight()) / 2 - 1;
		cFrameEdge.Init(iLeft, iTop, iLeft + pIcon->GetSubImage()->GetFullWidth(), iTop + 1);
		AssertInt(0, CountPixelsNot(pTestWindow, &cFrameEdge, sHover));
		AssertTrue(CountPixelsNot(pTestWindow, &cPreviewIcon, sBackground) > iPreviewPixels);
		pMenu->Close();

		//Off again: the column empty, the frame gone.
		cWrap.mbOn = false;
		cPreview.mbOn = false;
		pMenu->Open(SInt32Vec2(10, 10), NULL, false);
		AssertTrue(pWrap->GetIconComponent()->GetCel().IsNull());
		AssertTrue(pPreview->GetIconComponent()->GetBacking().IsNull());
		pTestWindow->Paint();
		AssertInt(0, CountPixelsNot(pTestWindow, &cWrapIcon, sBackground));
		AssertInt(iPreviewPixels, CountPixelsNot(pTestWindow, &cPreviewIcon, sBackground));
		pMenu->Close();

		//An item made by hand is on while it is set on; with no command, the menu opening leaves it as it is.
		pHand->SetChecked(true);
		pMenu->Open(SInt32Vec2(10, 10), NULL, false);
		AssertTrue(pHand->IsChecked());
		AssertTrue(pHand->GetIconComponent()->GetCel() == pTheme->GetImage(TI_Tick));
		pHand->SetChecked(false);
		AssertTrue(pHand->GetIconComponent()->GetCel().IsNull());

		//An icon given while on is framed; taken away while on, the tick shows.
		pHand->SetChecked(true);
		pHand->SetIcon(pIcon);
		AssertTrue(pHand->GetIconComponent()->GetCel() == pIcon);
		AssertTrue(pHand->GetIconComponent()->GetBacking().IsNotNull());
		pHand->SetIcon(Ptr<CImageCel>());
		AssertTrue(pHand->GetIconComponent()->GetCel() == pTheme->GetImage(TI_Tick));
		AssertTrue(pHand->GetIconComponent()->GetBacking().IsNull());
		pMenu->Close();

		pIcon = NULL;
		pHand = NULL;
		pPreview = NULL;
		pWrap = NULL;
		pCommands = NULL;
		pMenu = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// A posted command's functions, and the log each writes.
//
//////////////////////////////////////////////////////////////////////////
class CTestPostedCommand
{
public:
	CChars*		mpszLog;
	bool		mbCanRun;

	void Show(void) { mpszLog->Append("Show;"); }
	bool Ask(void) { mpszLog->Append("Ask;"); return true; }
	void Given(CCommand* pcCommand) { mpszLog->Append("Given:"); mpszLog->Append(pcCommand->GetName()); mpszLog->Append(";"); }
	bool CanRun(void) { return mbCanRun; }
};


//////////////////////////////////////////////////////////////////////////
//
// The log's lines while it is captured (StartLogCapture), from
// EndLogCapture into szDest.
//
//////////////////////////////////////////////////////////////////////////
static void StartLogCapture(CMemoryFile* pcMemory, SLogConfig* psLogConfig)
{
	*psLogConfig = gcLogger.SetSilent();
	pcMemory->Init();
	gcLogger.AddOutput(pcMemory);
}


static void EndLogCapture(CMemoryFile* pcMemory, SLogConfig* psLogConfig, char* szDest, size uiSize)
{
	CFileBasic	cBasicMemory;

	gcLogger.RemoveOutput(pcMemory);
	gcLogger.SetConfig(psLogConfig);
	memset(szDest, 0, uiSize);
	pcMemory->Open(EFM_Read);
	cBasicMemory.Init(pcMemory);
	if (cBasicMemory.Size() > 0)
	{
		cBasicMemory.ReadStringChars(szDest, (int)((cBasicMemory.Size() < (filePos)uiSize - 1) ? cBasicMemory.Size() : (filePos)uiSize - 1));
	}
	pcMemory->Close();
	pcMemory->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command added with AddPosted hasn't run when Run returns: it runs at
// its window's next tick (RunPosted), once however often it was run, in
// each of Add's three forms; disabled, nothing is posted.  Added before
// the set has a window, it says so and runs at once.  A command added
// with Add runs at once.  A posted command freed with its run posted
// takes it back; one whose window was freed first runs at once.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuPostedCommands(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CCommandSet>		pCommands;
		Ptr<CCommandSet>		pEarly;
		Ptr<CCommand>			pShow;
		Ptr<CCommand>			pAsk;
		Ptr<CCommand>			pGiven;
		Ptr<CCommand>			pNow;
		Ptr<CCommand>			pUnposted;
		CTestPostedCommand		cCommand;
		CPointer				pNull;
		CChars					szLog;
		CMemoryFile				cMemory;
		SLogConfig				sLogConfig;
		char					szCaptured[1024];

		szLog.Init();
		cCommand.mpszLog = &szLog;
		cCommand.mbCanRun = true;
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Posted Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pCommands = OTMallocHeldByRoot<CCommandSet>();
		pCommands->SetPostWindow(pTestWindow);
		pShow = pCommands->AddPosted("Show", "Show...", "", Ptr<CImageCel>(), &cCommand, &CTestPostedCommand::Show);
		pShow->SetEnabledCheck(&cCommand, &CTestPostedCommand::CanRun);
		pAsk = pCommands->AddPosted("Ask", "Ask...", "", Ptr<CImageCel>(), &cCommand, &CTestPostedCommand::Ask);
		pGiven = pCommands->AddPosted("Given", "Given...", "", Ptr<CImageCel>(), &cCommand, &CTestPostedCommand::Given);
		pNow = pCommands->Add("Now", "Now", "", Ptr<CImageCel>(), &cCommand, &CTestPostedCommand::Show);
		AssertTrue(pShow->IsPosted());
		AssertFalse(pNow->IsPosted());

		//Posted, it hasn't run when Run returns, and runs at the next tick.
		AssertTrue(pShow->Run());
		AssertLog("");
		AssertSize(1, pTestWindow->NumPosted());
		pTestWindow->RunPosted();
		AssertLog("Show;");
		AssertSize(0, pTestWindow->NumPosted());

		//Run twice before the tick, it runs once.
		AssertTrue(pCommands->Run("Show"));
		AssertTrue(pShow->Run());
		AssertSize(1, pTestWindow->NumPosted());
		pTestWindow->RunPosted();
		AssertLog("Show;");

		//The other two forms, in the order they were run; one given the command is given it.
		AssertTrue(pGiven->Run());
		AssertTrue(pAsk->Run());
		AssertLog("");
		pTestWindow->RunPosted();
		AssertLog("Given:Given;Ask;");

		//Disabled, nothing is posted.
		cCommand.mbCanRun = false;
		AssertFalse(pShow->Run());
		AssertSize(0, pTestWindow->NumPosted());
		cCommand.mbCanRun = true;

		//Added with Add, it runs at once.
		AssertTrue(pNow->Run());
		AssertLog("Show;");
		AssertSize(0, pTestWindow->NumPosted());

		//Added posted to a set with no window, it says so and runs at once.
		pEarly = OTMalloc<CCommandSet>();
		StartLogCapture(&cMemory, &sLogConfig);
		pUnposted = pEarly->AddPosted("Early", "Early...", "", Ptr<CImageCel>(), &cCommand, &CTestPostedCommand::Show);
		EndLogCapture(&cMemory, &sLogConfig, szCaptured, sizeof(szCaptured));
		AssertTrue(strstr(szCaptured, "The command [Early] is added posted but the set has no window to post it to") != NULL);
		AssertTrue(pUnposted.IsNotNull());
		AssertFalse(pUnposted->IsPosted());
		AssertTrue(pUnposted->Run());
		AssertLog("Show;");
		pUnposted = NULL;
		pEarly = NULL;

		//Freed with its run posted, it takes it back.
		AssertTrue(pAsk->Run());
		AssertSize(1, pTestWindow->NumPosted());
		pAsk = NULL;
		AssertTrue(pCommands->Remove("Ask", NULL));
		AssertSize(0, pTestWindow->NumPosted());
		pTestWindow->RunPosted();
		AssertLog("");

		//Its window freed first, it runs at once, and is freed later touching nothing.
		AssertTrue(pShow->Run());
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		AssertTrue(pShow->Run());
		AssertLog("Show;");

		pShow = NULL;
		pGiven = NULL;
		pNow = NULL;
		ORoot()->Remove(pCommands);
		pCommands = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// An item's own click event is called before its menu's (and its
// sub menu's root's), for the item clicked only.  Click clicks as Enter
// does: not a disabled item, nor one that opens a sub menu.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuItemClickEvent(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CMenuStyle>				pStyle;
		Ptr<CMenuContainer>			pMenu;
		Ptr<CMenuContainer>			pSub;
		Ptr<CMenuItem>				pOpen;
		Ptr<CMenuItem>				pSave;
		Ptr<CMenuItem>				pRecent;
		Ptr<CMenuItem>				pFirst;
		CTestMenuListener			cMenuListener;
		CTestMenuListener			cItemListener;
		CPointer					pNull;
		CChars						szLog;

		szLog.Init();
		cMenuListener.Init(&szLog);
		cItemListener.Init(&szLog);
		cItemListener.mszPrefix = "Item:";
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pSub = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pFirst = pSub->AddItem("First");
		pOpen = pMenu->AddItem("Open");
		pSave = pMenu->AddItem("Save");
		pRecent = pMenu->AddItem("Recent", NULL, pSub);
		pMenu->GetItemClickEvent()->Add(&cMenuListener, &CTestMenuListener::MenuItemClicked);
		pSave->GetClickEvent()->Add(&cItemListener, &CTestMenuListener::MenuItemClicked);
		pFirst->GetClickEvent()->Add(&cItemListener, &CTestMenuListener::MenuItemClicked);

		//Enter on Save: its own event first, then the menu's.  Open has no listener of its own.
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertLog("Item:Save;Clicked:Save;");
		pMenu->Click(pOpen);
		AssertLog("Clicked:Open;");

		//An item of a sub menu: its own, then the menu it was reached from.
		pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		pTestWindow->Layout();
		pMenu->OpenSubMenu(pMenu->GetItemRow(pRecent), true);
		pSub->Click(pFirst);
		AssertLog("Item:First;Clicked:First;");
		AssertFalse(pMenu->IsOpen());

		//Disabled or with a sub menu, Click does nothing.
		pSave->SetEnabled(false);
		pMenu->Click(pSave);
		pMenu->Click(pRecent);
		AssertLog("");

		pSave->GetClickEvent()->Remove(&cItemListener);
		pFirst->GetClickEvent()->Remove(&cItemListener);
		pMenu->GetItemClickEvent()->Remove(&cMenuListener);
		pOpen = NULL;
		pSave = NULL;
		pRecent = NULL;
		pFirst = NULL;
		pSub = NULL;
		pMenu = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// While a menu's opening event is called its opener is the owner it was
// opened with: a component's context menu is opened for the component.
// After, and without an owner, it has none.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuOpener(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CMenuStyle>				pStyle;
		Ptr<CMenuContainer>			pMenu;
		Ptr<CGridContainer>			pGrid;
		Ptr<CLabel>					pLabel;
		CTestMenuOpenerListener		cOpener;
		CPointer					pNull;

		cOpener.Init();
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pTestWindow->SetContainer(pGrid);
		pLabel = OTMalloc<CLabel>(pTestWindow, pStyle->GetFont(), "Label");
		pGrid->AddComponent(pLabel, 0, 0);

		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pMenu->AddItem("Item");
		pMenu->GetOpeningEvent()->Add(&cOpener, &CTestMenuOpenerListener::MenuOpening);
		pLabel->SetContextMenu(pMenu);

		AssertTrue(pLabel->OpenContextMenu(SInt32Vec2(10, 10)));
		AssertTrue(cOpener.mpcOpener == &pLabel);
		AssertTrue(pMenu->GetOpener().IsNull());
		pMenu->Close();

		pMenu->Open(SInt32Vec2(10, 10), NULL, false);
		AssertNull(cOpener.mpcOpener);
		pMenu->Close();

		pMenu->GetOpeningEvent()->Remove(&cOpener);
		pLabel->SetContextMenu(NULL);
		pMenu = NULL;
		pLabel = NULL;
		pGrid = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The item in pMenu called szText, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMenuItem> FindMenuItem(Ptr<CMenuContainer> pMenu, const char* szText)
{
	size	i;

	for (i = 0; i < pMenu->NumItems(); i++)
	{
		if (pMenu->GetItem(i).IsNotNull() && (strcmp(pMenu->GetItem(i)->GetText(), szText) == 0))
		{
			return pMenu->GetItem(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A window's text menu (CWindow::SetTextMenu): the right button on text
// with no menu of its own opens Cut, Copy, Paste and Select All, which
// act on that text.  Cut and Paste are greyed out where it can't be
// edited.  On a label (which can't take the keys) nothing opens, and a
// component's own menu opens in place of it.  The Menu key opens it too.
// A tool window shown over the window has it as well.  The window is
// 300x200: the text, read only, the text that can be edited, a label and
// text with a menu of its own, side by side.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuTextMenu(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindow>			pTool;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CMenuStyle>			pStyle;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CMenuContainer>		pOwnMenu;
		Ptr<CGridContainer>		pGrid;
		Ptr<CTextArea>			pText;
		Ptr<CTextArea>			pEdit;
		Ptr<CTextArea>			pOwn;
		Ptr<CLabel>				pLabel;
		Ptr<CFocus>				pFocus;
		CPointer				pNull;
		CChars					szClipboard;
		CInt32Rect				cRect;
		size					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pStyle = pTheme->GetMenuStyle();

		pText = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pStyle->GetFont(), "The quick brown fox");
		pText->SetEditable(false);
		pText->SetAlignment(CSH_Stretch, CSV_Stretch);
		pEdit = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pStyle->GetFont(), "jumps over");
		pEdit->SetAlignment(CSH_Stretch, CSV_Stretch);
		pLabel = OTMalloc<CLabel>(pTestWindow, pStyle->GetFont(), "Label");
		pOwn = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pStyle->GetFont(), "the lazy dog");
		pOwn->SetAlignment(CSH_Stretch, CSV_Stretch);
		pOwnMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pOwnMenu->AddItem("Rename");
		pOwn->SetContextMenu(pOwnMenu);
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pGrid->AddComponent(pText, 0, 0, 1, 1, 1, 1);
		pGrid->AddComponent(pEdit, 1, 0, 1, 1, 1, 1);
		pGrid->AddComponent(pLabel, 2, 0, 1, 1, 1, 1);
		pGrid->AddComponent(pOwn, 3, 0, 1, 1, 1, 1);
		pTestWindow->SetContainer(pGrid);
		pTestWindow->Layout();

		//Without one the right button on text opens nothing.
		AssertFalse(pTestWindow->HasTextMenu());
		MoveTo(pTestWindow, SInt32Vec2(pText->GetPosition().x + 5, pText->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(0, pTestWindow->NumPopups());
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//With one it opens on text that can't be edited: Cut and Paste greyed out, Copy and Select All not.
		pTestWindow->SetTextMenu(pTheme);
		AssertTrue(pTestWindow->HasTextMenu());
		pMenu = pTestWindow->GetTextMenu();
		AssertSize(4, pMenu->NumItems());
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertFalse(FindMenuItem(pMenu, "Cut")->IsEnabled());
		AssertTrue(FindMenuItem(pMenu, "Copy")->IsEnabled());
		AssertFalse(FindMenuItem(pMenu, "Paste")->IsEnabled());
		AssertTrue(FindMenuItem(pMenu, "Select All")->IsEnabled());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pMenu->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//Copy, pressed with the selection ("The quick") under the pointer, copies it, and the keys go back to the text.
		pText->GetEditing()->DocumentHome();
		for (i = 0; i < 9; i++)
		{
			pText->GetEditing()->SelectRight();
		}
		MoveTo(pTestWindow, SInt32Vec2(pText->GetPosition().x + 3, pText->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		pTestWindow->Layout();
		MoveTo(pTestWindow, MenuRowCentre(pMenu, 1));
		Click(pTestWindow);
		AssertFalse(pMenu->IsOpen());
		szClipboard.Init();
		AssertTrue(pTestWindow->GetClipboard()->GetText(&szClipboard));
		AssertString("The quick", szClipboard.Text());
		szClipboard.Kill();
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//On text that can be edited Cut and Paste can be pressed, and Paste pastes there.
		MoveTo(pTestWindow, SInt32Vec2(pEdit->GetPosition().x + 5, pEdit->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pMenu->IsOpen());
		AssertTrue(pFocus->GetFocussedComponent() == pMenu);
		AssertTrue(FindMenuItem(pMenu, "Cut")->IsEnabled());
		AssertTrue(FindMenuItem(pMenu, "Paste")->IsEnabled());
		pTestWindow->Layout();
		MoveTo(pTestWindow, MenuRowCentre(pMenu, 2));
		Click(pTestWindow);
		AssertTrue(pFocus->GetFocussedComponent() == pEdit);
		AssertTrue(strstr(pEdit->GetText(), "The quick") != NULL);

		//On a label, which can't take the keys, nothing opens, though text had the keys.
		MoveTo(pTestWindow, SInt32Vec2(pLabel->GetPosition().x + 5, pLabel->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(0, pTestWindow->NumPopups());

		//Text with a menu of its own opens that.
		MoveTo(pTestWindow, SInt32Vec2(pOwn->GetPosition().x + 5, pOwn->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pOwnMenu->IsOpen());
		AssertFalse(pMenu->IsOpen());
		pTestWindow->InputCommand(CIC_ClearSelection, true);

		//The Menu key opens it on the text with the keys.
		pFocus->SetFocus(pText);
		pTestWindow->InputCommand(CIC_ContextMenuKey, true);
		AssertTrue(pMenu->IsOpen());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertTrue(pFocus->GetFocussedComponent() == pText);

		//A tool window shown over it has one too.
		pTool = OTMallocHeldByRoot<CWindow>("Tool Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		AssertFalse(pTool->HasTextMenu());
		cRect.Init(0, 0, 31, 15);
		AssertTrue(pTool->ShowOwned(pTestWindow, &cRect));
		AssertTrue(pTool->HasTextMenu());
		pTool->CloseOwned();
		ORoot()->Remove(pTool);
		pTool = NULL;

		//Taken away, nothing opens.
		pTestWindow->SetTextMenu(NULL);
		AssertFalse(pTestWindow->HasTextMenu());
		MoveTo(pTestWindow, SInt32Vec2(pText->GetPosition().x + 5, pText->GetPosition().y + 5));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertSize(0, pTestWindow->NumPopups());

		pOwn->SetContextMenu(NULL);
		pMenu = NULL;
		pOwnMenu = NULL;
		pFocus = NULL;
		pText = NULL;
		pEdit = NULL;
		pOwn = NULL;
		pLabel = NULL;
		pGrid = NULL;
		pTheme = NULL;
		pStyle = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// A popup given a maximum height is no taller: its menu, taller, scrolls
// in it, the selection moved by the keys scrolling into view.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuPopupMaximumHeight(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CPopup>				pPopup;
		CPointer				pNull;
		CChars					szItem;
		int32					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		for (i = 0; i < 30; i++)
		{
			szItem.Init("Item ");
			szItem.Append(i);
			pMenu->AddItem(szItem.Text());
			szItem.Kill();
		}

		//Without a maximum the popup is as tall as the menu.
		pPopup = pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		AssertTrue(pPopup->GetScrollPane().IsNull());
		AssertInt(-1, pPopup->GetMaximumHeight());
		pTestWindow->Layout();
		AssertTrue(pMenu->GetActualSize().y > 60);
		pMenu->Close();

		//With one it is 60 inside its insets, and the menu, as tall as it was, scrolls in it.
		pPopup = pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		pPopup->SetMaximumHeight(60, CreateScrollPaneTheme(CreateScrollBarImages()));
		pTestWindow->Layout();
		AssertTrue(pPopup->GetScrollPane().IsNotNull());
		AssertInt(60, pPopup->GetScrollPane()->GetActualSize().y);
		AssertTrue(pMenu->GetActualSize().y > 60);
		AssertInt(0, pPopup->GetScrollPane()->GetScrollPosition().y);

		//The last row selected is scrolled to; the first scrolls back.
		pTestWindow->InputCommand(CIC_End, true);
		pTestWindow->Layout();
		AssertInt(29, pMenu->GetSelected());
		AssertInt(pPopup->GetScrollPane()->GetMaximumScrollPosition().y, pPopup->GetScrollPane()->GetScrollPosition().y);
		AssertTrue(pPopup->GetScrollPane()->GetScrollPosition().y > 0);
		pTestWindow->InputCommand(CIC_Home, true);
		pTestWindow->Layout();
		AssertInt(0, pMenu->GetSelected());
		AssertInt(0, pPopup->GetScrollPane()->GetScrollPosition().y);
		pMenu->Close();

		//A menu wider than the window is in a popup no wider than it, so its scroll bar is on it.
		pMenu->AddItem("An item far wider than the three hundred pixel window the menu is opened in, by a long way");
		pPopup = pMenu->Open(SInt32Vec2(10, 10), NULL, true);
		pPopup->SetMaximumHeight(60, CreateScrollPaneTheme(CreateScrollBarImages()));
		pTestWindow->Layout();
		AssertTrue(pMenu->GetDesiredSize().x > 300);
		AssertInt(300, pPopup->GetActualSize().x);
		AssertInt(0, pPopup->GetPosition().x);
		pMenu->Close();

		pPopup = NULL;
		pMenu = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// A menu of iCount items named szName 0, szName 1 and so on.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CreateLongMenu(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szName, int32 iCount)
{
	Ptr<CMenuContainer>	pMenu;
	CChars				szItem;
	int32				i;

	pMenu = OTMalloc<CMenuContainer>(pWindow, pTheme);
	for (i = 0; i < iCount; i++)
	{
		szItem.Init(szName);
		szItem.Append(" ");
		szItem.Append(i);
		pMenu->AddItem(szItem.Text());
		szItem.Kill();
	}
	return pMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// A menu taller than the window doesn't squash its rows: it keeps their
// heights and scrolls in its popup.  A menu bar's stays below the bar,
// cut to the space there; a menu opened elsewhere is moved up and cut to
// the window.  A menu that fits shows no scroll bar.  A sub menu opens
// level with its row as it shows in a scrolled menu, and the wheel over
// the menu closes it.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuScrolls(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CMenuBar>			pBar;
		Ptr<CMenuContainer>		pLong;
		Ptr<CMenuContainer>		pMore;
		Ptr<CMenuContainer>		pEdit;
		Ptr<CMenuContainer>		pContext;
		Ptr<CMenuBarItem>		pLongItem;
		Ptr<CMenuBarItem>		pEditItem;
		Ptr<CMenuItem>			pMoreItem;
		Ptr<CGridContainer>		pGrid;
		Ptr<CPopup>				pPopup;
		Ptr<CPopup>				pSubPopup;
		CPointer				pNull;
		SInsets*				psInsets;
		int32					iBarBottom;
		int32					iMoreRow;
		int32					iTop;
		int32					iHeight;
		int32					iScroll;
		int32					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTestWindow->SetPartialRedraw(true);
		pTestWindow->SetVerifyRedraw(true);
		pTheme = CreateMenuTestTheme(pTestWindow, GenerateMenuFont(pTestWindow));
		pTheme->SetScrollBarImages(CreateScrollBarImages());
		psInsets = pTheme->GetMenuStyle()->GetMenuInsets();

		pLong = CreateLongMenu(pTestWindow, pTheme, "Item", 15);
		pMore = CreateLongMenu(pTestWindow, pTheme, "More", 3);
		pMoreItem = pLong->AddItem("More", NULL, pMore);
		iMoreRow = pLong->GetItemRow(pMoreItem);
		for (i = 0; i < 15; i++)
		{
			pLong->AddItem("Later");
		}
		pEdit = CreateLongMenu(pTestWindow, pTheme, "Edit", 3);
		pContext = CreateLongMenu(pTestWindow, pTheme, "Context", 30);
		pBar = OTMalloc<CMenuBar>(pTestWindow, pTheme);
		pLongItem = pBar->AddMenu("Long", pLong);
		pEditItem = pBar->AddMenu("Edit", pEdit);
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pTestWindow->SetContainer(pGrid);
		pBar->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pBar, 0, 0, 1, 1, 1, 0);
		pGrid->AddComponent(OTMalloc<CCanvas>(pTestWindow, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22))), 0, 1, 1, 1, 1, 1);
		pTestWindow->Layout();
		pTestWindow->Paint();
		iBarBottom = pLongItem->GetPosition().y + pLongItem->GetActualSize().y;

		//The bar's long menu stays below the bar, as tall as the space there, its rows as tall as ever.
		pBar->OpenMenu(pLongItem, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		pPopup = pTestWindow->GetPopup(pLong);
		AssertInt(iBarBottom, pPopup->GetPosition().y);
		AssertInt(200, pPopup->GetPosition().y + pPopup->GetActualSize().y);
		AssertTrue(pPopup->GetScrollPane().IsNotNull());
		AssertTrue(pPopup->GetScrollPane()->GetScrollBar(SBO_Vertical)->IsShown());
		AssertInt(pLong->GetDesiredSize().y, pLong->GetActualSize().y);
		AssertTrue(pLong->GetActualSize().y > 200);

		//The keys scroll the selection into view.
		pTestWindow->InputCommand(CIC_End, true);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertInt((int32)pLong->NumItems() - 1, pLong->GetSelected());
		iScroll = pPopup->GetScrollPane()->GetScrollPosition().y;
		AssertTrue(iScroll > 0);
		AssertInt(pPopup->GetScrollPane()->GetMaximumScrollPosition().y, iScroll);
		pTestWindow->InputCommand(CIC_Home, true);
		pTestWindow->Layout();
		AssertInt(0, pLong->GetSelected());
		AssertInt(0, pPopup->GetScrollPane()->GetScrollPosition().y);

		//Scrolled so More is the third row showing, its sub menu opens level with it where it shows.
		AssertTrue(pLong->GetTrackBounds(false, (size)iMoreRow, &iTop, &iHeight));
		iScroll = iTop - pPopup->GetScrollPane()->GetPosition().y - 2 * iHeight;
		AssertTrue(iScroll > 0);
		pPopup->GetScrollPane()->SetScrollPosition(0, iScroll);
		pTestWindow->Layout();
		AssertInt(iScroll, pPopup->GetScrollPane()->GetScrollPosition().y);
		pLong->OpenSubMenu(iMoreRow, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertTrue(pLong->GetTrackBounds(false, (size)iMoreRow, &iTop, &iHeight));
		AssertInt(pPopup->GetScrollPane()->GetPosition().y + 2 * iHeight, iTop);
		pSubPopup = pTestWindow->GetPopup(pMore);
		AssertTrue(pSubPopup.IsNotNull());
		AssertInt(iTop - psInsets->aiWidths[BEI_Top], pSubPopup->GetPosition().y);
		AssertFalse(pSubPopup->GetScrollPane()->GetScrollBar(SBO_Vertical)->IsShown());

		//The wheel over the long menu scrolls it and closes the sub menu.
		MoveTo(pTestWindow, SInt32Vec2(pPopup->GetPosition().x + 20, iTop + iHeight / 2));
		AssertTrue(pLong->GetOpenSubMenu() == pMore);
		pTestWindow->InputCommand(CIC_WheelUp, true);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertTrue(pLong->GetOpenSubMenu().IsNull());
		AssertTrue(pPopup->GetScrollPane()->GetScrollPosition().y < iScroll);
		pBar->CloseMenu();

		//A menu that fits shows no scroll bar and is as tall as it needs.
		pBar->OpenMenu(pEditItem, false);
		pTestWindow->Layout();
		pTestWindow->Paint();
		pPopup = pTestWindow->GetPopup(pEdit);
		AssertTrue(pPopup->GetScrollPane().IsNotNull());
		AssertFalse(pPopup->GetScrollPane()->GetScrollBar(SBO_Vertical)->IsShown());
		AssertInt(iBarBottom, pPopup->GetPosition().y);
		AssertInt(pEdit->GetDesiredSize().y + psInsets->GetTopAndBottom(), pPopup->GetActualSize().y);
		AssertInt(pEdit->GetDesiredSize().y, pEdit->GetActualSize().y);
		pBar->CloseMenu();

		//Opened low down, a menu not on a bar is moved up and cut to the window.
		pPopup = pContext->Open(SInt32Vec2(10, 150), NULL, true);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertInt(0, pPopup->GetPosition().y);
		AssertInt(200, pPopup->GetActualSize().y);
		AssertTrue(pPopup->GetScrollPane()->GetScrollBar(SBO_Vertical)->IsShown());
		AssertInt(pContext->GetDesiredSize().y, pContext->GetActualSize().y);
		pTestWindow->InputCommand(CIC_End, true);
		pTestWindow->Layout();
		pTestWindow->Paint();
		AssertInt(29, pContext->GetSelected());
		AssertTrue(pPopup->GetScrollPane()->GetScrollPosition().y > 0);
		pContext->Close();
		pTestWindow->Paint();
		AssertSize(0, pTestWindow->GetRedrawMismatches());

		pPopup = NULL;
		pSubPopup = NULL;
		pGrid = NULL;
		pMoreItem = NULL;
		pLongItem = NULL;
		pEditItem = NULL;
		pBar = NULL;
		pLong = NULL;
		pMore = NULL;
		pEdit = NULL;
		pContext = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// The test menus' bar in a window iWidth wide, laid out and painted.
// pcFile and pcEdit are given the File and Edit buttons' bounds, psBar
// the bar's size, and pbEditFound whether the pointer finds Edit just
// inside its left edge.
//
//////////////////////////////////////////////////////////////////////////
void MenuBarInWindowOfWidth(int32 iWidth, CInt32Rect* pcFile, CInt32Rect* pcEdit, SInt32Vec2* psBar, bool* pbEditFound)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		STestMenus				sMenus;
		CPointer				pNull;
		Ptr<CComponent>			pFound;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, iWidth, 100, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Menu Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		CreateTestMenus(pTestWindow, &sMenus);
		pTestWindow->Layout();
		pTestWindow->Paint();

		sMenus.pFileItem->GetActualBounds(pcFile);
		sMenus.pEditItem->GetActualBounds(pcEdit);
		*psBar = sMenus.pBar->GetActualSize();
		pFound = pTestWindow->GetContainer()->FindComponentAt(pcEdit->GetLeft() + 2, pcEdit->GetTop() + pcEdit->GetHeight() / 2);
		*pbEditFound = pFound.IsNotNull() && pFound->IsWithin(sMenus.pEditItem);

		pFound = NULL;
		sMenus.Kill();
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
}


//////////////////////////////////////////////////////////////////////////
//
// A bar too narrow for its buttons doesn't squash them: they keep their
// sizes and places, and the last is cut off at the bar's right edge,
// still found under the pointer where it shows.
//
//////////////////////////////////////////////////////////////////////////
void TestMenuBarNarrow(void)
{
	CInt32Rect			cWideFile;
	CInt32Rect			cWideEdit;
	CInt32Rect			cFile;
	CInt32Rect			cEdit;
	SInt32Vec2			sBar;
	bool				bEditFound;
	int32				iWidth;

	MenuBarInWindowOfWidth(300, &cWideFile, &cWideEdit, &sBar, &bEditFound);
	AssertInt(300, sBar.x);
	AssertInt(cWideFile.GetRight(), cWideEdit.GetLeft());
	AssertTrue(cWideEdit.GetRight() < 300);
	AssertTrue(bEditFound);

	//Half of Edit shows.
	iWidth = cWideFile.GetWidth() + cWideEdit.GetWidth() / 2;
	MenuBarInWindowOfWidth(iWidth, &cFile, &cEdit, &sBar, &bEditFound);
	AssertInt(iWidth, sBar.x);
	AssertTrue(cFile.Equals(&cWideFile));
	AssertTrue(cEdit.Equals(&cWideEdit));
	AssertTrue(cEdit.GetRight() > sBar.x);
	AssertTrue(bEditFound);

	//Edit doesn't show at all, and File is cut off.
	iWidth = cWideFile.GetWidth() / 2;
	MenuBarInWindowOfWidth(iWidth, &cFile, &cEdit, &sBar, &bEditFound);
	AssertInt(iWidth, sBar.x);
	AssertTrue(cFile.Equals(&cWideFile));
	AssertTrue(cEdit.Equals(&cWideEdit));
	AssertFalse(bEditFound);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMenu(void)
{
	BeginTests();
	ObjectsInit();

	TestMenuItemColumns();
	TestMenuBarPointer();
	TestMenuBarKeys();
	TestMenuBarFrames();
	TestPopupDraw();
	TestMenuContextMenu();
	TestMenuTextMenu();
	TestMenuTreeContextMenu();
	TestMenuEnabledAndShortcuts();
	TestMenuItemAndRowEnabledAgree();
	TestMenuCommandItems();
	TestMenuCheckedItems();
	TestMenuPostedCommands();
	TestMenuItemClickEvent();
	TestMenuItemShortcutFromCommand();
	TestMenuOpener();
	TestMenuPopupMaximumHeight();
	TestMenuBarNarrow();
	TestMenuScrolls();
	TestMenuHeldMenus();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


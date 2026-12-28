/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "WindowLib/FlowContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/JewelColours.h"
#include "WindowLib/TagLabel.h"
#include "WindowLib/Window.h"
#include "TestLib/AssertGeometric.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"
#include "TickTestRefWindow.h"


#define TAG_TEST_GAP	4
#define TAG_TEST_TAGS	6


//////////////////////////////////////////////////////////////////////////
//
// A tag's its text with the same room at both ends, and its gap's after it and under it.
//
//////////////////////////////////////////////////////////////////////////
static void CheckTag(Ptr<CTagLabel> pTag, Ptr<CFont> pFont, const char* szText)
{
	SInt32Vec2	sSize;

	AssertString(szText, pTag->GetText());
	sSize = pTag->GetDesiredSize();
	AssertInt32Vec2((int)pFont->CalculateWidth(szText) + 16 + TAG_TEST_GAP, 24 + 4 + TAG_TEST_GAP, &sSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Tags in a flow that grows ask for the height of all of the lines that they wrap onto, whatever its width is and as
// the window's resized, and without growing for one line's.
//
//////////////////////////////////////////////////////////////////////////
static void TestTagLabelFlow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pWindow;
		Ptr<CFont>					pFont;
		Ptr<CGridContainer>			pGrid;
		Ptr<CFlowContainer>			pFlow;
		Ptr<CTagLabel>				pTag;
		Ptr<CTagLabel>				pFirst;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		SInt32Vec2					sSize;
		SInt32Vec2					sTag;
		int32						i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OTMallocHeldByRoot<CWindow>("Tag Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFont = ReadLabelFont();
		AssertTrue(pFont.IsNotNull());
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pWindow->SetContainer(pGrid);
		pFlow = OTMalloc<CFlowContainer>(pWindow);
		pFlow->SetSizedByContent(true);
		pFlow->SetAlignment(CSH_Stretch, CSV_Top);
		pGrid->AddComponent(pFlow, 0, 0, 1, 1, 1, 0);
		for (i = 0; i < TAG_TEST_TAGS; i++)
		{
			pTag = OTMalloc<CTagLabel>(pWindow, pFont, "Sociable", JEWEL_SEPARATOR, TAG_TEST_GAP);
			CheckTag(pTag, pFont, "Sociable");
			pFlow->AddComponent(pTag);
			pFirst = (i == 0) ? pTag : pFirst;
		}
		sTag = pFirst->GetDesiredSize();
		AssertInt(2, 200 / sTag.x);  //As many as go on a line.
		AssertFalse(pFlow->IsGrowing());
		pWindow->Layout();
		sSize = pFlow->GetRequiredSize();
		AssertInt32Vec2(sTag.x * TAG_TEST_TAGS, sTag.y, &sSize);

		pFlow->SetGrows(true);
		AssertTrue(pFlow->IsGrowing());
		pWindow->Layout();
		sSize = pFlow->GetRequiredSize();
		AssertInt32Vec2(sTag.x * 2, sTag.y * 3, &sSize);
		AssertInt(sTag.y * 2, pTag->GetPosition().y - pFlow->GetPosition().y);
		AssertInt(sTag.x, pTag->GetPosition().x - pFlow->GetPosition().x);

		//Text in another length wraps them again, as does one that goes.
		pFirst->SetText("Free with money, and so on");
		CheckTag(pFirst, pFont, "Free with money, and so on");
		pWindow->Layout();
		AssertInt(sTag.y * 3, pFlow->GetRequiredSize().y - pFirst->GetDesiredSize().y);
		pFlow->RemoveComponent(pFirst);
		pFlow->RemoveComponent(pTag);
		pWindow->Layout();
		AssertInt(sTag.y * 2, pFlow->GetRequiredSize().y);

		AssertInt(JEWEL_SEPARATOR, pTag->GetColour());
		pTag->SetColour(JEWEL_BLUE);
		AssertInt(JEWEL_BLUE, pTag->GetColour());

		ValidateLabelObjects();
		pFirst = NULL;
		pTag = NULL;
		pFlow = NULL;
		pGrid = NULL;
		pFont = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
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
void TestTagLabel(void)
{
	BeginTests();
	ObjectsInit();

	TestTagLabelFlow();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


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
#include "BaseLib/UTF8.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageCel.h"
#include "Window.h"
#include "ClearCanvasDraw.h"
#include "ImageCanvasDraw.h"
#include "RichDiagram.h"
#include "RichView.h"


#define RICH_VIEW_GAP			10		//Between blocks.
#define RICH_VIEW_MARGIN		16		//Round the page.
#define RICH_VIEW_INDENT		22		//A list item's text from its bullet's left.
#define RICH_VIEW_BAR			4		//A quote's and a box's bar.
#define RICH_VIEW_PADDING		8		//Inside a box and a code block.
#define RICH_VIEW_CELL_PADDING	5		//Inside a table's cell.
#define RICH_VIEW_MAX_WEIGHT	60		//The most a table's column is weighted, by its longest text.
#define RICH_VIEW_SHORT_COLUMN	20		//A table's column whose longest text is no longer isn't wrapped.


//Each heading level's size, times the family's.
static const float32 gafHeadingScales[] = { 1.0f, 1.9f, 1.5f, 1.25f, 1.1f, 1.0f, 0.9f };


//////////////////////////////////////////////////////////////////////////
//
// The view's colours from a theme's.
//
//////////////////////////////////////////////////////////////////////////
void SRichViewColours::Init(Ptr<CWindowTheme> pTheme)
{
	sBackground = pTheme->GetColour(TC_Editor);
	sText = pTheme->GetColour(TC_Text);
	sHeading = pTheme->GetColour(TC_BrightText);
	sLink = pTheme->GetColour(TC_Accent);
	sCodeBackground = pTheme->GetColour(TC_Panel);
	sCodeText = pTheme->GetColour(TC_Text);
	sRule = pTheme->GetColour(TC_Separator);
	sQuoteBar = pTheme->GetColour(TC_Separator);
	sBoxBackground = pTheme->GetColour(TC_Panel);
	sBoxBar = pTheme->GetColour(TC_Accent);
	sTableHeader = pTheme->GetColour(TC_Panel);
	sSelection = pTheme->GetColour(TC_TextSelection);
	sDiagramBox = pTheme->GetColour(TC_Panel);
	sDiagramBorder = pTheme->GetColour(TC_Accent);
	sDiagramLine = pTheme->GetColour(TC_Text);
	sDiagramCentre = pTheme->GetColour(TC_TextSelection);
	sDiagramMinor = pTheme->GetColour(TC_DimText);
	sDiagramFolded = pTheme->GetColour(TC_Editor);
}


//////////////////////////////////////////////////////////////////////////
//
// Text in pFamily, code in pCodeFamily, in pTheme's colours until they are
// set.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, Ptr<CFontFamily> pCodeFamily)
{
	PreInit();

	CFillContainer::Init(pWindow);
	mpTheme = pTheme;
	mpFamily = pFamily;
	mpCodeFamily = pCodeFamily;
	mpcDocument = NULL;
	msColours.Init(pTheme);
	mpcDiagramFonts = NULL;
	masAreas.Init();
	masPlaces.Init();
	mcLinkPressed.Init();
	mszMenuLink.Init();
	muiBuilds = 0;

	mpBack = MakeFill(msColours.sBackground, -1, -1);
	AddComponent(mpBack);
	OTMallocHeld<CGridContainer>(mpBody, pWindow);
	mpBody->SetAlignment(CSH_Stretch, CSV_Top);
	mpBody->SetInsets(RICH_VIEW_MARGIN, RICH_VIEW_MARGIN, RICH_VIEW_MARGIN, RICH_VIEW_MARGIN);
	mpBody->SetSizedByContent(true);
	OTMallocHeld<CScrollPane>(mpScrollPane, pWindow, pTheme);
	mpScrollPane->SetContent(mpBody);
	mpScrollPane->SetPolicy(SBO_Horizontal, SPP_Never);  //The text wraps to the view's width; a code block scrolls sideways itself.
	mpScrollPane->SetAlignment(CSH_Stretch, CSV_Stretch);
	AddComponent(mpScrollPane);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichView::Class(void)
{
	CFillContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpFamily);
	M_Pointer(mpCodeFamily);
	M_Pointer(mpBack);
	M_Pointer(mpScrollPane);
	M_Pointer(mpBody);
	U_Pointer(mpcDocument);
	U_Data(SRichViewColours, msColours);
	U_Pointer(mpcDiagramFonts);
	U_Unknown(CArrayRichViewAreas, masAreas);
	U_Unknown(CArrayRichViewPlaces, masPlaces);
	U_Unknown(CRichViewLinkEvent, mcLinkPressed);
	M_Pointer(mpLinkMenu);
	U_String(mszMenuLink);
	U_Size(muiBuilds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichView::Free(void)
{
	if (mpWindow.IsNotNull())
	{
		mpWindow->CancelPosted(this);
	}
	mszMenuLink.Kill();
	mcLinkPressed.Kill();
	masPlaces.Kill();
	masAreas.Kill();
	SafeKill(mpcDocument);
	CFillContainer::Free();
}
SRichViewColours* CRichView::GetColours(void) { return &msColours; }


//////////////////////////////////////////////////////////////////////////
//
// The fonts diagrams are measured and drawn with, the website's; NULL
// shows each diagram's source.  A document shown is made again with them.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::SetDiagramFonts(CDiagramFonts* pcFonts)
{
	if (mpcDiagramFonts == pcFonts)
	{
		return;
	}
	mpcDiagramFonts = pcFonts;
	if (mpcDocument != NULL)
	{
		Rebuild();
	}
}
CRichDocument* CRichView::GetDocument(void) { return mpcDocument; }
CRichViewLinkEvent* CRichView::GetLinkEvent(void) { return &mcLinkPressed; }
Ptr<CScrollPane> CRichView::GetScrollPane(void) { return mpScrollPane; }
Ptr<CGridContainer> CRichView::GetBody(void) { return mpBody; }
size CRichView::NumTextAreas(void) const { return masAreas.NumElements(); }
CTextArea* CRichView::GetTextArea(size uiIndex) { return masAreas.Get(uiIndex)->pcArea; }
CRichBlock* CRichView::GetTextAreaBlock(size uiIndex) { return masAreas.Get(uiIndex)->pcBlock; }
size CRichView::NumBuilds(void) const { return muiBuilds; }


//////////////////////////////////////////////////////////////////////////
//
// The document is made again in the new colours.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::SetColours(SRichViewColours* psColours)
{
	msColours = *psColours;
	mpBack->SetCanvasDraw(OTMalloc<CClearCanvasDraw>(msColours.sBackground));
	Rebuild();
}


//////////////////////////////////////////////////////////////////////////
//
// The view shows pcDocument (NULL for nothing), which it holds from now on
// and kills.  A document that shows the same as the one shown only gives
// that one its lines: nothing is made again, and the view stays where it
// was scrolled.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::SetDocument(CRichDocument* pcDocument)
{
	if ((mpcDocument != NULL) && (pcDocument != NULL) && mpcDocument->GetRoot()->Equals(pcDocument->GetRoot()) && (mpcDocument->NumLinks() == pcDocument->NumLinks()))
	{
		TakeLines(mpcDocument->GetRoot(), pcDocument->GetRoot());
		pcDocument->Kill();
		free(pcDocument);
		return;
	}

	SafeKill(mpcDocument);
	mpcDocument = pcDocument;
	Rebuild();
}


//////////////////////////////////////////////////////////////////////////
//
// pcDest, which shows the same as pcSource, takes its source lines.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::TakeLines(CRichBlock* pcDest, CRichBlock* pcSource)
{
	size	i;

	pcDest->iFirstLine = pcSource->iFirstLine;
	pcDest->iLastLine = pcSource->iLastLine;
	for (i = 0; i < pcDest->NumChildren(); i++)
	{
		TakeLines(pcDest->GetChild(i), pcSource->GetChild(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The components are made again from the document, scrolled where they
// were.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::Rebuild(void)
{
	SInt32Vec2			sScroll;
	size				i;
	CRichBlock*			pcRoot;
	CRichBlock*			pcBlock;
	Ptr<CComponent>		pComponent;
	Ptr<CFillContainer>	pGap;

	sScroll = mpScrollPane->GetScrollPosition();
	mpBody->RemoveAllComponents();
	masAreas.ReInit();
	masPlaces.ReInit();
	muiBuilds++;

	if (mpcDocument != NULL)
	{
		pcRoot = mpcDocument->GetRoot();
		for (i = 0; i < pcRoot->NumChildren(); i++)
		{
			pcBlock = pcRoot->GetChild(i);
			pComponent = MakeBlock(pcBlock, 0);
			if (pComponent.IsNull())
			{
				continue;
			}
			pGap = OTMalloc<CFillContainer>(mpWindow);
			pGap->SetAlignment(CSH_Stretch, CSV_Top);
			pGap->SetInsets((pcBlock->eKind == RBK_Heading) && (i > 0) ? RICH_VIEW_GAP : 0, 0, RICH_VIEW_GAP, 0);
			pGap->AddComponent(pComponent);
			mpBody->AddComponent(pGap, 0, (int)i, 1, 1, 1, 0);
		}
	}
	mpScrollPane->SetScrollPosition(sScroll.x, sScroll.y);
	if (mpWindow.IsNotNull())
	{
		mpWindow->Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Made again at the next tick: a press on a collapsible's title is heard
// by a text area that making the view again takes away.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::RebuildPosted(void)
{
	Rebuild();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichView::AddPlace(CRichBlock* pcBlock, Ptr<CComponent> pComponent, int32 iDepth)
{
	SRichViewPlace*	psPlace;

	if ((pcBlock->iFirstLine < 0) || pComponent.IsNull())
	{
		return;
	}
	psPlace = masPlaces.Add();
	psPlace->pcBlock = pcBlock;
	psPlace->pcComponent = &pComponent;
	psPlace->iDepth = iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// The component that shows a block, NULL for one that shows nothing.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeBlock(CRichBlock* pcBlock, int32 iDepth)
{
	Ptr<CComponent>	pComponent;
	STextStyle		sStyle;
	int32			iLevel;

	switch (pcBlock->eKind)
	{
	case RBK_Paragraph:
	case RBK_TableCell:
		sStyle.Init(false, false, 0.0f, msColours.sText);
		pComponent = MakeText(pcBlock, &sStyle, true);
		break;
	case RBK_Heading:
		iLevel = pcBlock->iLevel;
		if ((iLevel < 1) || (iLevel > 6))
		{
			iLevel = 6;
		}
		sStyle.Init(true, false, mpFamily->GetDefaultPixelSize() * gafHeadingScales[iLevel], msColours.sHeading);
		pComponent = MakeText(pcBlock, &sStyle, true);
		break;
	case RBK_List:
		pComponent = MakeList(pcBlock, iDepth);
		break;
	case RBK_ListItem:
		pComponent = MakeStack(pcBlock, iDepth + 1);
		break;
	case RBK_Table:
		pComponent = MakeTable(pcBlock, iDepth);
		break;
	case RBK_Code:
		pComponent = MakeCode(pcBlock);
		break;
	case RBK_Quote:
		pComponent = MakeQuote(pcBlock, iDepth);
		break;
	case RBK_Box:
	case RBK_Collapsible:
		pComponent = MakeBox(pcBlock, iDepth);
		break;
	case RBK_Image:
		pComponent = MakeImage(pcBlock);
		break;
	case RBK_Rule:
		pComponent = MakeFill(msColours.sRule, -1, 1);
		break;
	case RBK_Diagram:
		pComponent = MakeDiagram(pcBlock);
		break;
	default:
		return NULL;
	}
	AddPlace(pcBlock, pComponent, iDepth);
	return pComponent;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's children one under another, with a gap between them.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CRichView::MakeStack(CRichBlock* pcParent, int32 iDepth)
{
	Ptr<CGridContainer>	pStack;
	Ptr<CComponent>		pComponent;
	Ptr<CFillContainer>	pGap;
	size				i;
	int					iRow;

	pStack = OTMalloc<CGridContainer>(mpWindow);
	pStack->SetAlignment(CSH_Stretch, CSV_Top);
	iRow = 0;
	for (i = 0; i < pcParent->NumChildren(); i++)
	{
		pComponent = MakeBlock(pcParent->GetChild(i), iDepth);
		if (pComponent.IsNull())
		{
			continue;
		}
		pGap = OTMalloc<CFillContainer>(mpWindow);
		pGap->SetAlignment(CSH_Stretch, CSV_Top);
		pGap->SetInsets(0, 0, (i + 1 < pcParent->NumChildren()) ? RICH_VIEW_GAP / 2 : 0, 0);
		pGap->AddComponent(pComponent);
		pStack->AddComponent(pGap, 0, iRow, 1, 1, 1, 0);
		iRow++;
	}
	return pStack;
}


//////////////////////////////////////////////////////////////////////////
//
// A block's text in psStyle, its runs as spans: read only, selectable,
// its links pressed with a plain click.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextArea> CRichView::MakeText(CRichBlock* pcBlock, STextStyle* psStyle, bool bWrap)
{
	Ptr<CTextArea>		pArea;
	STextStyleOverride	sOverride;
	SRichRun*			psRun;
	SRichViewArea*		psArea;
	size				i;
	bool				bLinks;

	pArea = OTMalloc<CTextArea>(mpWindow, mpTheme, mpFamily, pcBlock->szText.Text());
	pArea->SetStyle(psStyle);
	pArea->SetWordWrap(bWrap);
	pArea->SetEditable(false);
	pArea->SetMarkColours(msColours.sSelection, psStyle->sColour);
	pArea->SetAlignment(CSH_Stretch, CSV_Top);

	bLinks = false;
	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		psRun = pcBlock->GetRun(i);
		sOverride.Init();
		if (psRun->uiStyle & RRS_Bold)
		{
			sOverride.SetBold(true);
		}
		if (psRun->uiStyle & RRS_Italic)
		{
			sOverride.SetItalic(true);
		}
		if (psRun->uiStyle & RRS_Superscript)
		{
			sOverride.SetPosition(TP_Superscript);
		}
		if (psRun->uiStyle & RRS_Code)
		{
			sOverride.SetFamily(&mpCodeFamily);
			if (psStyle->fPixelSize > 0.0f)
			{
				sOverride.SetPixelSize(psStyle->fPixelSize * 0.9f);
			}
			pArea->AddBackground(psRun->uiStart, psRun->uiStart + psRun->uiLength, msColours.sCodeBackground);
		}
		if (psRun->bColour)
		{
			sOverride.SetColour(psRun->sColour);
		}
		else if (psRun->iLink >= 0)
		{
			sOverride.SetColour(msColours.sLink);
		}
		if (psRun->iLink >= 0)
		{
			pArea->AddLinkRange(psRun->uiStart, psRun->uiStart + psRun->uiLength);
			bLinks = true;
		}
		if (sOverride.uiSet != 0)
		{
			pArea->AddSpan(psRun->uiStart, psRun->uiLength, &sOverride);
		}
	}
	if (bLinks)
	{
		pArea->SetLinkEvent(true);
		pArea->SetPlainLinks(true);
		pArea->GetLinkEvent()->Add(this, &CRichView::LinkPressed);
		pArea->AddInputAction(CIC_ContextMenu, this, &CRichView::LinkMenuAction);
	}

	psArea = masAreas.Add();
	psArea->pcArea = &pArea;
	psArea->pcBlock = pcBlock;
	psArea->bToggle = false;
	return pArea;
}


//////////////////////////////////////////////////////////////////////////
//
// Each item beside its bullet, or its number counted from the list's
// first.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeList(CRichBlock* pcBlock, int32 iDepth)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CTextArea>		pMarker;
	Ptr<CComponent>		pItem;
	CRichBlock*			pcItem;
	CChars				szMarker;
	size				i;
	int					iRow;

	pGrid = OTMalloc<CGridContainer>(mpWindow);
	pGrid->SetAlignment(CSH_Stretch, CSV_Top);
	iRow = 0;
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		pcItem = pcBlock->GetChild(i);
		szMarker.Init();
		if (pcBlock->iLevel > 0)
		{
			szMarker.Append((int32)(pcBlock->iLevel + i));
			szMarker.Append(".");
		}
		else
		{
			szMarker.Append((iDepth % 2) == 0 ? ChooseSymbol("\xE2\x80\xA2", "*") : ChooseSymbol("\xE2\x97\xA6", "-"));
		}
		pMarker = OTMalloc<CTextArea>(mpWindow, mpTheme, mpFamily, szMarker.Text());
		szMarker.Kill();
		pMarker->SetColour(msColours.sText);
		pMarker->SetEditable(false);
		pMarker->SetSelectable(false);
		pMarker->SetAlignment(CSH_Left, CSV_Top);
		pMarker->SetDesiredSize(RICH_VIEW_INDENT, -1);
		pGrid->AddComponent(pMarker, 0, iRow, 1, 1, 0, 0);

		pItem = MakeBlock(pcItem, iDepth);
		if (pItem.IsNotNull())
		{
			pGrid->AddComponent(pItem, 1, iRow, 1, 1, 1, 0);
		}
		iRow++;
	}
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// A grid of the rows' cells, the heading row on its background in bold, a
// rule under each row.  A column's weight is its longest text's length, so
// the columns share the width as their text needs it; a column of short
// text is as wide as its text, unwrapped.  A table of only those is as
// wide as its columns.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeTable(CRichBlock* pcBlock, int32 iDepth)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CFillContainer>	pCell;
	Ptr<CTextArea>		pText;
	Ptr<CCanvas>		pRule;
	CRichBlock*			pcRow;
	CRichBlock*			pcCell;
	CArrayInt			aiWeights;
	STextStyle			sStyle;
	size				uiRow;
	size				uiCell;
	int					iColumn;
	int					iSpan;
	int					iWeight;
	int					iColumns;

	//The columns' weights, by the longest text each has alone.
	aiWeights.Init();
	iColumns = 0;
	for (uiRow = 0; uiRow < pcBlock->NumChildren(); uiRow++)
	{
		pcRow = pcBlock->GetChild(uiRow);
		iColumn = 0;
		for (uiCell = 0; uiCell < pcRow->NumChildren(); uiCell++)
		{
			pcCell = pcRow->GetChild(uiCell);
			iSpan = (pcCell->iLevel > 1) ? pcCell->iLevel : 1;
			while (aiWeights.NumElements() < (size)(iColumn + iSpan))
			{
				aiWeights.Add(0);
			}
			if (iSpan == 1)
			{
				iWeight = (int)pcCell->szText.Length();
				if (iWeight <= RICH_VIEW_SHORT_COLUMN)
				{
					iWeight = 0;
				}
				else if (iWeight > RICH_VIEW_MAX_WEIGHT)
				{
					iWeight = RICH_VIEW_MAX_WEIGHT;
				}
				if (iWeight > aiWeights.GetValue(iColumn))
				{
					aiWeights.SetValue(iColumn, iWeight);
				}
			}
			iColumn += iSpan;
		}
		if (iColumn > iColumns)
		{
			iColumns = iColumn;
		}
	}

	pGrid = OTMalloc<CGridContainer>(mpWindow);
	//A table of short columns only is as wide as they are, at the left (a grid without weights centres its columns).
	if (GetColumnWeight(&aiWeights, 0, (int)aiWeights.NumElements()) > 0)
	{
		pGrid->SetAlignment(CSH_Stretch, CSV_Top);
	}
	else
	{
		pGrid->SetAlignment(CSH_Left, CSV_Top);
		pGrid->SetSizedByContent(true);
	}
	for (uiRow = 0; uiRow < pcBlock->NumChildren(); uiRow++)
	{
		pcRow = pcBlock->GetChild(uiRow);
		iColumn = 0;
		for (uiCell = 0; uiCell < pcRow->NumChildren(); uiCell++)
		{
			pcCell = pcRow->GetChild(uiCell);
			iSpan = (pcCell->iLevel > 1) ? pcCell->iLevel : 1;
			pCell = OTMalloc<CFillContainer>(mpWindow);
			pCell->SetAlignment(CSH_Stretch, CSV_Stretch);
			pCell->SetInsets(RICH_VIEW_CELL_PADDING, RICH_VIEW_CELL_PADDING * 2, RICH_VIEW_CELL_PADDING, RICH_VIEW_CELL_PADDING);
			sStyle.Init(pcRow->bHeader, false, 0.0f, pcRow->bHeader ? msColours.sHeading : msColours.sText);
			iWeight = GetColumnWeight(&aiWeights, iColumn, iSpan);
			pText = MakeText(pcCell, &sStyle, iWeight > 0);
			pCell->AddComponent(pText);
			if (pcRow->bHeader)
			{
				pGrid->AddComponent(MakeFill(msColours.sTableHeader, -1, -1), iColumn, (int)uiRow, iSpan, 1, iWeight, 0);
			}
			pGrid->AddComponent(pCell, iColumn, (int)uiRow, iSpan, 1, iWeight, 0);
			pRule = MakeFill(msColours.sRule, -1, 1);
			pRule->SetAlignment(CSH_Stretch, CSV_Bottom);
			pGrid->AddComponent(pRule, iColumn, (int)uiRow, iSpan, 1, iWeight, 0);
			iColumn += iSpan;
		}
		AddPlace(pcRow, pCell, iDepth + 1);
	}
	aiWeights.Kill();
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// The weight of a cell iSpan columns wide from iColumn: the most of its
// columns'.  A column whose longest text is short has none: its text
// isn't wrapped, the column is as wide as it.
//
//////////////////////////////////////////////////////////////////////////
int CRichView::GetColumnWeight(CArrayInt* paiWeights, int iColumn, int iSpan)
{
	int		i;
	int		iWeight;

	iWeight = 0;
	for (i = iColumn; i < iColumn + iSpan; i++)
	{
		if (paiWeights->GetValue(i) > iWeight)
		{
			iWeight = paiWeights->GetValue(i);
		}
	}
	return iWeight;
}


//////////////////////////////////////////////////////////////////////////
//
// The code in the code family on its background, not wrapped: a line too
// long for the width scrolls sideways.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeCode(CRichBlock* pcBlock)
{
	Ptr<CFillContainer>	pBox;
	Ptr<CFillContainer>	pInside;
	Ptr<CScrollPane>	pScroll;
	Ptr<CTextArea>		pCode;
	SRichColour*		psColour;
	SRichViewArea*		psArea;
	size				i;
	int32				iHeight;

	pCode = OTMalloc<CTextArea>(mpWindow, mpTheme, mpCodeFamily, pcBlock->szText.Text());
	pCode->SetColour(msColours.sCodeText);
	pCode->SetEditable(false);
	pCode->SetTiledText(true);
	pCode->SetMarkColours(msColours.sSelection, msColours.sCodeText);
	pCode->SetAlignment(CSH_Left, CSV_Top);
	for (i = 0; i < pcBlock->asColours.NumElements(); i++)
	{
		psColour = pcBlock->asColours.Get(i);
		pCode->AddSpan(psColour->uiStart, psColour->uiLength, psColour->sColour);
	}
	psArea = masAreas.Add();
	psArea->pcArea = &pCode;
	psArea->pcBlock = pcBlock;
	psArea->bToggle = false;

	pScroll = OTMalloc<CScrollPane>(mpWindow, mpTheme);
	pScroll->SetContent(pCode);
	pScroll->SetPolicy(SBO_Vertical, SPP_Never);
	iHeight = pCode->GetTextSize().y;
	pScroll->SetDesiredSize(-1, iHeight);
	pScroll->SetAlignment(CSH_Stretch, CSV_Top);

	pInside = OTMalloc<CFillContainer>(mpWindow);
	pInside->SetAlignment(CSH_Stretch, CSV_Top);
	pInside->SetInsets(RICH_VIEW_PADDING, RICH_VIEW_PADDING, RICH_VIEW_PADDING, RICH_VIEW_PADDING);
	pInside->AddComponent(pScroll);

	pBox = OTMalloc<CFillContainer>(mpWindow);
	pBox->SetAlignment(CSH_Stretch, CSV_Top);
	pBox->AddComponent(MakeFill(msColours.sCodeBackground, -1, -1));
	pBox->AddComponent(pInside);
	return pBox;
}


//////////////////////////////////////////////////////////////////////////
//
// The quote's blocks beside a bar.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeQuote(CRichBlock* pcBlock, int32 iDepth)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CGridContainer>	pStack;
	Ptr<CCanvas>		pBar;

	pGrid = OTMalloc<CGridContainer>(mpWindow);
	pGrid->SetAlignment(CSH_Stretch, CSV_Top);
	pBar = MakeFill(msColours.sQuoteBar, RICH_VIEW_BAR, -1);
	pBar->SetAlignment(CSH_Left, CSV_Stretch);
	pGrid->AddComponent(pBar, 0, 0, 1, 1, 0, 0);
	pStack = MakeStack(pcBlock, iDepth + 1);
	pStack->SetInsets(0, 0, 0, RICH_VIEW_PADDING * 2);
	pGrid->AddComponent(pStack, 1, 0, 1, 1, 1, 0);
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// An admonition: a bar, a background, its title in bold and its blocks.
// A collapsible's title opens and closes it, its blocks shown only while
// it is open.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeBox(CRichBlock* pcBlock, int32 iDepth)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CFillContainer>	pFace;
	Ptr<CGridContainer>	pInside;
	Ptr<CGridContainer>	pStack;
	Ptr<CCanvas>		pBar;
	Ptr<CTextArea>		pTitle;
	CChars				szTitle;
	STextStyle			sStyle;
	SRichViewArea*		psArea;
	bool				bShown;

	bShown = (pcBlock->eKind == RBK_Box) || pcBlock->bOpen;

	pGrid = OTMalloc<CGridContainer>(mpWindow);
	pGrid->SetAlignment(CSH_Stretch, CSV_Top);
	pBar = MakeFill(msColours.sBoxBar, RICH_VIEW_BAR, -1);
	pBar->SetAlignment(CSH_Left, CSV_Stretch);
	pGrid->AddComponent(pBar, 0, 0, 1, 1, 0, 0);

	pFace = OTMalloc<CFillContainer>(mpWindow);
	pFace->SetAlignment(CSH_Stretch, CSV_Stretch);
	pFace->AddComponent(MakeFill(msColours.sBoxBackground, -1, -1));
	pInside = OTMalloc<CGridContainer>(mpWindow);
	pInside->SetAlignment(CSH_Stretch, CSV_Top);
	pInside->SetInsets(RICH_VIEW_PADDING, RICH_VIEW_PADDING, RICH_VIEW_PADDING, RICH_VIEW_PADDING);

	szTitle.Init();
	if (pcBlock->eKind == RBK_Collapsible)
	{
		szTitle.Append(pcBlock->bOpen ? ChooseSymbol("\xE2\x96\xBE ", "- ") : ChooseSymbol("\xE2\x96\xB8 ", "+ "));
	}
	if (!pcBlock->szTitle.Empty())
	{
		szTitle.Append(&pcBlock->szTitle);
	}
	else if (!pcBlock->szKind.Empty())
	{
		szTitle.Append(&pcBlock->szKind);
	}
	pTitle = OTMalloc<CTextArea>(mpWindow, mpTheme, mpFamily, szTitle.Text());
	sStyle.Init(true, false, 0.0f, msColours.sHeading);
	pTitle->SetStyle(&sStyle);
	pTitle->SetWordWrap(true);
	pTitle->SetEditable(false);
	pTitle->SetMarkColours(msColours.sSelection, msColours.sHeading);
	pTitle->SetAlignment(CSH_Stretch, CSV_Top);
	if (pcBlock->eKind == RBK_Collapsible)
	{
		pTitle->AddLinkRange(0, szTitle.Length());
		pTitle->SetLinkEvent(true);
		pTitle->SetPlainLinks(true);
		pTitle->GetLinkEvent()->Add(this, &CRichView::LinkPressed);
		psArea = masAreas.Add();
		psArea->pcArea = &pTitle;
		psArea->pcBlock = pcBlock;
		psArea->bToggle = true;
	}
	szTitle.Kill();
	pInside->AddComponent(pTitle, 0, 0, 1, 1, 1, 0);

	if (bShown)
	{
		pStack = MakeStack(pcBlock, iDepth + 1);
		pStack->SetInsets(RICH_VIEW_PADDING / 2, 0, 0, 0);
		pInside->AddComponent(pStack, 0, 1, 1, 1, 1, 0);
	}
	pFace->AddComponent(pInside);
	pGrid->AddComponent(pFace, 1, 0, 1, 1, 1, 0);
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture in the file the block names.  One that can't be read is
// its alternative text.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeImage(CRichBlock* pcBlock)
{
	Ptr<CImage>				pImage;
	Ptr<CImageCel>			pCel;
	Ptr<CCanvas>			pCanvas;
	STextStyle				sStyle;

	pImage = ReadImage(Lifetime(), pcBlock->szTitle.Text());
	if (pImage.IsNull())
	{
		sStyle.Init(false, true, 0.0f, msColours.sText);
		return MakeText(pcBlock, &sStyle, true);
	}
	pCel = OTMalloc<CImageCel>(pImage);
	pCanvas = OTMalloc<CCanvas>(mpWindow, OTMalloc<CImageCanvasDraw>(pCel, false));
	pCanvas->SetAlignment(CSH_Left, CSV_Top);
	return pCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
// A flowchart (CRichDiagram) of the diagram's nodes and edges, laid out
// and drawn as the website's page has it, in a pane that scrolls sideways
// if it is wider than the view.  A diagram with no nodes, one that wasn't
// read as a flowchart, or one in a view given no diagram fonts, is its
// source as code.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CRichView::MakeDiagram(CRichBlock* pcBlock)
{
	Ptr<CRichDiagram>		pChart;
	Ptr<CScrollPane>		pScroll;
	SRichEdge*				psEdge;
	SRichDiagramColours	sColours;
	size					i;

	if (((pcBlock->asNodes.NumElements() == 0) && (pcBlock->pcDiagram == NULL)) || (mpcDiagramFonts == NULL))
	{
		return MakeCode(pcBlock);
	}

	sColours.sBackground = msColours.sBackground;
	sColours.sText = msColours.sText;
	sColours.sBox = msColours.sDiagramBox;
	sColours.sBorder = msColours.sDiagramBorder;
	sColours.sLine = msColours.sDiagramLine;
	sColours.sCentre = msColours.sDiagramCentre;
	sColours.sMinor = msColours.sDiagramMinor;
	sColours.sFolded = msColours.sDiagramFolded;
	pChart = OTMalloc<CRichDiagram>(mpWindow, mpcDiagramFonts, pcBlock->eDirection, pcBlock->pcDiagram == NULL, &sColours, mpFamily->GetDefaultPixelSize());
	pChart->SetAlignment(CSH_Left, CSV_Top);
	if (pcBlock->pcDiagram != NULL)
	{
		pChart->GetDiagram()->Copy(pcBlock->pcDiagram);
	}
	for (i = 0; i < pcBlock->asNodes.NumElements(); i++)
	{
		pChart->AddNode(pcBlock->asNodes.Get(i)->szLabel.Text());
	}
	for (i = 0; i < pcBlock->asEdges.NumElements(); i++)
	{
		psEdge = pcBlock->asEdges.Get(i);
		pChart->AddEdge((size)psEdge->iFrom, (size)psEdge->iTo);
	}

	pScroll = OTMalloc<CScrollPane>(mpWindow, mpTheme);
	pScroll->SetContent(pChart);
	pScroll->SetPolicy(SBO_Vertical, SPP_Never);
	pScroll->SetDesiredSize(-1, pChart->GetDesiredOrRequiredSize().y);
	pScroll->SetAlignment(CSH_Stretch, CSV_Top);
	return pScroll;
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas filled with sColour, iWidth by iHeight (-1 for none: it takes
// its area's).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCanvas> CRichView::MakeFill(ARGB32 sColour, int32 iWidth, int32 iHeight)
{
	Ptr<CCanvas>	pCanvas;

	pCanvas = OTMalloc<CCanvas>(mpWindow, OTMalloc<CClearCanvasDraw>(sColour));
	pCanvas->SetDesiredSize(iWidth, iHeight);
	pCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
	return pCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
// szSymbol (UTF-8) if the family's font draws its first character, else
// szPlain.
//
//////////////////////////////////////////////////////////////////////////
const char* CRichView::ChooseSymbol(const char* szSymbol, const char* szPlain)
{
	Ptr<CFontColours>	pColours;
	CUTF8				cUTF8;
	bool				bHas;

	pColours = mpFamily->GetColours(FS_Regular, mpFamily->GetDefaultPixelSize());
	if (pColours.IsNull())
	{
		return szPlain;
	}

	//A font's glyphs are found by their code points, read from the UTF-8.
	cUTF8.Init(szSymbol);
	bHas = pColours->GetWhite()->GetGlyph(&cUTF8).IsNotNull();
	cUTF8.Kill();
	return bHas ? szSymbol : szPlain;
}


//////////////////////////////////////////////////////////////////////////
//
// A press on a link of one of the view's text areas.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::LinkPressed(CTextArea* pcArea, size uiPosition)
{
	PressLink(pcArea, uiPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// What a press at uiPosition of pcArea's text does: a collapsible's title
// opens or closes it, a link calls the link event with its target.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::PressLink(CTextArea* pcArea, size uiPosition)
{
	SRichViewArea*	psArea;
	const char*		szTarget;

	psArea = FindArea(pcArea);
	if (psArea == NULL)
	{
		return;
	}
	if (psArea->bToggle)
	{
		psArea->pcBlock->bOpen = !psArea->pcBlock->bOpen;
		mpWindow->Post(this, &CRichView::RebuildPosted);
		return;
	}
	szTarget = FindLinkAt(psArea, uiPosition);
	if (szTarget != NULL)
	{
		mcLinkPressed.Call(this, szTarget);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view's text area that is pcArea, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
SRichViewArea* CRichView::FindArea(CComponent* pcArea)
{
	size	i;

	for (i = 0; i < masAreas.NumElements(); i++)
	{
		if (masAreas.Get(i)->pcArea == pcArea)
		{
			return masAreas.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The target of the link the character at uiPosition of an area's text is
// in, NULL if it is in none.
//
//////////////////////////////////////////////////////////////////////////
const char* CRichView::FindLinkAt(SRichViewArea* psArea, size uiPosition)
{
	SRichRun*	psRun;
	size		i;

	for (i = 0; i < psArea->pcBlock->NumRuns(); i++)
	{
		psRun = psArea->pcBlock->GetRun(i);
		if ((psRun->iLink >= 0) && (uiPosition >= psRun->uiStart) && (uiPosition < psRun->uiStart + psRun->uiLength))
		{
			return mpcDocument->GetLink(psRun->iLink);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The menu the right button opens on a link, NULL for none.  It is the
// background's context menu, which the page covers, so only
// LinkMenuAction opens it.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::SetLinkMenu(Ptr<CMenuContainer> pMenu)
{
	mpLinkMenu = pMenu;
	mpBack->SetContextMenu(pMenu);
}


Ptr<CMenuContainer> CRichView::GetLinkMenu(void) const { return mpLinkMenu; }
const char* CRichView::GetMenuLink(void) { return mszMenuLink.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The right button on a text area with links: on one of them the link menu
// opens at the pointer.  Elsewhere the press goes on to the area's parents,
// and so to the window's text menu.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::LinkMenuAction(SComponentInputEvent* psEvent)
{
	Ptr<CComponent>	pUnder;
	SRichViewArea*	psArea;
	const char*		szTarget;
	size			uiPosition;
	SInt32Vec2		sPosition;

	szTarget = NULL;
	psArea = NULL;
	pUnder = mpWindow->GetFocus()->GetMouseOverComponent();
	if (mpLinkMenu.IsNotNull() && pUnder.IsNotNull())
	{
		psArea = FindArea(&pUnder);
	}
	if ((psArea != NULL) && !psArea->bToggle && psArea->pcArea->FindCharacterAt(psEvent->x, psEvent->y, &uiPosition))
	{
		szTarget = FindLinkAt(psArea, uiPosition);
	}
	if (szTarget == NULL)
	{
		psEvent->bPass = true;
		return;
	}
	mszMenuLink.Set(szTarget);
	sPosition = psArea->pcArea->GetPosition();
	mpBack->OpenContextMenu(SInt32Vec2(sPosition.x + psEvent->x, sPosition.y + psEvent->y));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place was laid out, from the body's top.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::GetPlaceSpan(SRichViewPlace* psPlace, int32* piTop, int32* piHeight)
{
	*piTop = psPlace->pcComponent->GetPosition().y - mpBody->GetPosition().y;
	*piHeight = psPlace->pcComponent->GetActualSize().y;
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost place whose lines include iLine, NULL if none does.
//
//////////////////////////////////////////////////////////////////////////
SRichViewPlace* CRichView::FindPlaceAtLine(int32 iLine)
{
	size			i;
	SRichViewPlace*	psPlace;
	SRichViewPlace*	psFound;

	psFound = NULL;
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		if ((iLine >= psPlace->pcBlock->iFirstLine) && (iLine <= psPlace->pcBlock->iLastLine))
		{
			if ((psFound == NULL) || (psPlace->iDepth >= psFound->iDepth))
			{
				psFound = psPlace;
			}
		}
	}
	return psFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The height in the body (from its top) a source line is at: in the block
// made from it, by its share of the block's lines, or at the top of the
// next block if no block was made from it.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichView::FindLineY(int32 iLine)
{
	SRichViewPlace*	psPlace;
	SRichViewPlace*	psNext;
	size			i;
	int32			iTop;
	int32			iHeight;
	int32			iLines;

	psPlace = FindPlaceAtLine(iLine);
	if (psPlace != NULL)
	{
		GetPlaceSpan(psPlace, &iTop, &iHeight);
		iLines = psPlace->pcBlock->iLastLine - psPlace->pcBlock->iFirstLine + 1;
		return iTop + (int32)(((int64)iHeight * (iLine - psPlace->pcBlock->iFirstLine)) / iLines);
	}

	psNext = NULL;
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		if ((psPlace->pcBlock->iFirstLine > iLine) && ((psNext == NULL) || (psPlace->pcBlock->iFirstLine < psNext->pcBlock->iFirstLine)))
		{
			psNext = psPlace;
		}
	}
	if (psNext != NULL)
	{
		GetPlaceSpan(psNext, &iTop, &iHeight);
		return iTop;
	}
	return mpBody->GetActualSize().y;
}


//////////////////////////////////////////////////////////////////////////
//
// The source line at a height in the body: of the innermost block laid
// out there, by its share of the block's height.  -1 with no blocks.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichView::FindLineAtY(int32 y)
{
	size			i;
	SRichViewPlace*	psPlace;
	SRichViewPlace*	psFound;
	SRichViewPlace*	psBefore;
	int32			iTop;
	int32			iHeight;
	int32			iFoundTop;
	int32			iFoundHeight;
	int32			iLines;

	psFound = NULL;
	psBefore = NULL;
	iFoundTop = 0;
	iFoundHeight = 0;
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		GetPlaceSpan(psPlace, &iTop, &iHeight);
		if ((y >= iTop) && (y < iTop + iHeight))
		{
			if ((psFound == NULL) || (psPlace->iDepth >= psFound->iDepth))
			{
				psFound = psPlace;
				iFoundTop = iTop;
				iFoundHeight = iHeight;
			}
		}
		else if (iTop + iHeight <= y)
		{
			psBefore = psPlace;
		}
	}
	if (psFound != NULL)
	{
		iLines = psFound->pcBlock->iLastLine - psFound->pcBlock->iFirstLine + 1;
		return psFound->pcBlock->iFirstLine + (int32)(((int64)(y - iFoundTop) * iLines) / ((iFoundHeight > 0) ? iFoundHeight : 1));
	}
	if (psBefore != NULL)
	{
		return psBefore->pcBlock->iLastLine + 1;
	}
	if (masPlaces.NumElements() > 0)
	{
		return masPlaces.Get(0)->pcBlock->iFirstLine;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The view is scrolled so the source line is at its top.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::ScrollToLine(int32 iLine)
{
	int32	y;

	y = FindLineY(iLine);
	mpScrollPane->SetScrollPosition(mpScrollPane->GetScrollPosition().x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The source line at the view's top.
//
//////////////////////////////////////////////////////////////////////////
int32 CRichView::GetTopLine(void)
{
	return FindLineAtY(mpScrollPane->GetScrollPosition().y);
}


//////////////////////////////////////////////////////////////////////////
//
// Each place as it was laid out, for tests: its kind, its lines, its top
// and its height.
//
//////////////////////////////////////////////////////////////////////////
void CRichView::Print(CChars* pszDest)
{
	size			i;
	SRichViewPlace*	psPlace;
	int32			iTop;
	int32			iHeight;

	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		GetPlaceSpan(psPlace, &iTop, &iHeight);
		pszDest->Append(' ', psPlace->iDepth * 2);
		pszDest->Append(RichBlockKindToString(psPlace->pcBlock->eKind));
		pszDest->Append(" ");
		pszDest->Append(psPlace->pcBlock->iFirstLine);
		pszDest->Append("-");
		pszDest->Append(psPlace->pcBlock->iLastLine);
		pszDest->Append(" y ");
		pszDest->Append(iTop);
		pszDest->Append(" h ");
		pszDest->Append(iHeight);
		pszDest->AppendNewLine();
	}
}


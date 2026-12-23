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
#ifndef __RICH_VIEW_H__
#define __RICH_VIEW_H__
#include "BaseLib/ArrayInt.h"
#include "FillContainer.h"
#include "GridContainer.h"
#include "ScrollPane.h"
#include "TextArea.h"
#include "Canvas.h"
#include "WindowTheme.h"
#include "MenuContainer.h"
#include "ComponentEvent.h"
#include "SupportLib/DiagramFonts.h"
#include "RichDocument.h"


class CRichView;


typedef CComponentValueEvent<CRichView, const char*>	CRichViewLinkEvent;  //The target of the link pressed.


//The colours a rich view draws in.  Init takes them from a theme.
struct SRichViewColours
{
	ARGB32	sBackground;
	ARGB32	sText;
	ARGB32	sHeading;
	ARGB32	sLink;
	ARGB32	sCodeBackground;
	ARGB32	sCodeText;
	ARGB32	sRule;
	ARGB32	sQuoteBar;
	ARGB32	sBoxBackground;
	ARGB32	sBoxBar;
	ARGB32	sTableHeader;
	ARGB32	sSelection;
	ARGB32	sDiagramBox;
	ARGB32	sDiagramBorder;
	ARGB32	sDiagramLine;
	ARGB32	sDiagramCentre;
	ARGB32	sDiagramMinor;
	ARGB32	sDiagramFolded;

	void	Init(Ptr<CWindowTheme> pTheme);
};


//A text area the view made and the block whose text it shows, to find a pressed link's run.
struct SRichViewArea
{
	CTextArea*	pcArea;  //Not held: the view's components hold it.
	CRichBlock*	pcBlock;  //The view's document's.
	bool		bToggle;  //A collapsible's title: a press opens or closes it.
};


typedef CArrayTemplate<SRichViewArea>	CArrayRichViewAreas;


//Where a block with source lines was laid out, to keep a source and the view in step.
struct SRichViewPlace
{
	CRichBlock*		pcBlock;  //The view's document's.
	CComponent*		pcComponent;  //Not held.
	int32			iDepth;
};


typedef CArrayTemplate<SRichViewPlace>	CArrayRichViewPlaces;


//A rich document (CRichDocument) shown laid out, as a rendered Markdown page is: blocks down the width, scrolled.
//A paragraph, a heading, a table's cell and a list item's text are each a read only, word wrapped text area in the
//view's family, its runs as spans: bold, italic, superscript, a code run in the code family on the code background,
//a link in the link colour with the pointer a hand over it.  A press on a link (a press and release without a drag)
//calls the link event with the link's target.  The right button on a link opens the link menu, if it has been given one
//(SetLinkMenu); GetMenuLink is the link's target, for the menu's opening event and its items.  Text can be selected
//within a block and copied.  A code block is in the code family, not wrapped, scrolling sideways, in the colours its
//block gives.  A list's items are beside their bullets or numbers; a table is a grid whose columns are as wide as their
//text is long, shrunk to the width; a quote is beside a bar; a box (an admonition) has a bar, a background and a title;
//a collapsible's title opens and closes it; an image is its picture; a rule is a line.
//
//The view keeps where each block with source lines was laid out, so a source line has a height in the view and a
//height a line (FindLineY, FindLineAtY): an editor beside it and the view can be scrolled together.  A document given
//that shows the same as the one before (CRichBlock::Equals) keeps the components, taking only its lines.
//Design page: Docs/libraries/windowlib/rich-view.md
class CRichView : public CFillContainer
{
CONSTRUCTABLE(CRichView);
DESTRUCTABLE(CRichView);
protected:
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CFontFamily>		mpFamily;
	Ptr<CFontFamily>		mpCodeFamily;
	Ptr<CCanvas>			mpBack;
	Ptr<CScrollPane>		mpScrollPane;
	Ptr<CGridContainer>		mpBody;
	CRichDocument*			mpcDocument;  //Held: given by SetDocument.  NULL for none.
	SRichViewColours		msColours;
	CDiagramFonts*			mpcDiagramFonts;  //Not held: the application's.  NULL draws diagrams as code.
	CArrayRichViewAreas		masAreas;
	CArrayRichViewPlaces	masPlaces;
	CRichViewLinkEvent		mcLinkPressed;
	Ptr<CMenuContainer>		mpLinkMenu;  //NULL for none.
	CChars					mszMenuLink;  //The target of the link it was last opened on.
	size					muiBuilds;  //How many times the components were made, for tests.

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, Ptr<CFontFamily> pCodeFamily);
	void					Class(void) override;
	void					Free(void) override;

	void					SetColours(SRichViewColours* psColours);
	void					SetDiagramFonts(CDiagramFonts* pcFonts);
	SRichViewColours*		GetColours(void);
	void					SetDocument(CRichDocument* pcDocument);
	CRichDocument*			GetDocument(void);
	CRichViewLinkEvent*		GetLinkEvent(void);
	void					SetLinkMenu(Ptr<CMenuContainer> pMenu);
	Ptr<CMenuContainer>		GetLinkMenu(void) const;
	const char*				GetMenuLink(void);
	Ptr<CScrollPane>		GetScrollPane(void);
	Ptr<CGridContainer>		GetBody(void);

	int32					FindLineY(int32 iLine);
	int32					FindLineAtY(int32 y);
	void					ScrollToLine(int32 iLine);
	int32					GetTopLine(void);

	size					NumTextAreas(void) const;
	CTextArea*				GetTextArea(size uiIndex);
	CRichBlock*				GetTextAreaBlock(size uiIndex);
	size					NumBuilds(void) const;
	void					PressLink(CTextArea* pcArea, size uiPosition);
	void					Print(CChars* pszDest);

protected:
	void					Rebuild(void);
	void					RebuildPosted(void);
	void					AddPlace(CRichBlock* pcBlock, Ptr<CComponent> pComponent, int32 iDepth);
	Ptr<CComponent>			MakeBlock(CRichBlock* pcBlock, int32 iDepth);
	Ptr<CGridContainer>		MakeStack(CRichBlock* pcParent, int32 iDepth);
	Ptr<CTextArea>			MakeText(CRichBlock* pcBlock, STextStyle* psStyle, bool bWrap);
	Ptr<CComponent>			MakeList(CRichBlock* pcBlock, int32 iDepth);
	Ptr<CComponent>			MakeTable(CRichBlock* pcBlock, int32 iDepth);
	Ptr<CComponent>			MakeCode(CRichBlock* pcBlock);
	Ptr<CComponent>			MakeQuote(CRichBlock* pcBlock, int32 iDepth);
	Ptr<CComponent>			MakeBox(CRichBlock* pcBlock, int32 iDepth);
	Ptr<CComponent>			MakeImage(CRichBlock* pcBlock);
	Ptr<CComponent>			MakeDiagram(CRichBlock* pcBlock);
	Ptr<CCanvas>			MakeFill(ARGB32 sColour, int32 iWidth, int32 iHeight);
	const char*				ChooseSymbol(const char* szSymbol, const char* szPlain);
	int						GetColumnWeight(CArrayInt* paiWeights, int iColumn, int iSpan);
	void					LinkPressed(CTextArea* pcArea, size uiPosition);
	void					LinkMenuAction(SComponentInputEvent* psEvent);
	SRichViewArea*			FindArea(CComponent* pcArea);
	const char*				FindLinkAt(SRichViewArea* psArea, size uiPosition);
	void					TakeLines(CRichBlock* pcDest, CRichBlock* pcSource);
	void					GetPlaceSpan(SRichViewPlace* psPlace, int32* piTop, int32* piHeight);
	SRichViewPlace*			FindPlaceAtLine(int32 iLine);
};


#endif // __RICH_VIEW_H__


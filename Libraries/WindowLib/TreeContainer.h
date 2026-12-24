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
#ifndef __TREE_CONTAINER_H__
#define __TREE_CONTAINER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "SupportLib/ImageCel.h"
#include "ListContainer.h"
#include "TreeRow.h"


#define TREE_NODE_FONT	((size)-1)


//A node of a tree.  Its children are linked from iFirstChild through their iNextSibling, in the order they were added.
struct STreeNode
{
	int32	iParent;		//TREE_NO_NODE for a node at the top.
	int32	iFirstChild;
	int32	iLastChild;
	int32	iNextSibling;
	int32	iDepth;			//0 at the top.
	int64	iData;			//The user's, to find what the node is of.
	size	uiTextStart;	//In mszTexts.
	size	uiTextLength;
	size	uiFirstRange;	//In masRanges, if uiNumRanges isn't 0.
	size	uiNumRanges;
	int32	iWidth;			//What its row needs across, -1 until it is worked out (GetNodeWidth).
	bool	bExpanded;
	bool	bStruck;		//Its name is struck through (SetNodeStruck).
	bool	bCheckable;		//It has a check box (SetNodeChecked),
	bool	bChecked;		//ticked or not,
	bool	bPartlyChecked;	//or neither, some of what is under it being ticked (SetChecksNested).
	bool	bSelected;		//Selected while it has no row, in a node that is closed (SetMultiSelect).
	bool	bShown;			//Its row has been made at least once (the showing event was called).
};


//A part of a node's text in a font of its own (AddNodeRange): its start in the text, its length and its font's index.
struct STreeNodeRange
{
	size	uiStart;
	size	uiLength;
	size	uiFont;
};


//A piece of a node's name, as NextNodePiece walks them: a range, or the text between two.
struct STreeNodePiece
{
	size	uiStart;		//In the node's text.
	size	uiLength;
	size	uiFont;			//The range's font's index, TREE_NODE_FONT for the node's own.
	size	uiNextRange;	//The node's range after the piece.

	void	Init(void);
};


class CTreeContainer;
typedef CComponentValueEvent<CTreeContainer, int32>	CTreeNodeEvent;  //A node, by its index.


typedef CArrayTemplate<STreeNode>			CArrayTreeNode;
typedef CArrayTemplate<STreeNodeRange>	CArrayTreeNodeRange;


//A tree, as Solution Explorer's: nodes with a chevron that opens and closes them when they have children, an icon and
//a name, each indented by its depth.  A node's name is in the theme's font unless it is given its own (SetNodeFont),
//like a file's in its version control status's colour.  Parts of a name can each have a font of their own
//(AddNodeRange), as a found line's has its line number dim and the text found bold.  A node's name can be struck
//through (SetNodeStruck), each part in its own font's colour, as IntelliJ strikes out a usage excluded from the results.
//The first time a node's row is
//made the showing event is called with it, so whoever made it can give its parts their fonts then, for only the
//nodes seen (ClearNodeRanges, then AddNodeRange), as a results tree colours a line's names from an index.  The rows of the list are the nodes that can be seen: those at the top and those
//in open nodes.  A double click (or enter) on a node with children opens or closes it; on one without, the listeners
//are told it was activated.  A press on the chevron opens or closes its node.  Whoever wants to know that a node was
//opened (to find its children only then, say) hears the expanded event; ExpandAll doesn't call it.  A tree whose
//nodes with children are things to open in themselves (a class with its derived classes under it) can leave the
//opening and closing to the chevron and the left and right keys (SetActivationToggles(false)).  * (on the number pad
//or typed) opens every closed node that can be seen by one level (ExpandLevel), so each press shows a level more;
//while a row is being found by typing, * is part of what is typed.
//
//The rows are all one height, so where each is is worked out, not laid out: row i is i rows down.  The tree only has
//components (CTreeRow) for the rows in view, as many as the scroll pane it is in shows, and as it is scrolled each is
//given the node that came into view (LayoutRows).  A tree of a hundred thousand open nodes has as few components as
//one of a hundred.  How wide the tree is comes from its nodes' texts and fonts, kept for each node (GetNodeWidth).
//
//A tree can have columns after its nodes' names (SetNumColumns, before any node is added), as a tree table's Value and
//Type: each node has a cell in each, text in a font of its own if it is given one (SetCellFont).  Where the columns
//are is its owner's (SetColumnBounds); the name is cut off at the first's left, and the tree is as wide as its columns.
//
//A node can have a check box, between its chevron and its icon (SetNodeChecked), as Visual Studio's Breakpoints window
//has for each breakpoint.  A press on the box, or space on the selected node, ticks it or clears it and tells the
//listeners to the checked event; setting it from code doesn't.  In a tree of nested checks (SetChecksNested), as a
//Commit window's folders of files, a node with boxes under it is ticked while they all are and partly ticked while
//some are: ticking it ticks them all, and clears them when they all were.  A cell can be a check box too (SetCellChecked), as 3ds
//Max's Scene Explorer has for what is hidden and frozen: a press on it ticks it or clears it, selecting nothing, and tells the
//listeners to the cell checked event, GetCheckedColumn being its column.
//
//When several nodes can be selected (SetMultiSelect) the selection is the nodes': one in a node that is closed stays
//selected, seen again when it is opened, and the listeners aren't told.  A plain press or move selects one node alone, of
//those not seen too.
//
//Rows can be dragged onto one another (SetRowsDraggable), as files onto a folder.  A press on one of several selected rows
//keeps them until the button is let go, so all of them can be dragged.  The row under the pointer is highlighted and at
//the edge of its scroll pane the tree scrolls.  Let go over a row that isn't selected, or under the last, the listeners to
//the dropped event are told of the node, or TREE_NO_NODE: what the drop does is theirs.  Let go outside the scroll
//pane it does nothing.
class CTreeContainer : public CListContainer
{
CONSTRUCTABLE(CTreeContainer);
DESTRUCTABLE(CTreeContainer);
protected:
	Ptr<CWindowTheme>	mpTheme;
	CArrayTreeNode		masNodes;
	CChars				mszTexts;
	CArray<CImageCel>	maIcons;		//One for each node, NULL for none.
	CArray<CFont>		maFonts;		//One for each node, NULL for the theme's.
	CArrayTreeNodeRange	masRanges;		//The nodes' ranges, each node's together in the order of its text.
	CArray<CFont>		maRangeFonts;	//The ranges' fonts, each once.
	CArrayInt			maiRowNodes;	//The node of each row.
	CArrayInt			maiTopNodes;	//The nodes at the top, in order.
	size				muiNumColumns;	//After the name.
	CArrayChars			maszCells;		//Each node's cells, node by node.
	CArray<CFont>		maCellFonts;	//The same, NULL for the theme's font.
	CArrayInt			maiCellChecks;	//Each cell's check box: ticked, cleared or, for text, none.
	CArrayInt			maiColumnLefts;	//Each column's left and width, from a row's left.
	CArrayInt			maiColumnWidths;
	int32				miNameWidth;	//Where the name is cut off, 0 when it isn't (there are no columns).
	Ptr<CTreeRowDraw>	mpRowDraw;		//What its owner draws before the nodes' names, NULL for nothing.
	CArray<CTreeRow>	maRows;			//The rows in view's components: row i's is the one at i modulo how many there are.
	SInt32Vec2			msRowsOrigin;	//Where the first row was laid out, in window client space.
	int32				miRowsWidth;	//What the widest row needs across.
	int32				miIndent;		//How far each depth is in.
	int32				miRowHeight;
	int32				miCheckWidth;	//A check box's and the gap after it.
	bool				mbRowsDirty;	//Nodes changed since the rows were made.
	bool				mbRowsBound;	//The rows' components show their nodes as they are now.
	bool				mbLaidOut;
	CTreeNodeEvent		mcExpanded;		//Called when a node is opened (SetExpanded, a chevron's press), with the node.
	CTreeNodeEvent		mcShowing;		//Called the first time a node's row is made, with the node.
	CTreeNodeEvent		mcChecked;		//Called when a press or space ticks or clears a node's check box, with the node.
	bool				mbShowingNode;	//In the showing event: its range changes don't lay the tree out again.
	CTreeNodeEvent		mcCellChecked;	//Called when a press ticks or clears a cell's check box, with the node.
	CTreeNodeEvent		mcDropped;		//Called when the selected rows are dropped on a node, with it.
	int32				miCheckedColumn;	//Of the cell ticked or cleared last.
	int32				miPressedRow;	//The row a drag may start from, -1 for none,
	SInt32Vec2			msPressed;		//and where on the tree it was pressed.
	bool				mbKeptPress;	//It was one of several selected, which it is alone if it is let go without a drag.
	bool				mbDraggingRows;
	bool				mbRowsDraggable;
	bool				mbChecksNested;
	bool				mbActivationToggles;	//A double click or enter on a node with children opens or closes it.

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme);
	void			Class(void) override;
	void			Free(void) override;

	int32			AddNode(int32 iParent, const char* szText, Ptr<CImageCel> pIcon = NULL, int64 iData = 0);
	void			RemoveAllNodes(void);
	int32			NumNodes(void) const;
	char*			GetNodeText(int32 iNode, CChars* pszDest);
	int64			GetNodeData(int32 iNode);
	void			SetNodeFont(int32 iNode, Ptr<CFont> pFont);
	Ptr<CFont>		GetNodeFont(int32 iNode);
	Ptr<CImageCel>	GetNodeIcon(int32 iNode);
	bool			AddNodeRange(int32 iNode, size uiStart, size uiLength, Ptr<CFont> pFont);
	void			ClearNodeRanges(int32 iNode);
	size			NumNodeRanges(int32 iNode);
	bool			GetNodeRange(int32 iNode, size uiIndex, size* puiStart, size* puiLength);
	Ptr<CFont>		GetNodeRangeFont(int32 iNode, size uiIndex);
	void			SetRowDraw(Ptr<CTreeRowDraw> pRowDraw);
	void			RowDrawChanged(void);
	void			SetNodeStruck(int32 iNode, bool bStruck);
	bool			IsNodeStruck(int32 iNode);
	void			SetNodeChecked(int32 iNode, bool bChecked);
	void			RemoveNodeCheck(int32 iNode);
	bool			IsNodeCheckable(int32 iNode);
	bool			IsNodeChecked(int32 iNode);
	bool			IsNodePartlyChecked(int32 iNode);
	void			SetChecksNested(bool bNested);
	void			UpdateNestedChecks(void);
	bool			ToggleNodeChecked(int32 iNode);
	CTreeNodeEvent*	GetCheckedEvent(void);
	int32			GetNodeParent(int32 iNode);
	int32			GetNodeDepth(int32 iNode);
	int32			GetNameLeft(int32 iNode);
	int32			GetFirstChild(int32 iNode);
	int32			GetNextSibling(int32 iNode);
	bool			HasChildren(int32 iNode);
	int32			FindNode(int32 iParent, const char* szText);

	bool			SetNumColumns(size uiNumColumns);
	size			NumColumns(void) const;
	void			SetColumnBounds(int32 iNameWidth, CArrayInt* paiLefts, CArrayInt* paiWidths);
	void			SetCellText(int32 iNode, size uiColumn, const char* szText);
	const char*		GetCellText(int32 iNode, size uiColumn);
	void			SetCellFont(int32 iNode, size uiColumn, Ptr<CFont> pFont);
	Ptr<CFont>		GetCellFont(int32 iNode, size uiColumn);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	void			SetCellChecked(int32 iNode, size uiColumn, bool bChecked);
	bool			IsCellCheckable(int32 iNode, size uiColumn);
	bool			IsCellChecked(int32 iNode, size uiColumn);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	CTreeNodeEvent*	GetCellCheckedEvent(void);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	int32			GetCheckedColumn(void) const;

	void			SetExpanded(int32 iNode, bool bExpanded);
	bool			IsExpanded(int32 iNode);
	void			Toggle(int32 iNode);
	void			ExpandAll(void);
	void			CollapseAll(void);
	CTreeNodeEvent*	GetExpandedEvent(void);
	CTreeNodeEvent*	GetShowingEvent(void);
	void			SetActivationToggles(bool bToggles);
	bool			IsActivationToggles(void) const;

	bool			SelectNode(int32 iNode);
	int32			GetSelectedNode(void);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	void			SetSelectedNodes(CArrayInt* paiNodes);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	void			GetSelectedNodes(CArrayInt* paiDest);
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	bool			IsNodeSelected(int32 iNode);
	int32			NumSelected(void) override;
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	void			SetRowsDraggable(bool bDraggable);
	//noinspection UnusedLibraryFunction: TestWindowLib's TestTree asks it, which the analysed solutions don't build.
	bool			IsDraggingRows(void) const;
	//noinspection UnusedLibraryFunction: used by SculptLib's CSculptExplorer, which the analysed solutions don't build.
	CTreeNodeEvent*	GetDroppedEvent(void);
	int32			GetRowNode(int32 iRow);
	int32			FindNodeRow(int32 iNode);
	void			UpdateRows(void);

	SInt32Vec2		GetDesiredSize(void) override;
	void			SetRequiredSize(void) override;
	void			Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	bool			GetRowBounds(int32 iRow, int32* piTop, int32* piHeight) override;
	bool			GetRowText(int32 iRow, CChars* pszDest) override;
	size			NumRowComponents(void);
	Ptr<CTreeRow>	GetRowComponent(int32 iRow);
	void			ActivateComponent(int x, int y) override;
	void			ExecuteComponent(int x, int y) override;
	void			SelectPress(SComponentInputEvent* psEvent) override;
	void			ContDragSelect(int x, int y);
	void			StopDragSelect(int x, int y);
	void			Left(void);
	void			Right(void);
	size			ExpandLevel(void);
	void			ExpandLevelAction(SComponentInputEvent* psEvent);
	bool			IsOverChevron(int32 iRow, int x);
	bool			IsOverCheck(int32 iRow, int x);
	int32			FindCheckColumn(int32 iRow, int x);
	bool			TakeSpace(void) override;

protected:
	void			RowActivated(int32 iRow) override;
	void			ClearSelected(void) override;
	void			SelectRows(void);
	bool			FindDrop(int x, int y, int32* piRow);
	int32			FindRowAtY(int32 y) override;
	void			AddVisibleRows(int32 iNode);
	bool			IsNodeVisible(int32 iNode);
	bool			NextNodePiece(STreeNode* psNode, STreeNodePiece* psPiece);
	Ptr<CFont>		GetPieceFont(int32 iNode, STreeNodePiece* psPiece);
	int32			GetNodeWidth(int32 iNode);
	void			GetRowsInView(SInt32Vec2 sOrigin, SInt32Vec2 sArea, int32* piFirst, int32* piNum);
	void			LayoutRows(SInt32Vec2 sOrigin, SInt32Vec2 sArea);
	void			BindRow(Ptr<CTreeRow> pRow, int32 iNode);
	void			CellChanged(int32 iNode);
	void			SetCheckedUnder(int32 iNode, bool bChecked);
	void			NodeLookChanged(int32 iNode, bool bWidth);
};


#endif // __TREE_CONTAINER_H__


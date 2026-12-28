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
#ifndef __RICH_DOCUMENT_H__
#define __RICH_DOCUMENT_H__
#include "SupportLib/GraphLayout.h"
#include "SupportLib/Diagram.h"
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "SupportLib/ColourARGB32.h"


//What a block of a rich document is.
enum ERichBlockKind
{
	RBK_Document,		//The root: its children are the document's blocks.
	RBK_Paragraph,		//Text, wrapped.
	RBK_Heading,		//Text, larger by its level (1 to 6).
	RBK_List,			//Its children are its items; iLevel is the first item's number, 0 for bullets.
	RBK_ListItem,		//Its children are its blocks.
	RBK_Table,			//Its children are its rows.
	RBK_TableRow,		//Its children are its cells; bHeader for the heading row.
	RBK_TableCell,		//Text, wrapped; iLevel is its column span (0 or 1 for one).
	RBK_Code,			//Text in the code family, not wrapped, coloured by asColours; szTitle is its language.
	RBK_Quote,			//Its children, beside a bar.
	RBK_Box,			//Its children in a box with a title (szTitle) and a kind (szKind: note, warning ...).
	RBK_Collapsible,	//As a box, its children shown only while bOpen.
	RBK_Image,			//A picture read from szTitle, the file's path; its text is the alternative.
	RBK_Rule,			//A line across.
	RBK_Diagram,		//A flowchart, its nodes and edges (see SRichNode, SRichEdge), or a diagram made whole (pcDiagram), drawn laid out.

	RBK_NumKinds
};


//SRichRun::uiStyle.
#define RRS_Bold			0x01
#define RRS_Italic			0x02
#define RRS_Code			0x04	//In the code family.
#define RRS_Superscript		0x08


//A run of a block's text in one style: from uiStart, uiLength bytes, maybe a link (an index of the document's links),
//maybe in a colour of its own.
struct SRichRun
{
	size	uiStart;
	size	uiLength;
	uint8	uiStyle;
	int32	iLink;			//-1 for none.
	bool	bColour;
	ARGB32	sColour;
};


typedef CArrayTemplate<SRichRun>	CArrayRichRuns;


//A colour over a code block's text.
struct SRichColour
{
	size	uiStart;
	size	uiLength;
	ARGB32	sColour;
};


typedef CArrayTemplate<SRichColour>	CArrayRichColours;


//A box of a diagram: its label (lines split by '\n').
struct SRichNode
{
	CChars	szId;
	CChars	szLabel;
};


typedef CArrayTemplate<SRichNode>	CArrayRichNodes;


//An arrow of a diagram, from a node to a node, by their indices.
struct SRichEdge
{
	int32	iFrom;
	int32	iTo;
};


typedef CArrayTemplate<SRichEdge>	CArrayRichEdges;


//A block of a rich document: its kind, the source lines it was made from (0 based, for keeping a source and its view
//in step; -1 if it has none), its text in runs, or its children.  What a field means for each kind is in
//ERichBlockKind.
//Design page: Docs/libraries/windowlib/rich-view.md
class CRichBlock
{
public:
	ERichBlockKind					eKind;
	int32							iLevel;
	int32							iFirstLine;
	int32							iLastLine;
	bool							bHeader;
	bool							bOpen;
	CChars							szText;
	CChars							szTitle;
	CChars							szKind;
	CArrayRichRuns					asRuns;
	CArrayRichColours				asColours;
	CArrayRichNodes					asNodes;
	CArrayRichEdges					asEdges;
	EGraphDirection					eDirection;  //A diagram's.
	CDiagram*						pcDiagram;	//A diagram its maker made whole (a class diagram), laid out as it is, never turned; NULL for one of nodes and edges.
	CArrayTemplatePtr<CRichBlock>	apcChildren;

	void			Init(ERichBlockKind eKind, int32 iFirstLine, int32 iLastLine);
	void			Kill(void);

	CRichBlock*		AddChild(ERichBlockKind eKind, int32 iFirstLine, int32 iLastLine);
	size			NumChildren(void) const;
	CRichBlock*		GetChild(size uiIndex);

	SRichRun*		AddText(const char* szText, size uiLength, uint8 uiStyle, int32 iLink = -1);
	SRichRun*		AddText(const char* szText, uint8 uiStyle = 0, int32 iLink = -1);
	void			AddColouredText(const char* szText, size uiLength, uint8 uiStyle, ARGB32 sColour);
	size			NumRuns(void) const;
	SRichRun*		GetRun(size uiIndex);
	void			AddColour(size uiStart, size uiLength, ARGB32 sColour);
	int32			AddNode(const char* szId, const char* szLabel);
	int32			FindNode(const char* szId);
	void			AddEdge(int32 iFrom, int32 iTo);
	CDiagram*		AddDiagram(void);
	bool			HasText(void) const;
	bool			Equals(CRichBlock* pcOther);
	void			Print(CChars* pszDest, int iDepth);
};


//A document of blocks of styled text with links, as a rendered Markdown page is, for a CRichView to show.  It knows
//nothing of where it came from: a link is a target its maker gives meaning to (AddLink), and a block's lines are its
//maker's.
class CRichDocument
{
protected:
	CRichBlock	mcRoot;
	CArrayChars	maszLinks;

public:
	void			Init(void);
	void			Kill(void);

	CRichBlock*		GetRoot(void);
	int32			AddLink(const char* szTarget);
	size			NumLinks(void) const;
	const char*		GetLink(int32 iLink);
	bool			Equals(CRichDocument* pcOther);
	void			Print(CChars* pszDest);
};


const char* RichBlockKindToString(ERichBlockKind eKind);


#endif // __RICH_DOCUMENT_H__


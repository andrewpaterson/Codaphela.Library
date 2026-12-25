/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __DIAGRAM_H__
#define __DIAGRAM_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


#define DIAGRAM_UNITS_PER_EM		64		//A diagram's units: 64 to an em, fine enough to zoom.
#define DIAGRAM_HIT_DISTANCE		16		//How near a line a point hits it, in units (a quarter em).

//A diagram's sizes, in its units; WindowLib's CRichDiagram draws with them too (16 pixels an em).
#define DIAGRAM_PADDING_X			40		//Between a box's side and its text.
#define DIAGRAM_PADDING_Y			24		//Between a box's top or bottom and its text.
#define DIAGRAM_LAYER_GAP			144		//Between layers, where the lines run.
#define DIAGRAM_NODE_GAP			72		//Between a layer's boxes.
#define DIAGRAM_RADIUS				16		//A box's corners.
#define DIAGRAM_LINE				6		//A line's width, and a box's border's.
#define DIAGRAM_ARROW_LENGTH		52		//An arrowhead's length: 13 pixels at 16 an em, as the ring diagrams' prototype drew them.
#define DIAGRAM_ARROW_HALF			26		//Half an arrowhead's width.
#define DIAGRAM_SEPARATOR			16		//The space a rule between a class's sections takes.
#define DIAGRAM_UNDERLINE_GAP		6		//From a text's baseline to the top of its underline.
#define DIAGRAM_UNDERLINE			4		//An underline's thickness (a pixel).
#define DIAGRAM_DASH				24		//A dashed line's dashes, and the gaps between them.
#define DIAGRAM_MARGIN				8		//Round a diagram, so its edges' strokes aren't cut.
#define DIAGRAM_HEAVY				14		//A line held by value's width.
#define DIAGRAM_DOT					4		//A dotted line's and border's dots' radius.
#define DIAGRAM_DOT_GAP				16		//From one dot's centre to the next's.
#define DIAGRAM_KEY_SAMPLE			200		//A key's sample line's length.
#define DIAGRAM_KEY_TEXT			248		//From a key's sample line's start to its text.
#define DIAGRAM_KEY_ROW				104		//A key's rows' height, two to a row.
#define DIAGRAM_KEY_TOP				56		//Between the diagram and its key's first row's line.
#define DIAGRAM_CHANNEL_STEP		24		//Between two lines crossing a channel between rows at heights of their own.


//A text line's font: the website's and the IDE's text font (Inter) or code font (JetBrains Mono NL), each regular or
//bold, and the code font italic for what is abstract in a class diagram.
enum EDiagramFont
{
	DF_Text,
	DF_TextBold,
	DF_Code,
	DF_CodeBold,
	DF_TextSmall,	//The text font at three quarters of an em: a box's notes, the key.
	DF_CodeSmall,	//The code font at 13/16 of an em: fields and a line's label in a ring diagram.
	DF_CodeItalic,		//An abstract method in a class diagram.
	DF_CodeBoldItalic,	//An abstract class's name in a class diagram.

	DF_NumFonts
};


//What a text line is in its box.
enum EDiagramTextKind
{
	DTK_Title,		//The box's name.
	DTK_Label,		//A flowchart box's text.
	DTK_Member,		//A field or a method of a class.
	DTK_Separator,	//The rule between a class's sections; it has no text.
	DTK_Note,		//What isn't shown: "+12 more", "(4 fields)".
	DTK_Field,		//A field as its type and name, a tab between: the box's names start in one column.

	DTK_NumKinds
};


//What a box is, which its style is chosen by (the website's CSS classes, the IDE's theme): never a colour.
enum EDiagramBoxStyle
{
	DBS_Box,		//A box as it is.
	DBS_Centre,		//The class a diagram is around (the class explorer's, a class page's).
	DBS_Minor,		//A less important box, drawn quieter.
	DBS_Folded,		//A group of boxes folded into one ("+12 more").

	DBS_NumStyles
};


//What a line is.
enum EDiagramLineStyle
{
	DLS_Flow,		//A flowchart's arrow.
	DLS_Base,		//To a base class.
	DLS_Holds,		//To what a class holds.
	DLS_Uses,		//To what a class uses: dashed.
	DLS_Value,		//To what a class holds by value: heavy.
	DLS_Overrides,	//To an ancestor further up whose virtuals a class overrides: dashed.
	DLS_Body,		//To what only a class's function bodies name: dotted.
	DLS_Outer,		//One step further out (a ring diagram's ring 2): quieter.

	DLS_NumStyles
};


//A box's border, matching its line's (a ring diagram's ring 1).
enum EDiagramBorder
{
	DBB_Solid,
	DBB_Dashed,
	DBB_Dotted,

	DBB_NumBorders
};


//A line's end.
enum EDiagramArrow
{
	DA_None,
	DA_Open,				//An open arrowhead: an association, a flow.
	DA_Triangle,			//A filled triangle.
	DA_HollowTriangle,		//A hollow triangle: inheritance.
	DA_Diamond,				//A filled diamond: composition.
	DA_HollowDiamond,		//A hollow diamond: aggregation.

	DA_NumArrows
};


//A line of a box's text, with the least detail it is shown at: a box shows the lines whose iDetail is at most its
//own.  Its width, and its top and height in its box, are set when the box is measured (0 until then).
struct SDiagramText
{
	CChars		szText;
	CChars		szSymbol;	//The symbol key of the member it shows; empty if none.
	uint8		uiFont;		//EDiagramFont.
	uint8		uiKind;		//EDiagramTextKind.
	int32		iDetail;
	int32		iWidth;
	int32		iTop;		//From its box's top.
	int32		iHeight;
	bool		bUnderline;	//A static member's, as UML draws it.

	void	Init(const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, int32 iDetail, const char* szSymbol);
	void	Kill(void);
};


typedef CArrayTemplate<SDiagramText>	CArrayDiagramTexts;


//A box: what it stands for, its lines, how much of them it shows, and where it is.
struct SDiagramBox
{
	CChars				szSymbol;		//The symbol key of what it stands for (a class's); a flowchart's node's id.
	CChars				szLink;			//Where it links to in an SVG (a class's page), empty for nowhere.
	CArrayDiagramTexts	asTexts;
	uint8				uiStyle;		//EDiagramBoxStyle.
	uint8				uiBorder;		//EDiagramBorder.
	uint8				uiRing;			//In a ring diagram (CDiagramRingLayout): 0 the centre, 1 or 2.
	int32				iDetail;		//Its lines of this detail or less are shown.
	int32				iTypeWidth;		//Its fields' type column, set when it is measured.
	//noinspection UnusedField: TestDiagram reads it, which the analysed solutions don't build; the IDE's class explorer is to.
	int32				iFolded;		//A folded group's boxes; 0 for any other box.
	float32				fImportance;	//What chooses its detail when space runs out: higher keeps more.
	SInt32Vec2			sPosition;		//Its top left.
	SInt32Vec2			sSize;
	bool				bPlaced;		//It has a position: from a layout, or kept from the diagram before (KeepPlaces).

	void	Init(const char* szSymbol, EDiagramBoxStyle eStyle);
	void	Kill(void);
	bool	Contains(SInt32Vec2* psPoint);
};


//A line from one box to another, through its points (the first at the first box's edge, the last at the second's),
//with an arrowhead at each end and a label.
struct SDiagramLine
{
	size				uiFrom;
	size				uiTo;
	uint8				uiStyle;		//EDiagramLineStyle.
	uint8				uiHead;			//EDiagramArrow at uiTo's end.
	uint8				uiTail;			//EDiagramArrow at uiFrom's end.
	CChars				szLabel;		//Its rows one above another, a line feed between.
	uint8				uiLabelFont;	//EDiagramFont: the text font unless set.
	bool				bLabelPlaced;	//A layout placed the label, centred at sLabel, sLabelSize big; else it is at the line's middle.
	SInt32Vec2			sLabel;
	SInt32Vec2			sLabelSize;
	CArrayInt32Vec2		asPoints;

	void	Init(size uiFrom, size uiTo, EDiagramLineStyle eStyle, EDiagramArrow eHead, EDiagramArrow eTail, const char* szLabel);
	void	Kill(void);
	bool	IsNear(SInt32Vec2* psPoint, int32 iDistance);
};


//A row of a diagram's key: a sample of a line and what it means.
struct SDiagramKey
{
	uint8		uiStyle;		//EDiagramLineStyle.
	uint8		uiHead;			//EDiagramArrow.
	CChars		szText;

	void	Init(EDiagramLineStyle eStyle, EDiagramArrow eHead, const char* szText);
	void	Kill(void);
};


typedef CArrayTemplate<SDiagramBox>		CArrayDiagramBoxes;
typedef CArrayTemplate<SDiagramLine>	CArrayDiagramLines;
typedef CArrayTemplate<SDiagramKey>		CArrayDiagramKeys;


//What a point on a diagram hits (CDiagram::HitTest).
enum EDiagramHitKind
{
	DHK_Nothing,
	DHK_Box,		//A box, not one of its lines.
	DHK_Text,		//A line of a box's text.
	DHK_Line,		//A line between boxes.
};


struct SDiagramHit
{
	//noinspection UnusedField: TestDiagram reads it, which the analysed solutions don't build; the IDE's class explorer is to.
	EDiagramHitKind	eKind;
	//noinspection UnusedField: TestDiagram reads it, which the analysed solutions don't build; the IDE's class explorer is to.
	size			uiBox;		//DHK_Box and DHK_Text.
	//noinspection UnusedField: TestDiagram reads it, which the analysed solutions don't build; the IDE's class explorer is to.
	size			uiText;		//DHK_Text: the line, by its place in the box's texts.
	//noinspection UnusedField: TestDiagram reads it, which the analysed solutions don't build; the IDE's class explorer is to.
	size			uiLine;		//DHK_Line.
};


//Design page: Docs/libraries/supportlib/diagrams.md
//A diagram: boxes of text lines and lines between them, in units of 1/64 em, y down.  It knows nothing of Mermaid or
//of where it is drawn: the website writes it as an SVG, the IDE draws it.  Made for a class explorer from the start:
//each box and member line carries its symbol key, levels of detail are data (a box's lines each say the least detail
//they are shown at), folded groups are boxes of their own, a point is hit tested, and a diagram made again keeps the
//places its boxes had (KeepPlaces).  Styles are kinds (EDiagramBoxStyle, EDiagramLineStyle, EDiagramTextKind), never
//colours.  A key to its lines, if it has one, is drawn where its layout puts it.
class CDiagram
{
protected:
	CArrayDiagramBoxes	masBoxes;
	CArrayDiagramLines	masLines;
	CArrayDiagramKeys	masKeys;
	SInt32Vec2			msKeyPosition;		//The key's top left, and its size: set by a layout.
	SInt32Vec2			msKeySize;
	bool				mbKeyPlaced;

public:
	void			Init(void);
	void			Kill(void);

	size			AddBox(const char* szSymbol, EDiagramBoxStyle eStyle);
	SDiagramText*	AddText(size uiBox, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, int32 iDetail = 0, const char* szSymbol = NULL);
	size			AddLine(size uiFrom, size uiTo, EDiagramLineStyle eStyle, EDiagramArrow eHead, EDiagramArrow eTail = DA_None, const char* szLabel = NULL);
	//noinspection UnusedLibraryFunction: TestDiagram calls it, which the analysed solutions don't build; the IDE's class explorer is to.
	size			AddFolded(int32 iBoxes, const char* szText);
	size			AddLabelBox(const char* szSymbol, const char* szLabel);
	//noinspection UnusedLibraryFunction: HCP65-IDE's CPageDiagrams calls it, and the tests, which the analysed solutions don't build.
	size			AddClassBox(const char* szSymbol, const char* szName, const char* szAnnotation, bool bAbstract, EDiagramBoxStyle eStyle);
	SDiagramText*	AddMember(size uiBox, const char* szText, bool bAbstract, const char* szSymbol);
	void			AddKey(EDiagramLineStyle eStyle, EDiagramArrow eHead, const char* szText);
	void			AddClassLinesKey(void);
	void			PlaceKey(SInt32Vec2 sPosition, SInt32Vec2 sSize);
	void			Copy(CDiagram* pcSource);

	size			NumBoxes(void) const;
	SDiagramBox*	GetBox(size uiBox);
	size			NumLines(void) const;
	SDiagramLine*	GetLine(size uiLine);
	size			FindBox(const char* szSymbol);
	size			NumShown(size uiBox);
	SDiagramText*	GetShown(size uiBox, size uiShown);
	size			NumKeys(void) const;
	SDiagramKey*	GetKey(size uiKey);
	bool			IsKeyPlaced(void) const;
	SInt32Vec2		GetKeyPosition(void) const;
	SInt32Vec2		GetKeySize(void) const;

	//noinspection UnusedLibraryFunction: TestDiagram calls it, which the analysed solutions don't build; the IDE's class explorer is to.
	bool			HitTest(SInt32Vec2* psPoint, SDiagramHit* psHit);
	//noinspection UnusedLibraryFunction: TestDiagram calls it, which the analysed solutions don't build; the IDE's class explorer is to.
	size			KeepPlaces(CDiagram* pcBefore);
	void			GetBounds(SInt32Vec2* psMinimum, SInt32Vec2* psMaximum);
};


const char* FindDiagramFieldName(const char* szField);


#endif // __DIAGRAM_H__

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
#ifndef __CODE_EDITOR_H__
#define __CODE_EDITOR_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArraySize.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/FontFamily.h"
#include "Container.h"
#include "Canvas.h"
#include "ClearCanvasDraw.h"
#include "TextArea.h"
#include "ComponentEvent.h"


typedef CArrayTemplate<uint32>	CArrayCodeEditorGapIds;
typedef CArrayTemplate<size>	CArrayCodeEditorLines;
typedef CArrayTemplate<char>	CArrayCodeEditorMarks;


//Lines that changed, like those changed since a file was committed, shown by a bar in the gutter, or by the whole of
//their rows of the gutter (a band, as a diff view shows them).  Lines uiStartLine up to uiEndLine changed; with
//uiStartLine equal to uiEndLine, lines were removed above line uiStartLine.
struct SCodeEditorChangeBar
{
	size	uiStartLine;
	size	uiEndLine;
	ARGB32	sColour;
	bool	bBand;
	bool	bOutline;  //A band that is only a dotted line above its rows and one below them.
};


typedef CArrayTemplate<SCodeEditorChangeBar>	CArrayCodeEditorChangeBars;


//A line's glyph in the gutter's glyph column (SetGlyphColumn), such as a debugger's breakpoint: a character in
//sColour, or an arrow in sColour when bArrow (SetLineArrow), on a cell of sBackground when bBackground.  The background
//is the whole cell, or a circle or a diamond in it (eShape), filled or an outline iThickness thick.  A cGlyph of '\0'
//is none.  An icon (SetLineIcon) is a character on a cell, or on a shape (a bookmark's ribbon), the same struct
//without an arrow; or an image (SetLineIconCel, iCel its index in the editor's icon cels), its character not drawn.
struct SCodeEditorGlyph
{
	char			cGlyph;
	ARGB32			sColour;
	ARGB32			sBackground;
	bool			bBackground;
	ETextAreaShape	eShape;
	int32			iThickness;
	bool			bArrow;
	int32			iCel;  //An icon's image's index (SetLineIconCel), -1 if it has none.

	void	Init(void);
};


typedef CArrayTemplate<SCodeEditorGlyph>	CArrayCodeEditorGlyphs;


#define CODE_EDITOR_REMOVED_THICKNESS	2
#define CODE_EDITOR_GLYPH_WIDTH			2	//The glyph column's characters: room for a breakpoint's circle as big as Visual Studio's.


//The gutter's columns a press can be in.
enum ECodeEditorGutterColumn
{
	CEGC_None,		//Not in the gutter.
	CEGC_Glyph,
	CEGC_Icon,		//One of the icon columns.
	CEGC_Annotation,	//A line's annotation, after the icon columns.
	CEGC_Mark,
	CEGC_Number,	//The line's number, or the change bar column on a line without a change bar.
	CEGC_ChangeBar,
	CEGC_Note,		//A line's note, after the change bar column.
};


//A press in the gutter, and the line it was next to.
class CCodeEditor;
typedef CComponentValueEvent<CCodeEditor, size>	CGutterClickEvent;


//A press on an icon column: the column (x) and the line it was next to (y).
typedef CComponentValueEvent<CCodeEditor, SInt32Vec2>	CGutterIconClickEvent;


//Source code to edit: a gutter of line numbers on the left of a text area (GetTextArea) of the code, and components
//shown under lines of the code (AddLineComponent), each in a gap the text area leaves below its line, as wide as the
//code and as high as the component wants.  A line component stays with its line as the code is edited and goes when
//its line is deleted.  The gutter is a text area too, in the code's font with the same gaps, so its numbers are on
//the code's rows; the code isn't word wrapped and its spans shouldn't change the font's size or the rows wouldn't
//match.  The gutter's first column has a mark for each line (SetLineMark), a space unless set; marks are by line
//number, so they don't move with the lines as the code is edited.  Change bars (AddChangeBar) colour the gutter's last
//column beside lines that changed, or draw a line between rows where lines were removed; they are by line number too.
//Change bands (AddChangeBand) colour the gutter's whole rows instead, with their numbers brighter so they can be read
//(SetBandNumberColour).  A change outline (AddChangeOutline) is a band with no colour: a dotted line above its rows
//and one below them, as a merge view outlines a change that has been resolved.
//Clicking a change bar (in the gutter's last column, on a changed line or either side of removed ones) calls the change
//bar click event with its line, as IntelliJ IDEA shows a change's old lines.  Clicking the mark column calls the gutter
//click event with the line it was next to.  Pressing a line's number selects the line with its line feed and dragging
//on, in the gutter or into the code, selects by whole lines; a shift (or control) press there extends the selection
//from its anchor to the whole line.  The gutter's columns are found by the character under the pointer.  An edit calls
//the change event.  The code editor is meant to be the content of a CScrollPane: it is as big as the gutter and code
//need, and the text area keeps its caret in view.  Scrolled sideways the gutter stays at the view's left, on its own
//background over the code, which goes under it; the caret is kept in view right of it.  Changing marks, glyphs, bars
//or line components lays the editor out again without drawing all of it (LayoutChanged): its text areas draw again
//only the rows that changed.
//
//With a glyph column (SetGlyphColumn) the gutter's first column, two characters wide, is a glyph for each line
//(SetLineGlyph), as Visual Studio's margin shows breakpoints and the current line, and the marks come after it.  A glyph
//can stand on a circle or a diamond, filled or outlined, as a breakpoint does, and can be an arrow instead of a
//character (SetLineArrow), as the current line is.  Glyphs are by line number too.
//Clicking the glyph column calls the glyph click event with the line, not the gutter click event.
//
//After the glyphs the gutter can have columns of icons (SetIconColumns): each a character for each line, in a colour
//and on a cell or a shape of another if wanted (SetLineIcon), a column for each kind of thing that marks lines, so a
//line can have one of each: a bookmark and an override mark, say.  A column is a character wide, or wider for a shape
//as big as a glyph's (SetIconColumnWidth); its character is in its first.  They are by line number, as glyphs are.
//Clicking one calls the icon click event with its column and line.
//
//The gutter can have a context menu of its own (SetGutterContextMenu), apart from the code's, for the line the right
//button was pressed on, as IntelliJ IDEA's has: whoever fills it asks which line that is (FindPointerLine), and which
//column (FindPointerColumn), as it opens.
//
//After the icon columns, before the marks, the gutter can have an annotation for each line (SetLineAnnotation), as
//IntelliJ IDEA's Annotate with Git Blame shows each line's date and author: left aligned in a column as wide as the
//longest and a space, in their own colour (SetAnnotationColour), each on a background of its own if wanted.  The
//column is there while any line has an annotation, empty or not (ClearAnnotations takes it away).  Clicking one calls
//the annotation click event with its line; resting the pointer on it shows its tip, if it has one, as a tool tip.
//Annotations are by line number, as marks are.
//
//A line can have a note after its number (SetLineNote), as IntelliJ IDEA's profiler shows each line's time: the notes
//are right aligned in a column as wide as the longest, in their own colour (SetNoteColour), after the change bar
//column.  With no notes there is no column.  Notes are by line number, as marks are.
class CCodeEditor : public CContainer
{
CONSTRUCTABLE(CCodeEditor);
DESTRUCTABLE(CCodeEditor);
protected:
	Ptr<CTextArea>					mpGutter;
	Ptr<CCanvas>					mpGutterBackground;
	Ptr<CClearCanvasDraw>			mpGutterDraw;
	Ptr<CTextArea>					mpTextArea;
	CArray<CComponent>				maLineComponents;
	CArrayCodeEditorGapIds			mauiGapIds;  //Of each line component's gap in the text area.  Ascending: a new gap's id is the largest.
	CArrayCodeEditorLines			mauiLines;  //Each line component's line, as of the last update.
	size							muiGutterLines;  //The lines the gutter was last numbered for.
	CArrayCodeEditorMarks			macMarks;  //By line; lines past its end, and '\0's, have none.
	bool							mbMarksChanged;  //Since the gutter was last numbered.
	CArrayCodeEditorChangeBars		masChangeBars;
	bool							mbChangeBarsChanged;  //Since they were last drawn on the gutter.
	bool							mbGlyphColumn;  //The gutter's first column is the glyphs'.
	CArrayCodeEditorGlyphs			masGlyphs;  //By line, as the marks are.
	CGutterClickEvent				mcGlyphClicked;
	size							muiIconColumns;  //After the glyphs' column, before the marks'.
	CArraySize						mauiIconWidths;  //Each icon column's characters: 1 unless SetIconColumnWidth.
	size							muiIconChars;  //All the icon columns' characters.
	CArrayCodeEditorGlyphs			masIcons;  //A line's are together: line times the columns, and the column.
	CArray<CImageCel>				maIconCelSources;  //The icons' images as given (SetLineIconCel), each once, kept while the editor is,
	CArray<CImageCel>				maIconCels;  //and each premultiplied, as the gutter's map draws them.
	CGutterIconClickEvent			mcIconClicked;
	size							muiClickedColumn;  //The gutter's column the last press looked at was in.
	ARGB32							msBandNumberColour;  //Line numbers on a change band.
	CGutterClickEvent				mcGutterClicked;
	CGutterClickEvent				mcChangeBarClicked;
	CComponentEvent<CCodeEditor>	mcChanged;
	CArrayChars						maszNotes;  //By line, as the marks are; "" for none.
	size							muiNoteWidth;  //The longest note, as the gutter was last numbered: 0 for no column.
	ARGB32							msNoteColour;
	CArrayChars						maszAnnotations;  //By line, as the marks are; empty for no column.
	CArrayChars						maszAnnotationTips;  //By line, as the annotations; "" for none.
	CArrayUint32					masAnnotationBackgrounds;  //By line, as the annotations; 0 for none.
	size							muiAnnotationWidth;  //The column's characters, a space after the longest, as the gutter was last numbered: 0 for none.
	ARGB32							msAnnotationColour;
	CGutterClickEvent				mcAnnotationClicked;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, const char* szText);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CTextArea>		GetTextArea(void) const;
	Ptr<CTextArea>		GetGutter(void) const;
	int32				GetGutterWidth(void);
	void				SetGutterContextMenu(Ptr<CMenuContainer> pMenu);
	bool				FindPointerLine(size* puiLine);
	ECodeEditorGutterColumn	FindPointerColumn(size* puiLine);

	bool				AddLineComponent(size uiLine, Ptr<CComponent> pComponent);
	bool				RemoveLineComponent(Ptr<CComponent> pComponent);
	void				RemoveAllLineComponents(void);
	size				NumLineComponents(void);
	Ptr<CComponent>		GetLineComponent(size uiIndex);
	size				GetLineOf(Ptr<CComponent> pComponent);
	Ptr<CComponent>		GetComponentOn(size uiLine);

	void					SetLineMark(size uiLine, char cMark);
	char					GetLineMark(size uiLine);
	void					ClearLineMarks(void);
	void					SetLineNote(size uiLine, const char* szNote);
	const char*				GetLineNote(size uiLine);
	void					ClearLineNotes(void);
	void					SetNoteColour(ARGB32 sColour);
	void					SetLineAnnotation(size uiLine, const char* szText, const char* szTip, ARGB32 sBackground);
	const char*				GetLineAnnotation(size uiLine);
	void					ClearAnnotations(void);
	bool					HasAnnotations(void) const;
	void					SetAnnotationColour(ARGB32 sColour);
	CGutterClickEvent*		GetAnnotationClickEvent(void);
	size					GetAnnotationColumn(void) const;
	bool					GetToolTip(CChars* pszDest) override;
	void					AddChangeBar(size uiStartLine, size uiEndLine, ARGB32 sColour);
	void					AddChangeBand(size uiStartLine, size uiEndLine, ARGB32 sColour);
	void					AddChangeOutline(size uiStartLine, size uiEndLine, ARGB32 sColour);
	void					ClearChangeBars(void);
	void					SetBandNumberColour(ARGB32 sColour);
	size					NumChangeBars(void) const;
	SCodeEditorChangeBar*	GetChangeBar(size uiIndex);
	void					SetGlyphColumn(bool bGlyphColumn);
	bool					HasGlyphColumn(void) const;
	void					SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour);
	void					SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground);
	void					SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground, ETextAreaShape eShape, int32 iThickness);
	void					SetLineArrow(size uiLine, ARGB32 sColour);
	SCodeEditorGlyph*		GetLineGlyph(size uiLine);
	void					ClearLineGlyphs(void);
	void					SetIconColumns(size uiColumns);
	size					NumIconColumns(void) const;
	void					SetIconColumnWidth(size uiColumn, size uiWidth);
	void					SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour);
	void					SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground);
	void					SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground, ETextAreaShape eShape);
	void					SetLineIconCel(size uiColumn, size uiLine, char cIcon, Ptr<CImageCel> pCel);
	SCodeEditorGlyph*		GetLineIcon(size uiColumn, size uiLine);
	void					ClearLineIcons(size uiColumn);
	CGutterIconClickEvent*	GetIconClickEvent(void);

	CGutterClickEvent*				GetGutterClickEvent(void);
	CGutterClickEvent*				GetChangeBarClickEvent(void);
	CGutterClickEvent*				GetGlyphClickEvent(void);
	CComponentEvent<CCodeEditor>*	GetChangeEvent(void);
	void							ClickAction(SComponentInputEvent* psEvent);
	void							GutterMenuAction(SComponentInputEvent* psEvent);
	void							StartDragSelectAction(SComponentInputEvent* psEvent);

	void				SetRequiredSize(void) override;
	void				Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	void				ScrollToShow(CInt32Rect* pcRect) override;
	void				PrepareArea(bool bDrawn, bool bClipped, CInt32Rect* pcClip, CInt32Rect* pcArea) override;

protected:
	void				BringGutterToFront(void);
	size				FindLineComponent(Ptr<CComponent> pComponent);
	size				FindGapId(uint32 uiId);
	void				RemoveLineComponentAt(size uiIndex);
	int32				GetGapHeight(Ptr<CComponent> pComponent);
	void				Update(void);
	void				CodeChanged(void);
	void				UpdateLineComponents(void);
	void				UpdateGutter(void);
	void				DrawChangeBars(size uiDigits);
	void				ChangeBarsChanged(void);
	void				DrawGlyphs(void);
	void				SetLineGlyph(size uiLine, char cGlyph, ARGB32 sColour, ARGB32 sBackground, bool bBackground, ETextAreaShape eShape, int32 iThickness, bool bArrow);
	void				SetLineIcon(size uiColumn, size uiLine, char cIcon, ARGB32 sColour, ARGB32 sBackground, bool bBackground, ETextAreaShape eShape, int32 iCel);
	size				GetMarkColumn(void) const;
	size				GetAnnotationWidth(void);
	void				DrawAnnotations(void);
	size				GetIconColumnStart(size uiColumn);
	size				FindIconColumn(size uiCharacter);
	bool				IsChangeBarAt(size uiLine);
	ECodeEditorGutterColumn	FindGutterColumn(int32 x, int32 y, size* puiLine);
	void				StartLineDrag(SComponentInputEvent* psEvent, bool bExtend);
	void				AddChangeBar(size uiStartLine, size uiEndLine, ARGB32 sColour, bool bBand, bool bOutline);
	size				CountDigits(size uiNumber);
	size				GetNoteWidth(void);
	void				DrawNotes(size uiDigits);
};


#endif // __CODE_EDITOR_H__


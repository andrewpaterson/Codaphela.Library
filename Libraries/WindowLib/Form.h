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
#ifndef __FORM_H__
#define __FORM_H__
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/Font.h"
#include "Button.h"
#include "ComponentEvent.h"
#include "GridContainer.h"
#include "Label.h"
#include "TextField.h"
#include "CheckBox.h"
#include "ComboBox.h"
#include "WindowTheme.h"


class CDialogWatcher;


//What every dialog, and every form, is drawn with, made once by its owner.
struct SDialogLook
{
	CWindowTheme*			pcTheme;  //The widgets' look and the labels' font.  Whoever fills the look in holds it.
	CFont*					pcDimFont;  //For a divider's title, and a form's dim lines.
	CDialogWatcher*			pcWatcher;  //Told as each dialog made with the look is shown and once it has closed (the HCP65 IDE's script), NULL for none.  Not held.

	void	Init(CWindowTheme* pcTheme, CFont* pcDimFont);
	void	Kill(void);
};


//A part a form put on one of its rows: which row, which pair on the row, and what it is.
enum EFormPart
{
	FP_Gap,  //The gap above the row (every row's but the first shown, and a divider's always).
	FP_Label,
	FP_Editor,
	FP_PairGap,  //The gap before a pair that isn't the row's first.
};


//Where a form's part is, kept beside it (CForm's maParts): the components themselves are in an array of objects.
struct SFormPart
{
	int32		iRow;
	int32		iPair;
	EFormPart	ePart;
};


//A form's row: whether it is shown, how many pairs it has, whether it is a divider (whose gap is the divider's), whether it is a
//section's title, and which section it is in.
struct SFormRow
{
	bool	bShown;
	bool	bDivider;
	bool	bSection;
	bool	bOpen;  //A section's title's: its rows are there.
	int32	iPairs;
	int32	iSection;  //The row of the title of the section it is in, -1 for none.
};


typedef CArrayTemplate<SFormPart>	CArrayFormParts;
typedef CArrayTemplate<SFormRow>	CArrayFormRows;


//A form of rows in IntelliJ IDEA's style, wherever it is put: a dialog's (CDialog's), a tab's, a settings page's, a
//window's.  Each row is a label and an editor: the label in the first column, as wide as its text and
//TM_DialogLabelGap (or the width SetLabelWidth gives every first label), the editor in the next, taking the rest.  A
//row may have more pairs beside its first: each after a gap of TM_DialogLabelGap, in the next three columns (the gap,
//the label, the editor), so each column of labels lines up down the form.  A pair with no label is the row's right
//part, as wide as it wants.  An editor that doesn't stretch keeps its width when a pair with a label follows it, so
//that pair follows it.  An editor with no label at all, on a row of one pair, goes across the form.  The rows
//are TM_DialogRowGap apart, or a gap the form is given (SetRowGap: a settings page's).
//
//A row is a record the form keeps, not a component: its parts are in the grid in their cells.  A row can be hidden,
//its parts and the gap above it taken out of the grid, so it takes no room, and shown again in its place.  The gap
//above a row is there only while a shown row is above it; hiding the row that has the focus leaves nothing focussed.
//
//A section (AddSection) is rows that fold away, as 3ds Max's rollouts do: its title is a button across the form, with a
//chevron pointing down while it is open.  The rows added after it are its, up to the next section or EndSection.  Closed,
//they take no room; a row hidden by HideRow stays so when its section is opened.
//
//RemoveAllRows empties the form for its rows to be made again, as a dialog laid out anew while it is shown does (then
//CDialog::Fit); the label width and row gap it was given stay.
//
//The gaps are empty: what the form is on shows through them, a dialog's colour or a window's panel.
//Design page: Docs/libraries/windowlib/components.md
class CForm : public CGridContainer
{
CONSTRUCTABLE(CForm);
DESTRUCTABLE(CForm);
protected:
	SDialogLook*		mpsLook;
	CArray<CComponent>	maParts;  //Everything the form put on its rows, shown or not.
	CArrayFormParts		masParts;  //Where each of maParts is, at the same index.
	CArrayFormRows		masRows;
	int32				miPairs;  //The most pairs a row has: the form's columns are 3 * miPairs - 1.
	int32				miLabelWidth;  //Every first label's width, -1 for as wide as its text and the gap.
	int32				miRowGap;  //Between rows, the theme's TM_DialogRowGap unless SetRowGap says otherwise.
	int32				miSection;  //The section rows are being added to, by its title's row, -1 for none.
	Ptr<CComponent>		mpFirstEditor;  //The first editor added that can take the focus.
	CComponentEvent<CForm>	mcSectionClicked;

public:
	void				Init(Ptr<CWindow> pWindow, SDialogLook* psLook);
	void				Class(void) override;
	void				Free(void) override;

	int32				AddRow(const char* szLabel, Ptr<CComponent> pEditor);
	void				AddPair(int32 iRow, const char* szLabel, Ptr<CComponent> pEditor);
	bool				RemovePair(int32 iRow, Ptr<CComponent> pEditor);
	Ptr<CTextField>		AddTextField(const char* szLabel, const char* szText);
	Ptr<CCheckBox>		AddCheckBox(const char* szLabel, bool bTicked);
	Ptr<CComboBox>		AddComboBox(const char* szLabel, const char** aszItems, size uiNumItems, int iSelected);
	void				AddDivider(const char* szTitle);
	int32				AddSection(const char* szTitle, bool bOpen);
	void				EndSection(void);
	void				SetSectionOpen(int32 iRow, bool bOpen);
	bool				IsSectionOpen(int32 iRow);
	Ptr<CButton>		GetSectionButton(int32 iRow);
	CComponentEvent<CForm>*	GetSectionEvent(void);  //A click on a title has opened or closed its section.
	Ptr<CLabel>			AddText(const char* szText, bool bDim);
	Ptr<CLabel>			CreateLabel(const char* szText, bool bDim);
	void				SetLabelWidth(int32 iWidth);
	void				SetRowGap(int32 iGap);

	void				RemoveAllRows(void);
	void				HideRow(int32 iRow);
	void				ShowRow(int32 iRow);
	bool				IsRowShown(int32 iRow);
	int32				NumRows(void);
	Ptr<CComponent>		GetFirstEditor(void);
	SDialogLook*		GetLook(void) const;

	void				SectionClicked(CButton* pcButton);

protected:
	int32				NewRow(bool bDivider);
	Ptr<CImageCel>		SectionIcon(bool bOpen);
	bool				IsRowThere(int32 iRow);
	void				AddPart(int32 iRow, int32 iPair, EFormPart ePart, Ptr<CComponent> pComponent);
	void				AddEditorPair(int32 iRow, int32 iPair, const char* szLabel, Ptr<CComponent> pEditor);
	Ptr<CComponent>		CreateGap(int32 iWidth, int32 iHeight);
	bool				HasLabel(int32 iRow, int32 iPair);
	bool				IsGapWanted(int32 iRow);
	void				PlaceAll(void);
	void				PlacePart(size uiPart);
};


#endif // __FORM_H__


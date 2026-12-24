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
#include "StandardLib/ClassDefines.h"
#include "Window.h"
#include "FillContainer.h"
#include "Canvas.h"
#include "ClearCanvasDraw.h"
#include "Form.h"


//////////////////////////////////////////////////////////////////////////
//
// No watcher: a program whose dialogs are watched sets pcWatcher after.
//
//////////////////////////////////////////////////////////////////////////
void SDialogLook::Init(CWindowTheme* pcTheme, CFont* pcDimFont)
{
	this->pcTheme = pcTheme;
	this->pcDimFont = pcDimFont;
	pcWatcher = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDialogLook::Kill(void)
{
	pcTheme = NULL;
	pcDimFont = NULL;
	pcWatcher = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A form with no rows, drawn with psLook, which must outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CForm::Init(Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	PreInit();

	CGridContainer::Init(pWindow);
	mpsLook = psLook;
	maParts.Init();
	masParts.Init();
	masRows.Init();
	miPairs = 1;
	miLabelWidth = -1;
	miRowGap = psLook->pcTheme->GetMetric(TM_DialogRowGap);
	miSection = -1;
	mpFirstEditor = NULL;
	mcSectionClicked.Init();
	SetAlignment(CSH_Stretch, CSV_Top);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CForm::Class(void)
{
	CGridContainer::Class();
	U_Pointer(mpsLook);
	M_Embedded(maParts);
	U_Unknown(CArrayFormParts, masParts);
	U_Unknown(CArrayFormRows, masRows);
	U_Int32(miPairs);
	U_Int32(miLabelWidth);
	U_Int32(miRowGap);
	U_Int32(miSection);
	M_Pointer(mpFirstEditor);
	U_Unknown(CComponentEvent<CForm>, mcSectionClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CForm::Free(void)
{
	mcSectionClicked.Kill();
	masRows.Kill();
	masParts.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A row of szLabel and pEditor, under the rows there are.  szLabel ""
// is a label of no text, so the editor is in the editors' column; NULL
// is no label, and the editor goes across the form while the row has
// only it.  Returns the row's number, for AddPair, HideRow and ShowRow.
//
//////////////////////////////////////////////////////////////////////////
int32 CForm::AddRow(const char* szLabel, Ptr<CComponent> pEditor)
{
	int32	iRow;

	iRow = NewRow(false);
	AddEditorPair(iRow, 0, szLabel, pEditor);
	return iRow;
}


//////////////////////////////////////////////////////////////////////////
//
// Another pair on row iRow, after its last: a gap of TM_DialogLabelGap,
// szLabel's label and pEditor.  With szLabel NULL, pEditor is the row's
// right part, in the label's column and the editor's, as wide as it
// wants.  It can be put on while the form is shown.
//
//////////////////////////////////////////////////////////////////////////
void CForm::AddPair(int32 iRow, const char* szLabel, Ptr<CComponent> pEditor)
{
	if ((iRow < 0) || (iRow >= NumRows()))
	{
		return;
	}
	AddEditorPair(iRow, masRows.Get(iRow)->iPairs, szLabel, pEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// The pair on row iRow whose editor is pEditor taken off it, with its
// label and the gap before it; the pairs after it move up one.  False if
// the row has no such pair, or it is the row's first.
//
//////////////////////////////////////////////////////////////////////////
bool CForm::RemovePair(int32 iRow, Ptr<CComponent> pEditor)
{
	size		i;
	int32		iPair;
	SFormPart*	psPart;
	SFormRow*	psRow;

	iPair = -1;
	for (i = 0; i < masParts.NumElements(); i++)
	{
		psPart = masParts.Get(i);
		if ((psPart->iRow == iRow) && (psPart->ePart == FP_Editor) && (maParts.Get(i) == pEditor))
		{
			iPair = psPart->iPair;
			break;
		}
	}
	if (iPair <= 0)
	{
		return false;
	}

	for (i = masParts.NumElements(); i > 0; i--)
	{
		psPart = masParts.Get(i - 1);
		if ((psPart->iRow == iRow) && (psPart->iPair == iPair))
		{
			RemoveComponent(maParts.Get(i - 1));
			maParts.RemoveAt(i - 1);
			masParts.RemoveAt(i - 1);
		}
		else if ((psPart->iRow == iRow) && (psPart->iPair > iPair))
		{
			psPart->iPair--;
		}
	}
	psRow = masRows.Get(iRow);
	psRow->iPairs--;

	miPairs = 1;
	for (i = 0; i < masRows.NumElements(); i++)
	{
		if (masRows.Get(i)->iPairs > miPairs)
		{
			miPairs = masRows.Get(i)->iPairs;
		}
	}
	PlaceAll();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A text field ten characters wide that stretches, its text selected so
// typing replaces it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextField> CForm::AddTextField(const char* szLabel, const char* szText)
{
	Ptr<CTextField>		pField;

	pField = OTMalloc<CTextField>(mpWindow, mpsLook->pcTheme, szText);
	pField->SetColumns(10);
	pField->SelectAll();
	pField->SetAlignment(CSH_Stretch, CSV_Center);
	AddRow(szLabel, pField);
	return pField;
}


//////////////////////////////////////////////////////////////////////////
//
// A check box is its own label, it sits in the editors' column.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCheckBox> CForm::AddCheckBox(const char* szLabel, bool bTicked)
{
	Ptr<CCheckBox>	pCheckBox;

	pCheckBox = OTMalloc<CCheckBox>(mpWindow, mpsLook->pcTheme, szLabel, bTicked);
	pCheckBox->SetAlignment(CSH_Left, CSV_Center);
	AddRow("", pCheckBox);
	return pCheckBox;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComboBox> CForm::AddComboBox(const char* szLabel, const char** aszItems, size uiNumItems, int iSelected)
{
	Ptr<CComboBox>	pCombo;
	size			i;

	pCombo = OTMalloc<CComboBox>(mpWindow, mpsLook->pcTheme);
	for (i = 0; i < uiNumItems; i++)
	{
		pCombo->AddItem(aszItems[i]);
	}
	pCombo->Select(iSelected);
	pCombo->SetAlignment(CSH_Stretch, CSV_Center);
	AddRow(szLabel, pCombo);
	return pCombo;
}


//////////////////////////////////////////////////////////////////////////
//
// A title in the dim font and a line across the rest of the form, after
// a gap of TM_DialogDividerGap and TM_DialogRowGap (the first row too).
//
//////////////////////////////////////////////////////////////////////////
void CForm::AddDivider(const char* szTitle)
{
	Ptr<CGridContainer>	pDivider;
	Ptr<CLabel>			pTitle;
	Ptr<CCanvas>		pLine;
	int32				iRow;

	pDivider = OTMalloc<CGridContainer>(mpWindow);
	pTitle = OTMalloc<CLabel>(mpWindow, mpsLook->pcDimFont, szTitle);
	pTitle->SetDesiredSize(pTitle->GetRequiredSize().x + 8, -1);
	pTitle->SetAlignment(CSH_Left, CSV_Center);
	pLine = OTMalloc<CCanvas>(mpWindow, OTMalloc<CClearCanvasDraw>(mpsLook->pcTheme->GetColour(TC_DialogDivider)));
	pLine->SetDesiredSize(-1, 1);
	pLine->SetAlignment(CSH_Stretch, CSV_Center);
	pDivider->AddComponent(pTitle, 0, 0);
	pDivider->AddComponent(pLine, 1, 0, 1, 1, 1, 0);
	pDivider->SetDesiredSize(-1, pTitle->GetRequiredSize().y);
	pDivider->SetAlignment(CSH_Stretch, CSV_Center);

	iRow = NewRow(true);
	AddEditorPair(iRow, 0, NULL, pDivider);
}


//////////////////////////////////////////////////////////////////////////
//
// A title across the form that is a button: the rows added after it are
// there only while it is open.  A section isn't in another.  Returns the
// title's row, for SetSectionOpen.
//
//////////////////////////////////////////////////////////////////////////
int32 CForm::AddSection(const char* szTitle, bool bOpen)
{
	Ptr<CButton>	pTitle;
	SFormRow*		psRow;
	int32			iRow;

	pTitle = OTMalloc<CButton>(mpWindow, mpsLook->pcTheme, SectionIcon(bOpen), szTitle);
	pTitle->SetAlignment(CSH_Stretch, CSV_Center);
	pTitle->GetClickEvent()->Add(this, &CForm::SectionClicked);
	miSection = -1;
	iRow = NewRow(false);
	psRow = masRows.Get(iRow);
	psRow->bSection = true;
	psRow->bOpen = bOpen;
	AddEditorPair(iRow, 0, NULL, pTitle);
	miSection = iRow;
	return iRow;
}


void CForm::EndSection(void) { miSection = -1; }  //The rows added next are in none.
Ptr<CImageCel> CForm::SectionIcon(bool bOpen) { return mpsLook->pcTheme->GetImage(bOpen ? TI_DownChevron : TI_Chevron); }
bool CForm::IsSectionOpen(int32 iRow) { return (iRow >= 0) && (iRow < NumRows()) && masRows.Get(iRow)->bSection && masRows.Get(iRow)->bOpen; }
CComponentEvent<CForm>* CForm::GetSectionEvent(void) { return &mcSectionClicked; }


//////////////////////////////////////////////////////////////////////////
//
// The section whose title is row iRow opened or closed.  It isn't a
// click: the section event isn't called.
//
//////////////////////////////////////////////////////////////////////////
void CForm::SetSectionOpen(int32 iRow, bool bOpen)
{
	if ((iRow < 0) || (iRow >= NumRows()) || !masRows.Get(iRow)->bSection || (masRows.Get(iRow)->bOpen == bOpen))
	{
		return;
	}
	masRows.Get(iRow)->bOpen = bOpen;
	GetSectionButton(iRow)->SetIcon(SectionIcon(bOpen));
	PlaceAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The title of a section, NULL if row iRow isn't one.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CForm::GetSectionButton(int32 iRow)
{
	CComponent*	pcTitle;
	size		i;

	for (i = 0; i < masParts.NumElements(); i++)
	{
		if ((masParts.Get(i)->iRow == iRow) && (masParts.Get(i)->ePart == FP_Editor) && masRows.Get(iRow)->bSection)
		{
			pcTitle = &maParts.Get(i);
			return static_cast<CButton*>(pcTitle);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CForm::SectionClicked(CButton* pcButton)
{
	size	i;
	int32	iRow;

	for (i = 0; i < maParts.NumElements(); i++)
	{
		if (&maParts.Get(i) == pcButton)
		{
			iRow = masParts.Get(i)->iRow;
			SetSectionOpen(iRow, !IsSectionOpen(iRow));
			mcSectionClicked.Call(this);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row that is a line of text, in the dialog's font or the dim one, in
// the editors' column (as a row whose label is "").  The label is given
// back, to change its text (an error line, say).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CForm::AddText(const char* szText, bool bDim)
{
	Ptr<CLabel>	pLabel;

	pLabel = CreateLabel(szText, bDim);
	AddRow("", pLabel);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// A label as the form's are, left aligned and centred down its cell, in
// the dialog's font or the dim one, for a caller to put somewhere itself.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CForm::CreateLabel(const char* szText, bool bDim)
{
	Ptr<CLabel>	pLabel;

	if (bDim)
	{
		pLabel = OTMalloc<CLabel>(mpWindow, mpsLook->pcDimFont, szText);
	}
	else
	{
		pLabel = OTMalloc<CLabel>(mpWindow, mpsLook->pcTheme->GetFont(), szText);
	}
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// Every first label of a row this wide, its gap included, rather than as
// wide as its text and TM_DialogLabelGap; -1 for that.  Before the rows
// are added.
//
//////////////////////////////////////////////////////////////////////////
void CForm::SetLabelWidth(int32 iWidth)
{
	miLabelWidth = iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows iGap apart rather than the theme's TM_DialogRowGap, as a
// settings page has them.  Before the rows are added.
//
//////////////////////////////////////////////////////////////////////////
void CForm::SetRowGap(int32 iGap)
{
	miRowGap = iGap;
}


//////////////////////////////////////////////////////////////////////////
//
// Every row, pair and divider taken out, shown or hidden, as if the form
// were new: the next row added is row 0.  Nothing in it keeps the focus
// (CComponent::LetGo).  SetLabelWidth's and SetRowGap's settings stay.
//
//////////////////////////////////////////////////////////////////////////
void CForm::RemoveAllRows(void)
{
	RemoveAllComponents();
	maParts.RemoveAll();
	masParts.Kill();
	masParts.Init();
	masRows.Kill();
	masRows.Init();
	miPairs = 1;
	miSection = -1;
	mpFirstEditor = NULL;
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// Row iRow's parts out of the grid, and the gap above it: it takes no
// room.  What has the focus in it loses it.
//
//////////////////////////////////////////////////////////////////////////
void CForm::HideRow(int32 iRow)
{
	if ((iRow < 0) || (iRow >= NumRows()) || !masRows.Get(iRow)->bShown)
	{
		return;
	}
	masRows.Get(iRow)->bShown = false;
	PlaceAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden row back in its place.
//
//////////////////////////////////////////////////////////////////////////
void CForm::ShowRow(int32 iRow)
{
	if ((iRow < 0) || (iRow >= NumRows()) || masRows.Get(iRow)->bShown)
	{
		return;
	}
	masRows.Get(iRow)->bShown = true;
	PlaceAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CForm::IsRowShown(int32 iRow)
{
	return (iRow >= 0) && (iRow < NumRows()) && masRows.Get(iRow)->bShown;
}


int32 CForm::NumRows(void) { return (int32)masRows.NumElements(); }
Ptr<CComponent> CForm::GetFirstEditor(void) { return mpFirstEditor; }  //The first editor added that can take the focus, NULL if none can.
SDialogLook* CForm::GetLook(void) const { return mpsLook; }


//////////////////////////////////////////////////////////////////////////
//
// A row's record, and the gap above it: the row gap, or for a divider
// TM_DialogDividerGap and the row gap.
//
//////////////////////////////////////////////////////////////////////////
int32 CForm::NewRow(bool bDivider)
{
	SFormRow*	psRow;
	int32		iRow;
	int32		iGap;

	iRow = NumRows();
	psRow = masRows.Add();
	psRow->bShown = true;
	psRow->bDivider = bDivider;
	psRow->bSection = false;
	psRow->bOpen = false;
	psRow->iPairs = 0;
	psRow->iSection = miSection;

	iGap = miRowGap;
	if (bDivider)
	{
		iGap += mpsLook->pcTheme->GetMetric(TM_DialogDividerGap);
	}
	AddPart(iRow, 0, FP_Gap, CreateGap(1, iGap));
	return iRow;
}


//////////////////////////////////////////////////////////////////////////
//
// A part kept for row iRow's pair iPair, not yet in the grid (see
// PlaceAll).
//
//////////////////////////////////////////////////////////////////////////
void CForm::AddPart(int32 iRow, int32 iPair, EFormPart ePart, Ptr<CComponent> pComponent)
{
	SFormPart*	psPart;

	maParts.Add(pComponent);
	psPart = masParts.Add();
	psPart->iRow = iRow;
	psPart->iPair = iPair;
	psPart->ePart = ePart;
}


//////////////////////////////////////////////////////////////////////////
//
// Pair iPair of row iRow, which has iPair pairs: the gap before it if it
// isn't the first, its label unless szLabel is NULL, and pEditor.
//
//////////////////////////////////////////////////////////////////////////
void CForm::AddEditorPair(int32 iRow, int32 iPair, const char* szLabel, Ptr<CComponent> pEditor)
{
	Ptr<CLabel>		pLabel;
	SFormRow*		psRow;

	if (iPair > 0)
	{
		AddPart(iRow, iPair, FP_PairGap, CreateGap(mpsLook->pcTheme->GetMetric(TM_DialogLabelGap), 1));
	}
	if (szLabel)
	{
		pLabel = CreateLabel(szLabel, false);
		if ((iPair == 0) && (miLabelWidth > 0))
		{
			pLabel->SetDesiredSize(miLabelWidth, -1);
		}
		else
		{
			pLabel->SetDesiredSize(pLabel->GetRequiredSize().x + mpsLook->pcTheme->GetMetric(TM_DialogLabelGap), -1);
		}
		AddPart(iRow, iPair, FP_Label, pLabel);
	}
	AddPart(iRow, iPair, FP_Editor, pEditor);

	if (mpFirstEditor.IsNull() && pEditor->CanGetFocus())
	{
		mpFirstEditor = pEditor;
	}

	psRow = masRows.Get(iRow);
	psRow->iPairs = iPair + 1;
	if (psRow->iPairs > miPairs)
	{
		miPairs = psRow->iPairs;
	}
	PlaceAll();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty part of a size: what is behind the form shows through it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CForm::CreateGap(int32 iWidth, int32 iHeight)
{
	Ptr<CFillContainer>	pGap;

	pGap = OTMalloc<CFillContainer>(mpWindow);
	pGap->SetDesiredSize(iWidth, iHeight);
	return pGap;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether row iRow's pair iPair has a label ("" is one).
//
//////////////////////////////////////////////////////////////////////////
bool CForm::HasLabel(int32 iRow, int32 iPair)
{
	size		i;
	SFormPart*	psPart;

	for (i = 0; i < masParts.NumElements(); i++)
	{
		psPart = masParts.Get(i);
		if ((psPart->iRow == iRow) && (psPart->iPair == iPair) && (psPart->ePart == FP_Label))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a row takes room: it is shown, and its section is open if it is
// in one.  A hidden title's rows go with it.
//
//////////////////////////////////////////////////////////////////////////
bool CForm::IsRowThere(int32 iRow)
{
	SFormRow*	psRow;
	SFormRow*	psSection;

	psRow = masRows.Get(iRow);
	if (!psRow->bShown || (psRow->iSection == -1))
	{
		return psRow->bShown;
	}
	psSection = masRows.Get(psRow->iSection);
	return psSection->bShown && psSection->bOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// The gap above a shown row is there if a shown row is above it; a
// divider's always is.
//
//////////////////////////////////////////////////////////////////////////
bool CForm::IsGapWanted(int32 iRow)
{
	int32	i;

	if (!IsRowThere(iRow))
	{
		return false;
	}
	if (masRows.Get(iRow)->bDivider)
	{
		return true;
	}
	for (i = 0; i < iRow; i++)
	{
		if (IsRowThere(i))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every part in its cell, or out of the grid if its row is hidden.  A
// part already in the grid only has its cell changed, so what has the
// focus keeps it.
//
//////////////////////////////////////////////////////////////////////////
void CForm::PlaceAll(void)
{
	size	i;

	for (i = 0; i < maParts.NumElements(); i++)
	{
		PlacePart(i);
	}
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// Row r's gap is in grid row 2r and its pairs in 2r + 1.  Pair k's gap
// is column 3k - 1, its label 3k and its editor 3k + 1; a right part
// takes 3k and 3k + 1; the first editor of a row of one pair with no
// label takes every column.  An editor takes a share of the spare width
// unless it is a right part, or it doesn't stretch and a pair with a
// label follows it.
//
//////////////////////////////////////////////////////////////////////////
void CForm::PlacePart(size uiPart)
{
	SFormPart*		psPart;
	SFormRow*		psRow;
	Ptr<CComponent>	pComponent;
	bool			bWanted;
	bool			bStretches;
	int32			iColumn;
	int32			iSpan;
	int32			iWeight;
	int32			iGridRow;
	size			i;

	psPart = masParts.Get(uiPart);
	psRow = masRows.Get(psPart->iRow);
	pComponent = maParts.Get(uiPart);
	bWanted = IsRowThere(psPart->iRow) && ((psPart->ePart != FP_Gap) || IsGapWanted(psPart->iRow));

	for (i = 0; i < maChildren.NumElements(); i++)
	{
		if (maChildren.Get(i) == pComponent)
		{
			break;
		}
	}
	if (!bWanted)
	{
		if (i < maChildren.NumElements())
		{
			RemoveComponent(pComponent);
		}
		return;
	}

	iGridRow = psPart->iRow * 2 + 1;
	iColumn = psPart->iPair * 3;
	iSpan = 1;
	iWeight = 0;
	if (psPart->ePart == FP_Gap)
	{
		iGridRow--;
		iColumn = 0;
	}
	else if (psPart->ePart == FP_PairGap)
	{
		iColumn--;
	}
	else if (psPart->ePart == FP_Editor)
	{
		//An editor that doesn't stretch (as a grid has it: aligned to stretch, or no desired width) takes no spare width
		//when a pair with a label follows it: that pair follows it.  Before a right part it keeps its share.
		bStretches = (pComponent->GetHorizontalAlignment() == CSH_Stretch) || (pComponent->GetDesiredSize().x < 0);
		iWeight = (!bStretches && (psPart->iPair < psRow->iPairs - 1) && HasLabel(psPart->iRow, psPart->iPair + 1)) ? 0 : 1;
		if (HasLabel(psPart->iRow, psPart->iPair))
		{
			iColumn++;
		}
		else if (psPart->iPair > 0)
		{
			iSpan = 2;
			iWeight = 0;
		}
		else if (psRow->iPairs == 1)
		{
			iSpan = miPairs * 3 - 1;
		}
		else
		{
			iSpan = 2;
		}
	}

	if (i < maChildren.NumElements())
	{
		GetCell(i)->Init(iColumn, iGridRow, iSpan, 1, iWeight, 0);
	}
	else
	{
		AddComponent(pComponent, iColumn, iGridRow, iSpan, 1, iWeight, 0);
	}
}


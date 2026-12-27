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
#include "StandardLib/Objects.h"
#include "ClearCanvasDraw.h"
#include "FillContainer.h"
#include "Label.h"
#include "Dialog.h"
#include "RoundedBoxCanvasDraw.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialogTick::Init(void)
{
	PreInit();
	CWindowTick::Init();
	msTicker.Clear();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialogTick::Class(void)
{
	CWindowTick::Class();
	U_Unknown(SMemberCall, msTicker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialogTick::Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	if (msTicker.IsSet())
	{
		msTicker.Call(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialogTick::ClearTicker(void)
{
	msTicker.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's window shares the owner's native window factory and
// colour format.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle)
{
	Ptr<CFillContainer>		pFill;
	SInsets					sInsets;
	CColourFormatHelper		cFormat;

	PreInit();

	mpsLook = psLook;
	mpOwner = pOwner;
	msApprover.Clear();
	mszClicked.Init();
	mpExtra = NULL;
	mbOK = true;
	mbCancel = true;

	OTMallocHeld<CDialogTick>(mpTick);
	pOwner->GetColourFormat(&cFormat);
	OTMallocHeld<CWindow>(mpDialog, szTitle, pOwner->GetFactory(), mpTick, OTMalloc<CClearCanvasDraw>(psLook->pcTheme->GetColour(TC_DialogBackground)), &cFormat);
	mpDialog->SetRedrawLike(pOwner);

	pFill = OTMalloc<CFillContainer>(mpDialog);
	sInsets.Init(mpsLook->pcTheme->GetMetric(TM_DialogInset), mpsLook->pcTheme->GetMetric(TM_DialogInset));
	pFill->SetInsets(&sInsets);
	mpDialog->SetContainer(pFill);

	//The form at the top and the buttons at the bottom.
	OTMallocHeld<CGridContainer>(mpLayout, mpDialog);
	mpLayout->SetAlignment(CSH_Stretch, CSV_Stretch);
	pFill->AddComponent(mpLayout);

	OTMallocHeld<CForm>(mpForm, mpDialog, psLook);
	mpForm->SetAlignment(CSH_Stretch, CSV_Top);
	mpLayout->AddComponent(mpForm, 0, 0, 1, 1, 1, 1);

	OTMallocHeld<CButton>(mpOK, mpDialog, psLook->pcTheme, "OK");
	OTMallocHeld<CButton>(mpCancel, mpDialog, psLook->pcTheme, "Cancel");
	SizeButton(mpOK);
	SizeButton(mpCancel);
	mpOK->GetClickEvent()->Add(this, &CDialog::OKClicked);
	mpCancel->GetClickEvent()->Add(this, &CDialog::CloseClicked);
	mpDialog->SetDefaultButton(mpOK);
	mpDialog->SetCancelButton(mpCancel);

	OTMallocHeld<CButtonBar>(mpButtons, mpDialog);
	mpButtons->SetInsets(0, 0, 0, 0);
	mpButtons->SetAlignment(CSH_Stretch, CSV_Bottom);
	ArrangeButtons();
	mpLayout->AddComponent(mpButtons, 0, 1, 1, 1, 1, 0);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpsLook);
	M_Pointer(mpOwner);
	M_Pointer(mpDialog);
	M_Pointer(mpTick);
	M_Pointer(mpLayout);
	M_Pointer(mpForm);
	M_Pointer(mpBody);
	M_Pointer(mpButtons);
	M_Pointer(mpOK);
	M_Pointer(mpCancel);
	M_Pointer(mpExtra);
	M_Pointer(mpFirstEditor);
	U_Unknown(SMemberCall, msApprover);
	U_String(mszClicked);
	U_Bool(mbOK);
	U_Bool(mbCancel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Free(void)
{
	//The dialog takes itself off its buttons, if they're still here.  The window, its widgets and the tick are freed
	//with the dialog's pointers.
	RemoveFromButton(mpOK);
	RemoveFromButton(mpCancel);
	RemoveFromButton(mpExtra);
	mszClicked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialog::RemoveFromButton(Ptr<CButton> pButton)
{
	if (pButton.IsNotNull())
	{
		pButton->GetClickEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextField> CDialog::AddTextField(const char* szLabel, const char* szText)
{
	return mpForm->AddTextField(szLabel, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// An empty text field in the dialog's look, ten columns wide but
// stretching, centred in its row's height: for a body the dialog's owner
// lays out itself (a list's editors), not one of the form's rows.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextField> CDialog::CreateField(void)
{
	Ptr<CTextField>	pField;

	pField = OTMalloc<CTextField>(GetWindow(), GetLook()->pcTheme, "");
	pField->SetColumns(10);
	pField->SetAlignment(CSH_Stretch, CSV_Center);
	return pField;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty table in the dialog's look, for a body its owner lays out:
// the caller adds its columns.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTable> CDialog::CreateTable(void)
{
	return OTMalloc<CTable>(GetWindow(), GetLook()->pcTheme);
}


//////////////////////////////////////////////////////////////////////////
//
// An empty list in the dialog's look, for a body its owner lays out
// (CreateListPane).  Its selected and hovered rows' boxes are as wide as
// the list less iInset pixels on the left and right.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CListContainer> CDialog::CreateList(int32 iInset)
{
	Ptr<CListContainer>	pList;
	Ptr<CWindowTheme>	pTheme;
	SInsets				sInsets;

	pTheme = GetLook()->pcTheme;
	sInsets.Init(iInset, 0);
	pList = OTMalloc<CListContainer>(GetWindow(), pTheme);
	pList->SetHighlightDraws(OTMalloc<CRoundedBoxCanvasDraw>(pTheme->GetColour(TC_ListSelected), 4, &sInsets), OTMalloc<CRoundedBoxCanvasDraw>(pTheme->GetColour(TC_ListHover), 4, &sInsets));
	pList->SetAlignment(CSH_Stretch, CSV_Top);
	return pList;
}


//////////////////////////////////////////////////////////////////////////
//
// pList scrolled, filling its cell, wanting iWidth by iHeight pixels (-1 for
// as much as its content does).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScrollPane> CDialog::CreateListPane(Ptr<CListContainer> pList, int32 iWidth, int32 iHeight)
{
	Ptr<CScrollPane>	pPane;

	pPane = OTMalloc<CScrollPane>(GetWindow(), GetLook()->pcTheme);
	pPane->SetContent(pList);
	pPane->SetAlignment(CSH_Stretch, CSV_Stretch);
	pPane->SetDesiredSize(iWidth, iHeight);
	return pPane;
}


//////////////////////////////////////////////////////////////////////////
//
// A button in the dialog's look, kept at the left of its cell and centred
// in its height: for a row of buttons in a body (CreateButtonRow), not
// the dialog's own OK and Cancel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CDialog::CreateButton(const char* szCaption)
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(GetWindow(), GetLook()->pcTheme, szCaption);
	pButton->SetAlignment(CSH_Left, CSV_Center);
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
// pButton added to pRow at *piColumn, after a gap of iGap pixels if a
// button is before it, and *piColumn moved past it.  Nothing for NULL.
//
//////////////////////////////////////////////////////////////////////////
static void AddButtonToRow(Ptr<CGridContainer> pRow, Ptr<CButton> pButton, int32 iGap, int32* piColumn)
{
	if (pButton.IsNull())
	{
		return;
	}
	if (*piColumn > 0)
	{
		pRow->AddGap(*piColumn, 0, iGap, 1);
		(*piColumn)++;
	}
	pRow->AddComponent(pButton, *piColumn, 0);
	(*piColumn)++;
}


//////////////////////////////////////////////////////////////////////////
//
// A row of two to four buttons under a list or a table (an Add and a
// Remove): pButton1 first, iGap pixels between each, the row stretched
// across its cell and the buttons kept on its left.  pButton3 and
// pButton4 may be NULL.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CDialog::CreateButtonRow(int32 iGap, Ptr<CButton> pButton1, Ptr<CButton> pButton2, Ptr<CButton> pButton3, Ptr<CButton> pButton4)
{
	Ptr<CGridContainer>	pRow;
	int32				iColumn;

	pRow = OTMalloc<CGridContainer>(GetWindow(), CSH_Stretch, CSV_Top);
	iColumn = 0;
	AddButtonToRow(pRow, pButton1, iGap, &iColumn);
	AddButtonToRow(pRow, pButton2, iGap, &iColumn);
	AddButtonToRow(pRow, pButton3, iGap, &iColumn);
	AddButtonToRow(pRow, pButton4, iGap, &iColumn);
	pRow->AddComponent(OTMalloc<CFillContainer>(GetWindow()), iColumn, 0, 1, 1, 1, 0);  //Keeps the buttons on the left.
	return pRow;
}


//////////////////////////////////////////////////////////////////////////
//
// pContent over a row of buttons (CreateButtonRow), iGap pixels between
// them: pContent takes the height the row doesn't, and both the width.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CDialog::CreateAboveButtons(Ptr<CComponent> pContent, Ptr<CGridContainer> pButtons, int32 iGap)
{
	Ptr<CGridContainer>	pGrid;

	pGrid = OTMalloc<CGridContainer>(GetWindow(), CSH_Stretch, CSV_Stretch);
	pGrid->AddComponent(pContent, 0, 0, 1, 1, 1, 1);
	pGrid->AddGap(0, 1, 1, iGap);
	//noinspection RepeatedExpression: a grid cell's place (row 2, across), not a computation the other grids share.
	pGrid->AddComponent(pButtons, 0, 2, 1, 1, 1, 0);
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// pTop kept at the top of the space it's given, a fill taking the height
// under it: a form beside a list.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CDialog::CreateAtTop(Ptr<CComponent> pTop)
{
	Ptr<CGridContainer>	pGrid;

	pGrid = OTMalloc<CGridContainer>(GetWindow());
	pGrid->AddComponent(pTop, 0, 0, 1, 1, 1, 0);
	pGrid->AddComponent(OTMalloc<CFillContainer>(GetWindow()), 0, 1, 1, 1, 1, 1);
	return pGrid;
}


//////////////////////////////////////////////////////////////////////////
//
// A check box is its own label, it sits in the editor's column.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCheckBox> CDialog::AddCheckBox(const char* szLabel, bool bTicked)
{
	return mpForm->AddCheckBox(szLabel, bTicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComboBox> CDialog::AddComboBox(const char* szLabel, const char** aszItems, size iNumItems, int iSelected)
{
	return mpForm->AddComboBox(szLabel, aszItems, iNumItems, iSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// An editor made by the caller, on a row with its label.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::AddEditor(const char* szLabel, Ptr<CComponent> pEditor)
{
	mpForm->AddRow(szLabel, pEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// A title and a line across the rest of the form.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::AddDivider(const char* szTitle)
{
	mpForm->AddDivider(szTitle);
}


//////////////////////////////////////////////////////////////////////////
//
// Another button before OK, like Save Defaults or Don't Save.  It closes
// the dialog too, as its caption.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::AddExtraButton(const char* szCaption)
{
	RemoveFromButton(mpExtra);
	OTMallocHeld<CButton>(mpExtra, mpDialog, mpsLook->pcTheme, szCaption);
	mpExtra->GetClickEvent()->Add(this, &CDialog::CloseClicked);
	SizeButton(mpExtra);
	ArrangeButtons();
}


//////////////////////////////////////////////////////////////////////////
//
// A button that can't be used as the dialog is now is disabled: enter
// doesn't click OK while it is.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetOKEnabled(bool bEnabled) { mpOK->SetEnabled(bEnabled); }
void CDialog::SetExtraEnabled(bool bEnabled) { mpExtra->SetEnabled(bEnabled); }
bool CDialog::IsOKEnabled(void) { return mpOK->IsEnabled(); }
bool CDialog::IsExtraEnabled(void) { return mpExtra.IsNotNull() && mpExtra->IsEnabled(); }


//////////////////////////////////////////////////////////////////////////
//
// The body fills the dialog above the buttons, in place of the rows.  The
// first editor has focus when the dialog opens.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetBody(Ptr<CComponent> pBody, Ptr<CComponent> pFirstEditor)
{
	mpLayout->RemoveComponent(mpBody.IsNotNull() ? mpBody : Ptr<CComponent>(mpForm));
	pBody->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpLayout->AddComponent(pBody, 0, 0, 1, 1, 1, 1);
	mpBody = pBody;
	mpFirstEditor = pFirstEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// What has the keys when the dialog opens: for a row whose editor is
// several components (a field and a button beside it), which of them.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetFirstEditor(Ptr<CComponent> pFirstEditor)
{
	mpFirstEditor = pFirstEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// OK's caption, like Open or Refactor.  It still closes the dialog as OK.
// With NULL there's no OK button and enter clicks nothing: the dialog is
// closed as OK by what it waits for (Close), or not at all.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetOKCaption(const char* szCaption)
{
	if (szCaption == NULL)
	{
		mpDialog->SetDefaultButton(NULL);
		mbOK = false;
	}
	else
	{
		mpOK->SetCaption(szCaption);
		SizeButton(mpOK);
		mpDialog->SetDefaultButton(mpOK);
		mbOK = true;
	}
	ArrangeButtons();
}


//////////////////////////////////////////////////////////////////////////
//
// Cancel's caption, or with NULL no Cancel button: then escape clicks OK,
// as in a dialog that only tells something.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetCancelCaption(const char* szCaption)
{
	if (szCaption == NULL)
	{
		mpDialog->SetCancelButton(mpOK);
		mbCancel = false;
	}
	else
	{
		mpCancel->SetCaption(szCaption);
		SizeButton(mpCancel);
		mpDialog->SetCancelButton(mpCancel);
		mbCancel = true;
	}
	ArrangeButtons();
}


//////////////////////////////////////////////////////////////////////////
//
// The buttons along the bottom, on the right: the extra button, OK, then
// Cancel, those of them that are shown.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::ArrangeButtons(void)
{
	mpButtons->RemoveAllComponents();
	if (mpExtra.IsNotNull())
	{
		mpButtons->AddComponent(mpExtra);
	}
	if (mbOK)
	{
		mpButtons->AddComponent(mpOK);
	}
	if (mbCancel)
	{
		mpButtons->AddComponent(mpCancel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As wide as a dialog's buttons are, or wider if its caption needs it.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SizeButton(Ptr<CButton> pButton)
{
	int32	iWidth;

	pButton->SetDesiredSize(-1, -1);
	iWidth = pButton->GetDesiredSize().x;
	pButton->SetDesiredSize((iWidth > mpsLook->pcTheme->GetMetric(TM_DialogButtonWidth)) ? iWidth : mpsLook->pcTheme->GetMetric(TM_DialogButtonWidth), -1);
}


//////////////////////////////////////////////////////////////////////////
//
// The buttons aren't shown, the body has all the dialog, as IntelliJ's
// Go to popups.  Enter still clicks OK and escape Cancel.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::RemoveButtons(void)
{
	Ptr<CComponent>	pParent;

	pParent = mpButtons->GetParent();
	if (pParent.IsNotNull())
	{
		pParent->RemoveComponent(mpButtons);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog can be resized, no smaller than iMinimumWidth by
// iMinimumHeight.  A dialog can't be resized unless this is called.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::SetResizable(int32 iMinimumWidth, int32 iMinimumHeight)
{
	mpDialog->SetMinimumWindowSize(iMinimumWidth, iMinimumHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// OK always closes the dialog again.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::ClearApprover(void)
{
	msApprover.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDialog::ClearTicker(void)
{
	if (mpTick.IsNotNull())
	{
		mpTick->ClearTicker();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the dialog as wide as its rows (or body) or its buttons need, but
// no narrower than mpsLook->pcTheme->GetMetric(TM_DialogMinWidth), and as tall as they are.  Returns
// true if OK closed it.
//
//////////////////////////////////////////////////////////////////////////
bool CDialog::Show(void)
{
	SInt32Vec2	sSize;

	sSize = GetFittingSize();
	return Show(sSize.x, sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The size Show() shows the dialog at: as wide as its rows (or body) or
// its buttons, whichever is wider, and no narrower than the theme's
// minimum; as tall as they are.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CDialog::GetFittingSize(void)
{
	SInt32Vec2	sSize;
	SInt32Vec2	sForm;
	int32		iWidth;
	int32		iInset;

	iInset = mpsLook->pcTheme->GetMetric(TM_DialogInset);
	mpButtons->SetRequiredSize();
	sForm = GetFormSize();
	iWidth = (sForm.x > mpButtons->GetRequiredSize().x) ? sForm.x : mpButtons->GetRequiredSize().x;
	iWidth += iInset * 2;
	sSize.x = (iWidth > mpsLook->pcTheme->GetMetric(TM_DialogMinWidth)) ? iWidth : mpsLook->pcTheme->GetMetric(TM_DialogMinWidth);
	sSize.y = iInset + sForm.y + mpsLook->pcTheme->GetMetric(TM_DialogButtonGap) + mpOK->GetDesiredSize().y + iInset;
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// A shown dialog whose rows (or body) changed size is made the size Show()
// would show it at now, centred where it was (CWindow::ResizeDialog).
// Nothing happens before it is shown: Show works the size out then.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Fit(void)
{
	SInt32Vec2	sSize;

	if (!mpDialog->IsShown())
	{
		return;
	}
	sSize = GetFittingSize();
	mpDialog->ResizeDialog(sSize.x, sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// As Fit, kept iWidth wide, as Show(iWidth) shows it: for a dialog shown
// wider than its rows need.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Fit(int32 iWidth)
{
	if (!mpDialog->IsShown())
	{
		return;
	}
	mpDialog->ResizeDialog(iWidth, GetFittingSize().y);
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the dialog iWidth wide and as tall as its rows and buttons.
// Returns true if OK closed it.
//
//////////////////////////////////////////////////////////////////////////
bool CDialog::Show(int32 iWidth)
{
	return Show(iWidth, mpsLook->pcTheme->GetMetric(TM_DialogInset) + GetFormSize().y + mpsLook->pcTheme->GetMetric(TM_DialogButtonGap) + mpOK->GetDesiredSize().y + mpsLook->pcTheme->GetMetric(TM_DialogInset));
}


//////////////////////////////////////////////////////////////////////////
//
// What the form needs: its rows', or its body's.  The body fills the
// form's one weighted cell, so the form alone would say it needs nothing
// (see CGridContainer), and a message dialog would be cut off.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CDialog::GetFormSize(void)
{
	SInt32Vec2	sSize;
	SInt32Vec2	sBody;

	if (mpBody.IsNotNull())
	{
		//What the body asks for, or what it measures, whichever is more.
		sSize = mpBody->GetDesiredSize();
		sBody = CContainer::GetMeasuredSize(mpBody);
		sSize.x = (sBody.x > sSize.x) ? sBody.x : ((sSize.x > 0) ? sSize.x : 0);
		sSize.y = (sBody.y > sSize.y) ? sBody.y : ((sSize.y > 0) ? sSize.y : 0);
		return sSize;
	}
	mpForm->SetRequiredSize();
	return mpForm->GetRequiredSize();
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the dialog at the size given.  Returns true if OK closed it.
//
//////////////////////////////////////////////////////////////////////////
bool CDialog::Show(int32 iWidth, int32 iHeight)
{
	mpDialog->SetWindowSize(iWidth, iHeight);

	//Like IntelliJ's the first editor has focus, a text field with its text selected so typing replaces it.
	if (mpFirstEditor.IsNotNull())
	{
		mpDialog->GetFocus()->SetFocus(mpFirstEditor);
	}
	else if (mpBody.IsNull() && mpForm->GetFirstEditor().IsNotNull())
	{
		mpDialog->GetFocus()->SetFocus(mpForm->GetFirstEditor());
	}

	mszClicked.Kill();
	mszClicked.Init();
	if (mpsLook->pcWatcher != NULL)
	{
		mpsLook->pcWatcher->WatchDialog(Ptr<CDialog>(this));
	}
	mpDialog->ShowModal(mpOwner);
	if (mpsLook->pcWatcher != NULL)
	{
		mpsLook->pcWatcher->StopWatchingDialog();
	}
	return mszClicked.Equals("OK");
}


//////////////////////////////////////////////////////////////////////////
//
// OK closes the dialog as "OK", whatever its caption, unless the approver
// stops it.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::OKClicked(void)
{
	if (!msApprover.IsSet() || msApprover.Ask())
	{
		Close("OK");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cancel and the extra button close the dialog as their captions.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::CloseClicked(CButton* pcButton)
{
	Close(pcButton->GetCaption());
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the dialog as if the button captioned szClicked had been
// clicked, as a double click on a list's row closes it with OK.
//
//////////////////////////////////////////////////////////////////////////
void CDialog::Close(const char* szClicked)
{
	mszClicked.Kill();
	mszClicked.Init(szClicked);
	mpDialog->Stop();
}


//////////////////////////////////////////////////////////////////////////
//
// The caption of the button that closed the dialog, empty if it was
// closed by the window manager.
//
//////////////////////////////////////////////////////////////////////////
const char* CDialog::GetClicked(void) const
{
	return mszClicked.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWindow> CDialog::GetWindow(void) const { return mpDialog; }
void CDialog::SetOwner(Ptr<CWindow> pOwner) { mpOwner = pOwner; }  //The window it is next shown over: a dialog asked for from more than one window is shown over the one that asks.
SDialogLook* CDialog::GetLook(void) const { return mpsLook; }
Ptr<CForm> CDialog::GetForm(void) const { return mpForm; }  //Its rows, for a line of text (CForm::AddText) or a second pair on a row (CForm::AddPair).


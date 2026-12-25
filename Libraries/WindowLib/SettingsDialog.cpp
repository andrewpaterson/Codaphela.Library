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
#include "Label.h"
#include "RoundedBoxCanvasDraw.h"
#include "SettingsDialog.h"


#define SETTINGS_DIALOG_WIDTH		860
#define SETTINGS_DIALOG_HEIGHT		620
#define SETTINGS_DIALOG_LIST_WIDTH	160
#define SETTINGS_DIALOG_GAP			12


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSettingsPage::Init(void)
{
	PreInit();
	PostInit();
}


void CSettingsPage::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Class();
}
void CSettingsPage::Free(void) {}
const char* CSettingsPage::GetTitle(void) const { return ""; }
Ptr<CComponent> CSettingsPage::GetBody(void) const { return NULL; }
Ptr<CComponent> CSettingsPage::GetFirstEditor(void) const { return NULL; }
void CSettingsPage::Keep(void) {}


//////////////////////////////////////////////////////////////////////////
//
// pForm, the page's field for its body, made a form in psLook with its
// rows SETTINGS_PAGE_ROW_GAP apart: held by the page from the start.
//
//////////////////////////////////////////////////////////////////////////
void CSettingsPage::CreateForm(Ptr<CForm>& pForm, Ptr<CWindow> pWindow, SDialogLook* psLook)
{
	OTMallocHeld<CForm>(pForm, pWindow, psLook);
	pForm->SetRowGap(SETTINGS_PAGE_ROW_GAP);
}


//////////////////////////////////////////////////////////////////////////
//
// A button in a row of them, with a gap in the column after it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CSettingsPage::CreateButton(Ptr<CDialog> pDialog, Ptr<CGridContainer> pButtons, int32 iColumn, const char* szCaption)
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(pDialog->GetWindow(), pDialog->GetLook()->pcTheme, szCaption);
	pButton->SetAlignment(CSH_Left, CSV_Center);
	pButtons->AddComponent(pButton, iColumn, 0);
	pButtons->AddGap(iColumn + 1, 0, SETTINGS_PAGE_BUTTON_GAP, 1);
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSettingsDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook)
{
	PreInit();
	maPages.Init();
	OTMallocHeld<CDialog>(mpDialog, pOwner, psLook, "Settings");
	mpDialog->SetResizable(SETTINGS_DIALOG_WIDTH / 2, SETTINGS_DIALOG_HEIGHT / 2);
	CreateBody();
	mpPageList->GetSelectionEvent()->Add(this, &CSettingsDialog::PageSelected);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSettingsDialog::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpDialog);
	M_Pointer(mpPageList);
	M_Pointer(mpPageHolder);
	M_Embedded(maPages);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running so the
// dialog takes itself off the widgets still here.
//
//////////////////////////////////////////////////////////////////////////
void CSettingsDialog::Free(void)
{
	if (mpPageList.IsNotNull())
	{
		mpPageList->GetSelectionEvent()->Remove(this);
	}
}
Ptr<CDialog> CSettingsDialog::GetDialog(void) const { return mpDialog; }


//////////////////////////////////////////////////////////////////////////
//
// The pages' list on the left, what the selected one shows on the right.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CSettingsDialog::CreateBody(void)
{
	Ptr<CWindow>		pWindow;
	SDialogLook*		psLook;
	Ptr<CGridContainer>	pBody;
	SInsets				sInsets;

	pWindow = mpDialog->GetWindow();
	psLook = mpDialog->GetLook();

	sInsets.Init(0, 0);
	OTMallocHeld<CListContainer>(mpPageList, pWindow, psLook->pcTheme);
	mpPageList->SetHighlightDraws(OTMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListSelected), 4, &sInsets), OTMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListHover), 4, &sInsets));
	mpPageList->SetAlignment(CSH_Stretch, CSV_Top);
	mpPageList->SetDesiredSize(SETTINGS_DIALOG_LIST_WIDTH, -1);

	OTMallocHeld<CGridContainer>(mpPageHolder, pWindow);
	mpPageHolder->SetAlignment(CSH_Stretch, CSV_Stretch);

	pBody = OTMalloc<CGridContainer>(pWindow);
	pBody->AddComponent(mpPageList, 0, 0, 1, 1, 0, 1);
	pBody->AddGap(1, 0, SETTINGS_DIALOG_GAP, 1);
	pBody->AddComponent(mpPageHolder, 2, 0, 1, 1, 1, 1);
	return pBody;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSettingsDialog::AddPage(Ptr<CSettingsPage> pPage)
{
	Ptr<CLabel>	pLabel;

	maPages.Add(pPage);
	pLabel = OTMalloc<CLabel>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme->GetFont(), pPage->GetTitle());
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	mpPageList->AddItem(pLabel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSettingsDialog::PageSelected(void)
{
	Ptr<CSettingsPage>		pPage;
	int32					iSelected;

	iSelected = mpPageList->GetSelected();
	if ((iSelected < 0) || ((size)iSelected >= maPages.NumElements()))
	{
		return;
	}
	pPage = maPages.Get((size)iSelected);
	mpPageHolder->RemoveAllComponents();
	mpPageHolder->AddComponent(pPage->GetBody(), 0, 0, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The page uiPage is shown, the first if there is no such page.  True,
// once every page has kept what it was given, if OK closed it.
//
//////////////////////////////////////////////////////////////////////////
bool CSettingsDialog::Show(size uiPage)
{
	bool	bResult;
	size	i;

	if (uiPage >= maPages.NumElements())
	{
		uiPage = 0;
	}
	mpDialog->SetBody(mpPageHolder->GetParent(), maPages.Get(uiPage)->GetFirstEditor());
	mpPageList->Select((int32)uiPage);
	bResult = mpDialog->Show(SETTINGS_DIALOG_WIDTH, SETTINGS_DIALOG_HEIGHT);
	if (bResult)
	{
		for (i = 0; i < maPages.NumElements(); i++)
		{
			maPages.Get(i)->Keep();
		}
	}
	return bResult;
}


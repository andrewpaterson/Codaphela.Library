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
#ifndef __SETTINGS_DIALOG_H__
#define __SETTINGS_DIALOG_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "Dialog.h"
#include "GridContainer.h"
#include "ListContainer.h"


#define SETTINGS_PAGE_ROW_GAP	4	//Pixels between the rows of a settings page's form (CForm::SetRowGap).
#define SETTINGS_PAGE_BUTTON_GAP	6	//Pixels after each of a page's row of buttons (CSettingsPage::CreateButton).


//A page of an application's Settings dialog (CSettingsDialog): what it's called in the list on the left, what it shows, and what it does when OK closes the
//dialog.  It works on copies until then, so Cancel changes nothing.
class CSettingsPage : public CObject
{
CONSTRUCTABLE(CSettingsPage);
DESTRUCTABLE(CSettingsPage);
public:
	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	virtual const char*		GetTitle(void) const;
	virtual Ptr<CComponent>	GetBody(void) const;
	virtual Ptr<CComponent>	GetFirstEditor(void) const;
	virtual void			Keep(void);

protected:
	void					CreateForm(Ptr<CForm>& pForm, Ptr<CWindow> pWindow, SDialogLook* psLook);
	Ptr<CButton>			CreateButton(Ptr<CDialog> pDialog, Ptr<CGridContainer> pButtons, int32 iColumn, const char* szCaption);
};


//An application's Settings (File, Settings), as IntelliJ IDEA's: its pages on the left and the one selected on the right.
class CSettingsDialog : public CObject
{
CONSTRUCTABLE(CSettingsDialog);
DESTRUCTABLE(CSettingsDialog);
protected:
	Ptr<CDialog>				mpDialog;
	Ptr<CListContainer>			mpPageList;
	Ptr<CGridContainer>			mpPageHolder;
	CArray<CSettingsPage>		maPages;

public:
	void			Init(Ptr<CWindow> pOwner, SDialogLook* psLook);
	void			Class(void) override;
	void			Free(void) override;

	void			AddPage(Ptr<CSettingsPage> pPage);
	bool			Show(size uiPage = 0);
	Ptr<CDialog>	GetDialog(void) const;

protected:
	Ptr<CComponent>	CreateBody(void);
	void			PageSelected(void);
};


#endif // __SETTINGS_DIALOG_H__


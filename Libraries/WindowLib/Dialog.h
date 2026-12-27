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
#ifndef __DIALOG_H__
#define __DIALOG_H__
#include "StandardLib/MemberCall.h"
#include "SupportLib/Font.h"
#include "Window.h"
#include "WindowTick.h"
#include "GridContainer.h"
#include "ButtonBar.h"
#include "Button.h"
#include "TextField.h"
#include "CheckBox.h"
#include "ComboBox.h"
#include "WindowTheme.h"
#include "Form.h"
#include "Table.h"


//Ticks a dialog, calling its ticker if it has one: a member function called each tick, outside of the dialog's input,
//to follow work the dialog waits for.  It posts what shows another dialog over it (CWindow::Post), as any tick does.
class CDialogTick : public CWindowTick
{
CONSTRUCTABLE(CDialogTick);
DESTRUCTABLE(CDialogTick);
protected:
	SMemberCall		msTicker;  //Not set if there is none.

public:
	void	Init(void);
	void	Class(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
	template<class M, class O>
	void	SetTicker(O* pcObject, void(M::*fTick)(void));
	void	ClearTicker(void);
};


//A form in its own window, shown modally over its owner's window, in IntelliJ IDEA's style: a label and an editor on
//each row, dividers with a title between groups of rows, and the buttons along the bottom on the right.  OK is the
//default button, enter clicks it; escape clicks Cancel.
//
//The rows are a CForm, which the Add functions add to; GetForm gives it for what they don't do (a line of text, a second
//pair on a row).  A dialog that isn't a form of rows sets a body instead, which takes the form's place above the
//buttons, and is shown at a size of its own.
//
//OK can have another caption, like a file chooser's Open, and an approver, but it still closes the dialog as OK.
//Cancel can have another caption or none, and an extra button can go before OK; they close the dialog as their
//captions.  A dialog can be without OK too, where only what it waits for can finish it (Close as "OK"), as a progress
//dialog's work does.
//
//A dialog is an object: make it with OTMalloc and keep it in the root, or in an object that is, while it's shown.  It
//holds its window.
//Design page: Docs/libraries/windowlib/components.md
class CDialog : public CObject
{
CONSTRUCTABLE(CDialog);
DESTRUCTABLE(CDialog);
protected:
	SDialogLook*			mpsLook;
	Ptr<CWindow>			mpOwner;
	Ptr<CWindow>			mpDialog;
	Ptr<CDialogTick>		mpTick;
	Ptr<CGridContainer>		mpLayout;  //The form (or the body) at the top and the buttons at the bottom.
	Ptr<CForm>				mpForm;  //The dialog's rows.
	Ptr<CComponent>			mpBody;  //In the form's place (SetBody), NULL for a form of rows.
	Ptr<CButtonBar>			mpButtons;
	Ptr<CButton>			mpOK;
	Ptr<CButton>			mpCancel;
	Ptr<CButton>			mpExtra;  //Like Save Defaults, NULL if there isn't one.
	bool					mbOK;  //OK is shown (SetOKCaption).
	bool					mbCancel;  //Cancel is shown (SetCancelCaption).
	Ptr<CComponent>			mpFirstEditor;  //Has focus when the dialog opens, NULL for the form's first editor.
	SMemberCall				msApprover;  //Asked whether OK may close the dialog, not set if OK always closes it.
	CChars					mszClicked;

public:
	void				Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CTextField>		AddTextField(const char* szLabel, const char* szText);
	Ptr<CTextField>		CreateField(void);
	Ptr<CTable>			CreateTable(void);
	Ptr<CListContainer>	CreateList(int32 iInset = 0);
	Ptr<CScrollPane>	CreateListPane(Ptr<CListContainer> pList, int32 iWidth, int32 iHeight);
	Ptr<CButton>		CreateButton(const char* szCaption);
	Ptr<CGridContainer>	CreateButtonRow(int32 iGap, Ptr<CButton> pButton1, Ptr<CButton> pButton2, Ptr<CButton> pButton3 = NULL, Ptr<CButton> pButton4 = NULL);
	Ptr<CGridContainer>	CreateAboveButtons(Ptr<CComponent> pContent, Ptr<CGridContainer> pButtons, int32 iGap);
	Ptr<CGridContainer>	CreateAtTop(Ptr<CComponent> pTop);
	Ptr<CCheckBox>		AddCheckBox(const char* szLabel, bool bTicked);
	Ptr<CComboBox>		AddComboBox(const char* szLabel, const char** aszItems, size iNumItems, int iSelected);
	void				AddEditor(const char* szLabel, Ptr<CComponent> pEditor);
	void				AddDivider(const char* szTitle);
	void				AddExtraButton(const char* szCaption);
	void				SetOKEnabled(bool bEnabled);
	void				SetExtraEnabled(bool bEnabled);
	bool				IsOKEnabled(void);
	bool				IsExtraEnabled(void);
	void				SetBody(Ptr<CComponent> pBody, Ptr<CComponent> pFirstEditor);
	void				SetFirstEditor(Ptr<CComponent> pFirstEditor);
	void				SetOKCaption(const char* szCaption);
	void				SetCancelCaption(const char* szCaption);
	void				RemoveButtons(void);
	void				SetResizable(int32 iMinimumWidth, int32 iMinimumHeight);
	template<class M, class O>
	void				SetApprover(O* pcObject, bool(M::*fApprove)(void));
	void				ClearApprover(void);
	template<class M, class O>
	void				SetTicker(O* pcObject, void(M::*fTick)(void));
	void				ClearTicker(void);

	bool				Show(void);
	bool				Show(int32 iWidth);
	bool				Show(int32 iWidth, int32 iHeight);
	SInt32Vec2			GetFormSize(void);
	void				Fit(void);
	void				Fit(int32 iWidth);
	void				Close(const char* szClicked);
	const char*			GetClicked(void) const;
	Ptr<CWindow>		GetWindow(void) const;
	void				SetOwner(Ptr<CWindow> pOwner);
	SDialogLook*		GetLook(void) const;
	Ptr<CForm>			GetForm(void) const;

	SInt32Vec2			GetFittingSize(void);
	void				OKClicked(void);
	void				CloseClicked(CButton* pcButton);

protected:
	void				RemoveFromButton(Ptr<CButton> pButton);
	void				ArrangeButtons(void);
	void				SizeButton(Ptr<CButton> pButton);
};


//What watches dialogs for an application's scripted checks (the HCP65 IDE's CIDEScript), the look's (SDialogLook):
//CDialog::Show tells it of a dialog just before it is shown and once it has closed, a dialog shown over another
//between the other's two calls.
class CDialogWatcher
{
public:
	virtual void	WatchDialog(Ptr<CDialog> pDialog) = 0;
	virtual void	StopWatchingDialog(void) = 0;
};


//////////////////////////////////////////////////////////////////////////
//
// fTick is called each tick.  The object isn't held; it calls ClearTicker
// before it goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CDialogTick::SetTicker(O* pcObject, void(M::*fTick)(void))
{
	msTicker.Init(pcObject, fTick);
}


//////////////////////////////////////////////////////////////////////////
//
// OK, or enter, only closes the dialog if fApprove answers true, as a file
// chooser opens the folder typed in it instead.  The object isn't held;
// it calls ClearApprover before it goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CDialog::SetApprover(O* pcObject, bool(M::*fApprove)(void))
{
	msApprover.Init(pcObject, fApprove);
}


//////////////////////////////////////////////////////////////////////////
//
// fTick is called each tick while the dialog is shown, outside its input
// (see CDialogTick).  The object isn't held; it calls ClearTicker before
// it goes.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CDialog::SetTicker(O* pcObject, void(M::*fTick)(void))
{
	mpTick->SetTicker(pcObject, fTick);
}


#endif // __DIALOG_H__


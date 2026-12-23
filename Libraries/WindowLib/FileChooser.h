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
#ifndef __FILE_CHOOSER_H__
#define __FILE_CHOOSER_H__
#include "BaseLib/ArrayChars.h"
#include "ListContainer.h"
#include "ScrollPane.h"
#include "Label.h"
#include "Dialog.h"
#include "MessageDialog.h"
#include "Toolbar.h"
#include "CommandSet.h"


//A Files of Type choice.
struct SFileChooserType
{
	const char*		szDescription;
	const char*		szExtension;  //Without the dot, NULL for every file.
};


//A load and save dialog, Swing's JFileChooser as its Metal look lays it out: Look In (Save In when saving)
//with the folders from the root down to the one shown, then a toolbar of the theme's icons with tool tips, as IntelliJ's
//Select Path dialog has them: Back, Up One Level, Home and Desktop (where there
//are such folders: not on the 65); New Folder and Delete; Refresh and Show Hidden Files and
//Folders, a toggle that stays highlighted while they're shown.  Along the top;
//the folder's folders then its files under it; and File Name and Files of Type along the bottom.  Open (or Save)
//and Cancel are the buttons.
//
//Look In has every drive, and the folders down to the one shown under its drive; a drive that can't be opened leaves
//it where it was.
//
//Back shows the folder shown before, however it was left, and again the one before that, back to the first; a folder
//that has gone since is passed over.  Up One Level goes to the folder this one is in, whether it was shown or not.
//
//The toolbar's buttons are commands' (mpCommands), so those a narrow chooser (the HCP65's) has no room for are in the
//toolbar's more menu.
//
//Selecting a file puts its name in File Name.  A double click on a folder (or enter) opens it; on a file it chooses
//it.  Backspace, the keymap's Backspace command, goes up a folder as Up One Level does, whatever has focus, the list or
//a button, but in File Name it deletes as ever; the Delete command deletes what's selected in the list the same way.
//Deleting asks first, on the next tick, and a folder goes with everything in it.  Open chooses what File Name names, relative to the folder shown unless it's a whole path, but if that's a
//folder it opens it instead, as JFileChooser does.  A file that doesn't exist can't be opened.
//
//Saving with a type that has an extension, a name without it has it added.  The types are the caller's and must last
//as long as the chooser; the first is chosen to start with.
//
//A chooser can choose a folder instead (SetChoosesFolder): its button is Choose, which chooses the folder selected in
//the list, or with none selected the folder shown, or the folder File Name names.  A double click still opens a
//folder, to look in it.
class CFileChooser : public CObject
{
CONSTRUCTABLE(CFileChooser);
DESTRUCTABLE(CFileChooser);
protected:
	Ptr<CDialog>				mpDialog;
	Ptr<CDialog>				mpNewFolderDialog;  //While New Folder's dialog is shown.
	Ptr<CMessageDialog>			mpReplaceDialog;  //While the question whether to replace a file is shown.
	Ptr<CComboBox>				mpLookIn;
	Ptr<CMessageDialog>			mpDeleteDialog;  //While the question whether to delete is shown.
	Ptr<CCommandSet>			mpCommands;  //What the toolbar's buttons run.
	Ptr<CToolbar>				mpToolbar;
	Ptr<CButton>				mpBack;
	Ptr<CButton>				mpUp;
	Ptr<CButton>				mpHome;
	Ptr<CButton>				mpDesktop;
	Ptr<CButton>				mpNewFolder;
	Ptr<CButton>				mpDelete;
	Ptr<CButton>				mpRefresh;
	Ptr<CButton>				mpShowHidden;
	Ptr<CScrollPane>			mpScrollPane;
	Ptr<CListContainer>			mpList;
	Ptr<CTextField>				mpFileName;
	Ptr<CComboBox>				mpFileType;
	Ptr<CImageCel>				mpFolderIcon;
	Ptr<CImageCel>				mpFileIcon;
	CChars						mszDirectory;  //The folder shown, a whole path.
	CArrayChars					maszBack;  //The folders shown before it, the first shown first: Back's.
	CArrayChars					maszLookIn;  //Each of Look In's folders, the root first.
	CArrayChars					maszRows;  //Each row's whole path.
	int32						miNumFolders;  //The rows before the files.
	CChars						mszChosen;
	bool						mbSave;
	bool						mbShowHidden;  //Hidden files and folders are listed.
	bool						mbChoosesFolder;  //A folder is chosen, not a file (SetChoosesFolder).
	SFileChooserType*			masTypes;
	size						muiNumTypes;

public:
	void			Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, bool bSave, const char* szFilename, SFileChooserType* asTypes, size uiNumTypes, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon);
	void			Class(void) override;
	void			Free(void) override;

	void			SetChoosesFolder(void);
	bool			IsChoosingFolder(void) const;
	bool			Show(void);
	const char*		GetChosen(void) const;

	bool			Approve(void);
	void			SelectionChanged(void);
	void			ItemActivated(void);
	void			LookInChosen(void);
	void			FileTypeChosen(void);
	void			GoBack(void);
	bool			CanGoBack(void);
	void			GoUp(void);
	bool			CanGoUp(void);
	void			GoHome(void);
	void			GoDesktop(void);
	void			NewFolderClicked(void);
	void			DeleteClicked(void);
	void			Refresh(void);
	void			ShowHiddenClicked(void);
	bool			IsShowingHidden(void);
	bool			DeleteSelected(void);

protected:
	int32			GetMetric(EThemeMetric eMetric);
	Ptr<CComponent>	CreateBody(void);
	Ptr<CLabel>		CreateLabel(const char* szText, int32 iWidth);
	Ptr<CButton>	AddButton(const char* szName, const char* szCaption, EThemeImage eIcon, void(CFileChooser::*fRun)(void));
	void			CreateToolbar(void);
	void			SizeToolbar(int32 iLabelWidth);
	char*			GetSelectedPath(void);
	bool			Open(const char* szDirectory, const char* szSelect);
	bool			ShowDirectory(const char* szDirectory, const char* szSelect);
	void			FillLookIn(void);
	void			FillList(const char* szSelect);
	void			AddRow(const char* szPath, bool bFolder);
	bool			IsShownFile(const char* szPath);
	const char*		GetTypeExtension(void);
	void			NewFolder(void);
	void			AskReplace(void);
	void			AskDelete(void);
};


void	NormaliseDirectory(CChars* pszDirectory);


#endif // __FILE_CHOOSER_H__


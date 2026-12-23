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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "RoundedBoxCanvasDraw.h"
#include "IconComponent.h"
#include "FileChooser.h"




//////////////////////////////////////////////////////////////////////////
//
// A whole path without a trailing separator, unless it's a root.  A drive
// alone ("D:") is its root.
//
//////////////////////////////////////////////////////////////////////////
void NormaliseDirectory(CChars* pszDirectory)
{
	CFileUtil	cFileUtil;

	if (pszDirectory->EndsWith(':'))
	{
		pszDirectory->Append(FILE_SEPARATOR);
	}
	cFileUtil.FullPath(pszDirectory);
	if (pszDirectory->FindFromEnd(FILE_SEPARATOR[0]) == ARRAY_ELEMENT_NOT_FOUND)
	{
		pszDirectory->Append(FILE_SEPARATOR);
	}
	else if ((pszDirectory->Occurrences(FILE_SEPARATOR[0]) > 1) && pszDirectory->EndsWith(FILE_SEPARATOR[0]))
	{
		pszDirectory->RemoveEnd(pszDirectory->Length() - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Starts in the folder of szFilename with the file selected and its name
// in File Name, or in the current folder if that folder doesn't exist.
// asTypes are Files of Type's choices.  The icons are shown beside the
// folders and files.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, const char* szTitle, bool bSave, const char* szFilename, SFileChooserType* asTypes, size uiNumTypes, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon)
{
	CFileUtil		cFileUtil;
	Ptr<CComponent>	pBody;
	CChars			szPath;
	CChars			szName;
	CChars			szDirectory;
	size			i;

	PreInit();

	mbSave = bSave;
	mbShowHidden = false;
	mbChoosesFolder = false;
	masTypes = asTypes;
	muiNumTypes = uiNumTypes;
	mpFolderIcon = pFolderIcon;
	mpFileIcon = pFileIcon;
	mszDirectory.Init();
	maszBack.Init();
	maszLookIn.Init();
	maszRows.Init();
	miNumFolders = 0;
	mszChosen.Init();

	OTMallocHeld<CDialog>(mpDialog, pOwner, psLook, szTitle);
	mpDialog->SetOKCaption(bSave ? "Save" : "Open");
	mpDialog->SetResizable(GetMetric(TM_FileChooserMinWidth), GetMetric(TM_FileChooserMinHeight));
	mpDialog->SetApprover(this, &CFileChooser::Approve);
	pBody = CreateBody();
	mpDialog->SetBody(pBody, mpFileName);

	for (i = 0; i < muiNumTypes; i++)
	{
		mpFileType->AddItem(masTypes[i].szDescription);
	}
	mpFileType->Select(0);
	mpFileType->GetSelectionEvent()->Add(this, &CFileChooser::FileTypeChosen);
	mpLookIn->GetSelectionEvent()->Add(this, &CFileChooser::LookInChosen);
	mpList->GetSelectionEvent()->Add(this, &CFileChooser::SelectionChanged);
	mpList->GetActivationEvent()->Add(this, &CFileChooser::ItemActivated);

	szPath.Init(szFilename);
	if (!szPath.Empty())
	{
		cFileUtil.FullPath(&szPath);
	}
	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szPath.Text(), &szName, &szDirectory);
	if (szDirectory.Empty() || !Open(szDirectory.Text(), szPath.Text()))
	{
		szDirectory.Kill();
		szDirectory.Init();
		cFileUtil.CurrentDirectory(&szDirectory);
		Open(szDirectory.Text(), NULL);
	}
	mpFileName->SetText(szName.Text());
	mpFileName->SelectAll();
	szDirectory.Kill();
	szName.Kill();
	szPath.Kill();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpDialog);
	M_Pointer(mpNewFolderDialog);
	M_Pointer(mpReplaceDialog);
	M_Pointer(mpDeleteDialog);
	M_Pointer(mpLookIn);
	M_Pointer(mpCommands);
	M_Pointer(mpToolbar);
	M_Pointer(mpBack);
	M_Pointer(mpUp);
	M_Pointer(mpHome);
	M_Pointer(mpDesktop);
	M_Pointer(mpNewFolder);
	M_Pointer(mpDelete);
	M_Pointer(mpRefresh);
	M_Pointer(mpShowHidden);
	M_Pointer(mpScrollPane);
	M_Pointer(mpList);
	M_Pointer(mpFileName);
	M_Pointer(mpFileType);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	U_String(mszDirectory);
	U_Unknown(CArrayChars, maszBack);
	U_Unknown(CArrayChars, maszLookIn);
	U_Unknown(CArrayChars, maszRows);
	U_Int32(miNumFolders);
	U_String(mszChosen);
	U_Bool(mbSave);
	U_Bool(mbChoosesFolder);
	U_Bool(mbShowHidden);
	U_Pointer(masTypes);
	U_Data(size, muiNumTypes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::Free(void)
{
	//An object's memory is freed without its destructor running so the chooser takes itself off the widgets still
	//here.  The dialog and widgets are freed with the chooser's pointers.
	if (mpDialog.IsNotNull())
	{
		mpDialog->ClearApprover();
		mpDialog->GetWindow()->CancelPosted(this);
	}
	if (mpFileType.IsNotNull())
	{
		mpFileType->GetSelectionEvent()->Remove(this);
	}
	if (mpLookIn.IsNotNull())
	{
		mpLookIn->GetSelectionEvent()->Remove(this);
	}
	if (mpList.IsNotNull())
	{
		mpList->GetSelectionEvent()->Remove(this);
		mpList->GetActivationEvent()->Remove(this);
	}

	mszChosen.Kill();
	maszRows.Kill();
	maszLookIn.Kill();
	maszBack.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Look In and its buttons along the top, the folder's contents under
// them, then File Name and Files of Type, their labels lined up.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CFileChooser::CreateBody(void)
{
	Ptr<CWindow>		pWindow;
	SDialogLook*		psLook;
	Ptr<CGridContainer>	pBody;
	Ptr<CGridContainer>	pTop;
	Ptr<CLabel>			pLabel;
	SInsets				sInsets;
	int32				iLabelWidth;
	int					iRow;

	pWindow = mpDialog->GetWindow();
	psLook = mpDialog->GetLook();
	pBody = OTMalloc<CGridContainer>(pWindow);

	//Backspace goes up, and Delete deletes, from whatever has focus, the list or a button, unless it's File Name, which
	//takes them to delete its characters.
	pBody->AddInputAction(CIC_Backspace, this, &CFileChooser::GoUp);
	pBody->AddInputAction(CIC_Delete, this, &CFileChooser::DeleteClicked);

	//Every label is as wide as the widest.
	pLabel = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), "Files of Type:");
	iLabelWidth = pLabel->GetRequiredSize().x + GetMetric(TM_DialogLabelGap);

	//Look In and its buttons are a row of their own, so the buttons don't widen the labels' column.
	iRow = 0;
	pTop = OTMalloc<CGridContainer>(pWindow);
	pTop->SetAlignment(CSH_Stretch, CSV_Top);
	pTop->AddComponent(CreateLabel(mbSave ? "Save In:" : "Look In:", iLabelWidth), 0, 0);
	OTMallocHeld<CComboBox>(mpLookIn, pWindow, psLook->pcTheme);
	mpLookIn->SetAlignment(CSH_Stretch, CSV_Center);
	pTop->AddComponent(mpLookIn, 1, 0, 1, 1, 1, 0);
	CreateToolbar();
	SizeToolbar(iLabelWidth);
	pTop->AddComponent(mpToolbar, 2, 0);
	//A grid in a grid is the size it's given, not the size its parts need.
	pTop->SetDesiredSize(-1, (mpLookIn->GetDesiredSize().y > mpToolbar->GetDesiredSize().y) ? mpLookIn->GetDesiredSize().y : mpToolbar->GetDesiredSize().y);
	pBody->AddComponent(pTop, 0, iRow, 3, 1, 1, 0);
	iRow++;

	pBody->AddGap(0, iRow, GetMetric(TM_FileChooserGap), GetMetric(TM_FileChooserGap));
	iRow++;

	sInsets.Init(4, 0);
	OTMallocHeld<CListContainer>(mpList, pWindow, psLook->pcTheme);
	mpList->SetHighlightDraws(OTMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListSelected), 4, &sInsets), OTMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListHover), 4, &sInsets));
	mpList->SetAlignment(CSH_Stretch, CSV_Top);
	mpList->SetDoubleClickActivates(true);
	OTMallocHeld<CScrollPane>(mpScrollPane, pWindow, psLook->pcTheme);
	mpScrollPane->SetContent(mpList);
	mpScrollPane->SetAlignment(CSH_Stretch, CSV_Stretch);
	pBody->AddComponent(mpScrollPane, 0, iRow, 3, 1, 1, 1);
	iRow++;

	pBody->AddGap(0, iRow, GetMetric(TM_FileChooserGap), GetMetric(TM_FileChooserGap));
	iRow++;

	pBody->AddComponent(CreateLabel("File Name:", iLabelWidth), 0, iRow);
	OTMallocHeld<CTextField>(mpFileName, pWindow, psLook->pcTheme, "");
	mpFileName->SetColumns(10);
	mpFileName->SetAlignment(CSH_Stretch, CSV_Center);
	pBody->AddComponent(mpFileName, 1, iRow, 2, 1, 1, 0);
	iRow++;

	pBody->AddGap(0, iRow, GetMetric(TM_FileChooserGap), GetMetric(TM_FileChooserGap) / 2);
	iRow++;

	pBody->AddComponent(CreateLabel("Files of Type:", iLabelWidth), 0, iRow);
	OTMallocHeld<CComboBox>(mpFileType, pWindow, psLook->pcTheme);
	mpFileType->SetAlignment(CSH_Stretch, CSV_Center);
	pBody->AddComponent(mpFileType, 1, iRow, 2, 1, 1, 0);
	return pBody;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CFileChooser::CreateLabel(const char* szText, int32 iWidth)
{
	Ptr<CLabel>		pLabel;

	pLabel = OTMalloc<CLabel>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme->GetFont(), szText);
	pLabel->SetDesiredSize(iWidth, -1);
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// A flat button on the toolbar with the theme's icon, that runs fRun; its
// caption is its tool tip, and its item's in the more menu.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CFileChooser::AddButton(const char* szName, const char* szCaption, EThemeImage eIcon, void(CFileChooser::*fRun)(void))
{
	Ptr<CCommand>	pCommand;

	pCommand = mpCommands->Add(szName, szCaption, "", mpDialog->GetLook()->pcTheme->GetImage(eIcon), this, fRun);
	return mpToolbar->AddCommand(pCommand);
}


//////////////////////////////////////////////////////////////////////////
//
// The buttons after Look In, in IntelliJ's groups.  Home and Desktop are
// left out where there is no such folder (CFileUtil's HomeDirectory and
// DesktopDirectory), as on the 65: they would do nothing.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::CreateToolbar(void)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;

	OTMallocHeld<CCommandSet>(mpCommands);
	OTMallocHeld<CToolbar>(mpToolbar, mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme, false);
	mpBack = AddButton("FileChooser.Back", "Back", TI_Back, &CFileChooser::GoBack);
	mpBack->GetCommand()->SetEnabledCheck(this, &CFileChooser::CanGoBack);
	mpUp = AddButton("FileChooser.Up", "Up One Level", TI_ParentFolder, &CFileChooser::GoUp);
	mpUp->GetCommand()->SetEnabledCheck(this, &CFileChooser::CanGoUp);
	szFolder.Init();
	if (cFileUtil.HomeDirectory(&szFolder))
	{
		mpHome = AddButton("FileChooser.Home", "Home", TI_Home, &CFileChooser::GoHome);
	}
	szFolder.Clear();
	if (cFileUtil.DesktopDirectory(&szFolder))
	{
		mpDesktop = AddButton("FileChooser.Desktop", "Desktop", TI_Desktop, &CFileChooser::GoDesktop);
	}
	szFolder.Kill();
	mpToolbar->AddSeparator();
	mpNewFolder = AddButton("FileChooser.NewFolder", "New Folder", TI_NewFolder, &CFileChooser::NewFolderClicked);
	mpDelete = AddButton("FileChooser.Delete", "Delete", TI_Delete, &CFileChooser::DeleteClicked);
	mpToolbar->AddSeparator();
	mpRefresh = AddButton("FileChooser.Refresh", "Refresh", TI_Refresh, &CFileChooser::Refresh);
	mpShowHidden = AddButton("FileChooser.ShowHidden", "Show Hidden Files and Folders", TI_ShowHidden, &CFileChooser::ShowHiddenClicked);
	mpShowHidden->GetCommand()->SetCheckedCheck(this, &CFileChooser::IsShowingHidden);
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar is as long as its buttons, which it doesn't ask for itself
// (CBarContainer::SetRequiredSize), but leaves Look In at least a quarter
// of the chooser as it opens: on the HCP65's screen some of the buttons
// are in the more menu.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::SizeToolbar(int32 iLabelWidth)
{
	int32	iLength;
	int32	iRoom;

	iLength = mpToolbar->GetFullLength();
	iRoom = GetMetric(TM_FileChooserWidth) - GetMetric(TM_DialogInset) * 2 - iLabelWidth - GetMetric(TM_FileChooserWidth) / 4;
	mpToolbar->SetDesiredSize((iLength < iRoom) ? iLength : iRoom, mpToolbar->GetDesiredSize().y);
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the folder as ShowDirectory does, the one shown until now kept
// for Back.  Showing the same folder again isn't somewhere to go back
// from.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::Open(const char* szDirectory, const char* szSelect)
{
	CChars	szFrom;
	bool	bShown;

	szFrom.Init(mszDirectory);
	bShown = ShowDirectory(szDirectory, szSelect);
	if (bShown && !szFrom.Empty() && !szFrom.Equals(mszDirectory))
	{
		maszBack.Add(szFrom.Text());
	}
	szFrom.Kill();
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the folder, the row of szSelect (a whole path) selected if it's
// in it, otherwise none.  Returns false, showing what was shown, if the
// folder doesn't exist.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::ShowDirectory(const char* szDirectory, const char* szSelect)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	CChars		szSelectPath;

	//Copied first, either can be one of Look In's or the rows' paths.
	szPath.Init(szDirectory);
	szSelectPath.Init();
	if (szSelect)
	{
		szSelectPath.Append(szSelect);
	}
	NormaliseDirectory(&szPath);
	if (!cFileUtil.IsDirectory(szPath.Text()))
	{
		szSelectPath.Kill();
		szPath.Kill();
		return false;
	}

	mszDirectory.Set(szPath);
	FillLookIn();
	FillList(szSelectPath.Empty() ? NULL : szSelectPath.Text());
	mpScrollPane->SetScrollPosition(0, 0);
	szSelectPath.Kill();
	szPath.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every drive's root, as JFileChooser's combo box has them on Windows, so
// another drive can be chosen, and under the shown folder's drive the
// folders down to it, the folder shown selected.  Each is its whole path
// rather than its name indented, which reads oddly with the list closed.
// A shown folder whose root isn't a drive's, a network share's say, comes
// after the drives.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::FillLookIn(void)
{
	CFileUtil		cFileUtil;
	CArrayChars		aszUp;  //The folder shown first, the root last.
	CArrayChars		aszRoots;
	CChars			szPath;
	CChars			szRoot;
	size			i;
	size			j;
	int32			iShown;

	aszUp.Init();
	szPath.Init(mszDirectory);
	for (;;)
	{
		aszUp.Add(szPath.Text());
		if (cFileUtil.IsRootDirectory(szPath.Text()))
		{
			break;
		}
		cFileUtil.RemoveLastFromPath(&szPath);
		NormaliseDirectory(&szPath);
	}
	szPath.Kill();

	aszRoots.Init();
	cFileUtil.FindRootDirectories(&aszRoots);
	maszLookIn.ReInit();
	mpLookIn->RemoveAllItems();
	iShown = -1;
	for (i = 0; i <= aszRoots.NumElements(); i++)
	{
		szRoot.Init(i < aszRoots.NumElements() ? aszRoots.GetText(i) : "");
		if (i < aszRoots.NumElements())
		{
			NormaliseDirectory(&szRoot);
		}
		if ((iShown < 0) && ((i == aszRoots.NumElements()) || (StringInsensitiveCompare(szRoot.Text(), aszUp.GetText(aszUp.NumElements() - 1)) == 0)))
		{
			for (j = aszUp.NumElements(); j > 0; j--)
			{
				maszLookIn.Add(aszUp.GetText(j - 1));
				mpLookIn->AddItem(aszUp.GetText(j - 1));
			}
			iShown = (int32)maszLookIn.NumElements() - 1;
		}
		else if (i < aszRoots.NumElements())
		{
			maszLookIn.Add(szRoot.Text());
			mpLookIn->AddItem(szRoot.Text());
		}
		szRoot.Kill();
	}
	mpLookIn->Select(iShown);
	aszRoots.Kill();
	aszUp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The folder's folders then its files of the type chosen, hidden ones
// left out unless they're shown.  The row of szSelect is selected if it's
// shown.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::FillList(const char* szSelect)
{
	CFileUtil		cFileUtil;
	CArrayChars		aszFolders;
	CArrayChars		aszFiles;
	size			i;
	int32			iSelect;

	//The chooser doesn't hear the rows it takes away and puts back.
	mpList->GetSelectionEvent()->Remove(this);
	mpList->RemoveAllComponents();
	maszRows.ReInit();

	aszFolders.Init();
	aszFiles.Init();
	cFileUtil.FindAllDirectories(mszDirectory.Text(), &aszFolders, mbShowHidden);
	cFileUtil.FindAllFiles(mszDirectory.Text(), &aszFiles, false, mbShowHidden);

	iSelect = -1;
	for (i = 0; i < aszFolders.NumElements(); i++)
	{
		if (szSelect && (StringCompare(aszFolders.GetText(i), szSelect) == 0))
		{
			iSelect = mpList->NumRows();
		}
		AddRow(aszFolders.GetText(i), true);
	}
	miNumFolders = mpList->NumRows();
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		if (IsShownFile(aszFiles.GetText(i)))
		{
			if (szSelect && (StringCompare(aszFiles.GetText(i), szSelect) == 0))
			{
				iSelect = mpList->NumRows();
			}
			AddRow(aszFiles.GetText(i), false);
		}
	}
	aszFiles.Kill();
	aszFolders.Kill();

	mpList->Select(iSelect);
	mpList->GetSelectionEvent()->Add(this, &CFileChooser::SelectionChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the theme's sizes.
//
//////////////////////////////////////////////////////////////////////////
int32 CFileChooser::GetMetric(EThemeMetric eMetric)
{
	return mpDialog->GetLook()->pcTheme->GetMetric(eMetric);
}


//////////////////////////////////////////////////////////////////////////
//
// An icon and the folder's or file's name.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::AddRow(const char* szPath, bool bFolder)
{
	Ptr<CWindow>			pWindow;
	Ptr<CIconComponent>		pIcon;
	Ptr<CLabel>				pName;
	CFileUtil				cFileUtil;
	CChars					szName;
	int32					iRow;

	pWindow = mpDialog->GetWindow();
	iRow = mpList->AddRow(true);
	pIcon = OTMalloc<CIconComponent>(pWindow, bFolder ? mpFolderIcon : mpFileIcon, GetMetric(TM_FileChooserIconWidth), GetMetric(TM_FileChooserRowHeight));
	pIcon->SetCelAlignment(CSH_Center, CSV_Center);
	szName.Init();
	cFileUtil.GetFileName(&szName, (char*)szPath);
	pName = OTMalloc<CLabel>(pWindow, mpDialog->GetLook()->pcTheme->GetFont(), szName.Text());
	pName->SetAlignment(CSH_Left, CSV_Center);
	szName.Kill();
	mpList->AddToRow(iRow, pIcon, 0);
	mpList->AddToRow(iRow, pName, 1, 1, 1);
	maszRows.Add(szPath);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the type chosen in Files of Type shows the file.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::IsShownFile(const char* szPath)
{
	CFileUtil	cFileUtil;
	const char*	szExtension;

	szExtension = GetTypeExtension();
	if (szExtension == NULL)
	{
		return true;
	}
	return cFileUtil.IsExtension(szPath, szExtension, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Returns true if a file was chosen.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::Show(void)
{
	return mpDialog->Show(GetMetric(TM_FileChooserWidth), GetMetric(TM_FileChooserHeight));
}


//////////////////////////////////////////////////////////////////////////
//
// The whole path of the file chosen.
//
//////////////////////////////////////////////////////////////////////////
const char* CFileChooser::GetChosen(void) const
{
	return mszChosen.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Open (or Save, or enter) chooses the file File Name names.  A folder is
// opened instead, and with File Name empty the selected folder is.  A
// file being opened must exist; one being saved over is chosen once the
// user says to replace it, on the chooser's next tick (AskReplace).
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::Approve(void)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	const char*	szText;
	const char*	szExtension;
	int32		iRow;

	szText = mpFileName->GetText();
	if (mbChoosesFolder)
	{
		//The folder selected, the folder named, or with neither the folder shown.
		iRow = mpList->GetSelected();
		if (!StrEmpty(szText))
		{
			if (cFileUtil.IsAbsolutePath(szText))
			{
				szPath.Init(szText);
			}
			else
			{
				szPath.Init(mszDirectory);
				cFileUtil.AppendToPath(&szPath, szText);
			}
			cFileUtil.FullPath(&szPath);
		}
		else if ((iRow >= 0) && (iRow < miNumFolders))
		{
			szPath.Init(maszRows.GetText(iRow));
		}
		else
		{
			szPath.Init(mszDirectory);
		}
		if (!cFileUtil.IsDirectory(szPath.Text()))
		{
			szPath.Kill();
			return false;
		}
		mszChosen.Set(szPath);
		szPath.Kill();
		return true;
	}

	if (StrEmpty(szText))
	{
		iRow = mpList->GetSelected();
		if ((iRow >= 0) && (iRow < miNumFolders))
		{
			Open(maszRows.GetText(iRow), NULL);
		}
		return false;
	}

	if (cFileUtil.IsAbsolutePath(szText))
	{
		szPath.Init(szText);
	}
	else
	{
		szPath.Init(mszDirectory);
		cFileUtil.AppendToPath(&szPath, szText);
	}
	cFileUtil.FullPath(&szPath);

	if (cFileUtil.IsDirectory(szPath.Text()))
	{
		Open(szPath.Text(), NULL);
		mpFileName->SetText("");
		szPath.Kill();
		return false;
	}

	if (mbSave)
	{
		szExtension = GetTypeExtension();
		if (szExtension && !cFileUtil.IsExtension(szPath.Text(), szExtension, true))
		{
			szPath.Append('.');
			szPath.Append(szExtension);
		}
	}
	else if (!cFileUtil.Exists(szPath.Text()))
	{
		szPath.Kill();
		return false;
	}

	mszChosen.Set(szPath);
	szPath.Kill();
	if (mbSave && cFileUtil.Exists(mszChosen.Text()))
	{
		mpDialog->GetWindow()->Post(this, &CFileChooser::AskReplace);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The chooser chooses a folder, not a file: see the class's comment.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::SetChoosesFolder(void)
{
	mbChoosesFolder = true;
	mpDialog->SetOKCaption("Choose");
	mpFileName->SetText("");
}


bool CFileChooser::IsChoosingFolder(void) const { return mbChoosesFolder; }


//////////////////////////////////////////////////////////////////////////
//
// A file selected has its name put in File Name.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::SelectionChanged(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	int32		iRow;

	iRow = mpList->GetSelected();
	if ((iRow < miNumFolders) || (iRow >= (int32)maszRows.NumElements()))
	{
		return;
	}
	szName.Init();
	cFileUtil.GetFileName(&szName, maszRows.GetText(iRow));
	mpFileName->SetText(szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A double click, or enter, on a folder opens it; on a file it chooses
// it.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::ItemActivated(void)
{
	int32	iRow;

	iRow = mpList->GetSelected();
	if ((iRow < 0) || (iRow >= (int32)maszRows.NumElements()))
	{
		return;
	}
	if (iRow < miNumFolders)
	{
		Open(maszRows.GetText(iRow), NULL);
	}
	else
	{
		mpDialog->OKClicked();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Look In opens the folder chosen.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::LookInChosen(void)
{
	int32	iIndex;

	iIndex = mpLookIn->GetSelected();
	if ((iIndex >= 0) && (iIndex < (int32)maszLookIn.NumElements()))
	{
		//A drive with nothing in it can't be opened: Look In goes back to the folder shown.
		if (!Open(maszLookIn.GetText(iIndex), NULL))
		{
			FillLookIn();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Files of Type shows the folder's files of the type chosen.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::FileTypeChosen(void)
{
	FillList(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Back shows the folder shown before this one, this one selected if it's
// in it.  One that has gone, or is this one, is passed over.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::GoBack(void)
{
	CChars	szPath;
	bool	bShown;

	bShown = false;
	while (!bShown && CanGoBack())
	{
		szPath.Init(maszBack.Tail());
		maszBack.RemoveTail();
		if (!szPath.Equals(mszDirectory))
		{
			bShown = ShowDirectory(szPath.Text(), mszDirectory.Text());
		}
		szPath.Kill();
	}
}


bool CFileChooser::CanGoBack(void) { return maszBack.NumElements() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Up opens the parent folder, the folder come from selected.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::GoUp(void)
{
	CFileUtil	cFileUtil;
	CChars		szParent;

	if (CanGoUp())
	{
		szParent.Init(mszDirectory);
		cFileUtil.RemoveLastFromPath(&szParent);
		Open(szParent.Text(), mszDirectory.Text());
		szParent.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A root isn't in a folder.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::CanGoUp(void)
{
	CFileUtil	cFileUtil;

	return !cFileUtil.IsRootDirectory(mszDirectory.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// New Folder's dialog is shown from a call posted to the chooser's
// window; it can't be shown from an input action, see
// CWindow::ShowModal.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::NewFolderClicked(void)
{
	mpDialog->GetWindow()->Post(this, &CFileChooser::NewFolder);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether to delete is asked from a posted call, as New Folder's dialog
// is shown.  Nothing is asked if nothing is selected.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::DeleteClicked(void)
{
	if (GetSelectedPath() != NULL)
	{
		mpDialog->GetWindow()->Post(this, &CFileChooser::AskDelete);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The folder is read again from disk, what was selected kept selected if
// it's still there.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::Refresh(void)
{
	CChars	szSelected;

	szSelected.Init(GetSelectedPath());
	FillList(szSelected.Empty() ? NULL : szSelected.Text());
	szSelected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Hidden files and folders are shown, or not, and the button stays
// highlighted while they are.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::ShowHiddenClicked(void)
{
	mbShowHidden = !mbShowHidden;
	mpToolbar->Refresh();
	Refresh();
}


bool CFileChooser::IsShowingHidden(void) { return mbShowHidden; }


//////////////////////////////////////////////////////////////////////////
//
// The whole path of the row selected, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
char* CFileChooser::GetSelectedPath(void)
{
	int32	iRow;

	iRow = mpList->GetSelected();
	if ((iRow < 0) || ((size)iRow >= maszRows.NumElements()))
	{
		return NULL;
	}
	return maszRows.GetText(iRow);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected file, or folder with everything in it, is deleted.  The row
// after it is selected, or before it if it was the last.  False if nothing
// was selected or it couldn't be deleted.
//
//////////////////////////////////////////////////////////////////////////
bool CFileChooser::DeleteSelected(void)
{
	CFileUtil	cFileUtil;
	CChars		szNext;
	char*		szPath;
	int32		iRow;
	bool		bDeleted;

	szPath = GetSelectedPath();
	if (szPath == NULL)
	{
		return false;
	}
	iRow = mpList->GetSelected();
	szNext.Init();
	if ((size)iRow + 1 < maszRows.NumElements())
	{
		szNext.Append(maszRows.GetText(iRow + 1));
	}
	else if (iRow > 0)
	{
		szNext.Append(maszRows.GetText(iRow - 1));
	}

	bDeleted = ((iRow < miNumFolders) ? cFileUtil.RemoveDir(szPath) : cFileUtil.Delete(szPath));
	FillList(szNext.Empty() ? NULL : szNext.Text());
	szNext.Kill();
	return bDeleted;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's desktop folder.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::GoDesktop(void)
{
	CFileUtil	cFileUtil;
	CChars		szDesktop;

	szDesktop.Init();
	if (cFileUtil.DesktopDirectory(&szDesktop))
	{
		Open(szDesktop.Text(), NULL);
	}
	szDesktop.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The user's home folder.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::GoHome(void)
{
	CFileUtil	cFileUtil;
	CChars		szHome;

	szHome.Init();
	if (cFileUtil.HomeDirectory(&szHome))
	{
		Open(szHome.Text(), NULL);
	}
	szHome.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Asks for the new folder's name and makes it in the folder shown, then
// selects it.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::NewFolder(void)
{
	CTextField*			pcName;
	CFileUtil			cFileUtil;
	CChars				szPath;
	CChars				szDirectory;

	//The chooser holds its New Folder dialog while it's shown, and the dialog holds its text field.
	OTMallocHeld<CDialog>(mpNewFolderDialog, mpDialog->GetWindow(), mpDialog->GetLook(), "New Folder");
	pcName = &mpNewFolderDialog->AddTextField("Name", "New Folder");

	if (mpNewFolderDialog->Show(GetMetric(TM_DialogMinWidth)) && !StrEmpty(pcName->GetText()))
	{
		szPath.Init(mszDirectory);
		cFileUtil.AppendToPath(&szPath, pcName->GetText());
		if (cFileUtil.MakeDir(szPath.Text()))
		{
			szDirectory.Init(mszDirectory);
			Open(szDirectory.Text(), szPath.Text());
			szDirectory.Kill();
		}
		szPath.Kill();
	}

	mpNewFolderDialog = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The file chosen to save exists: replacing it closes the chooser with
// it; otherwise the chooser stays open.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::AskReplace(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szMessage;

	szName.Init();
	cFileUtil.GetFileName(&szName, mszChosen.Text());
	szMessage.Init(szName);
	szMessage.Append(" already exists.\nDo you want to replace it?");

	//The chooser holds the question while it's shown.
	OTMallocHeld<CMessageDialog>(mpReplaceDialog, mpDialog->GetWindow(), mpDialog->GetLook(), "Confirm Save", szMessage.Text());
	mpReplaceDialog->GetDialog()->SetOKCaption("Replace");
	if (mpReplaceDialog->Show())
	{
		mpDialog->Close("OK");
	}
	mpReplaceDialog = NULL;

	szMessage.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Asks whether to delete what's selected: a folder goes with everything
// in it, which the question says.
//
//////////////////////////////////////////////////////////////////////////
void CFileChooser::AskDelete(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szMessage;
	char*		szPath;

	szPath = GetSelectedPath();
	if (szPath == NULL)
	{
		return;
	}
	szName.Init();
	cFileUtil.GetFileName(&szName, szPath);
	szMessage.Init(mpList->GetSelected() < miNumFolders ? "Delete the folder " : "Delete ");
	szMessage.Append(szName);
	szMessage.Append(mpList->GetSelected() < miNumFolders ? " and everything in it?" : "?");

	//The chooser holds the question while it's shown.
	OTMallocHeld<CMessageDialog>(mpDeleteDialog, mpDialog->GetWindow(), mpDialog->GetLook(), "Delete", szMessage.Text());
	mpDeleteDialog->GetDialog()->SetOKCaption("Delete");
	if (mpDeleteDialog->Show())
	{
		DeleteSelected();
	}
	mpDeleteDialog = NULL;

	szMessage.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The extension of the type chosen in Files of Type, NULL for every file
// or if there are no types.
//
//////////////////////////////////////////////////////////////////////////
const char* CFileChooser::GetTypeExtension(void)
{
	int32	iType;

	iType = mpFileType->GetSelected();
	if ((iType < 0) || ((size)iType >= muiNumTypes))
	{
		return NULL;
	}
	return masTypes[iType].szExtension;
}


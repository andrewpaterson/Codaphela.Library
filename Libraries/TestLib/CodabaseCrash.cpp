/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestLib

Codaphela TestLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/TextFile.h"
#include "Assert.h"
#include "CodabaseCrash.h"


//////////////////////////////////////////////////////////////////////////
//
// The name of each file under szDirectory, relative to it, once; a
// backup file named as its primary is.
//
//////////////////////////////////////////////////////////////////////////
static void AddCodabaseCrashFiles(CArrayChars* paszRelative, const char* szDirectory, bool bBackup)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	size		i;
	size		uiPrefix;
	CChars		szRelative;
	size		iSeparator;

	//FindAllFiles returns full paths.  Backup files are named with a '_' in front of the primary name.
	aszFiles.Init();
	cFileUtil.FindAllFiles(szDirectory, &aszFiles, true);
	uiPrefix = strlen(szDirectory) + 1;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szRelative.Init(strstr(aszFiles.GetText(i), szDirectory) + uiPrefix);
		if (bBackup)
		{
			iSeparator = szRelative.FindFromEnd(_FS_);
			szRelative.RemoveCharacter(iSeparator + 1);
		}
		if (paszRelative->GetIndex(&szRelative) == ARRAY_ELEMENT_NOT_FOUND)
		{
			paszRelative->Add(szRelative.Text());
		}
		szRelative.Kill();
	}
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The marks CDurableSet::End would have written for the Codabase in
// szCodabaseDirectory: the primary and backup name of every file, then
// "#End".  With bRewriteMark, the mark that the primary was complete and
// the backup was being rewritten too.
//
//////////////////////////////////////////////////////////////////////////
void WriteCodabaseCrashMarks(const char* szCodabaseDirectory, bool bRewriteMark)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszRelative;
	CTextFile	cMark;
	CChars		szPrimary;
	CChars		szBackupDirectory;
	CChars		szBackup;
	CChars		szFilename;
	size		i;
	size		iSeparator;

	szPrimary.Init(szCodabaseDirectory);
	szPrimary.Append(_FS_ "Primary");
	szBackupDirectory.Init(szCodabaseDirectory);
	szBackupDirectory.Append(_FS_ "Backup");
	aszRelative.Init();
	AddCodabaseCrashFiles(&aszRelative, szPrimary.Text(), false);
	AddCodabaseCrashFiles(&aszRelative, szBackupDirectory.Text(), true);

	cMark.Init();
	for (i = 0; i < aszRelative.NumElements(); i++)
	{
		szBackup.Init(aszRelative.GetText(i));
		iSeparator = szBackup.FindFromEnd(_FS_);
		szBackup.Insert(iSeparator + 1, "_");

		cMark.mcText.Append(szPrimary);
		cMark.mcText.Append(_FS_);
		cMark.mcText.Append(aszRelative.GetText(i));
		cMark.mcText.AppendNewLine();
		cMark.mcText.Append(szBackupDirectory);
		cMark.mcText.Append(_FS_);
		cMark.mcText.Append(szBackup.Text());
		cMark.mcText.AppendNewLine();
		szBackup.Kill();
	}
	cMark.mcText.Append("#End");
	cMark.mcText.AppendNewLine();
	szFilename.Init(szPrimary);
	szFilename.Append(_FS_ "Mark1.Write");
	AssertTrue(cMark.Write(szFilename.Text()));
	szFilename.Kill();
	cMark.Kill();
	aszRelative.Kill();

	if (bRewriteMark)
	{
		szFilename.Init(szBackupDirectory);
		szFilename.Append(_FS_ "Mark2.Rewrite");
		AssertTrue(cFileUtil.Touch(szFilename.Text()));
		szFilename.Kill();
	}
	szBackupDirectory.Kill();
	szPrimary.Kill();
}


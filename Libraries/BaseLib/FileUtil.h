/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __FILE_UTIL_H__
#define __FILE_UTIL_H__
#include "Numbers.h"
#include "Chars.h"
#include "ArrayChars.h"


#define FILE_BLOCK_SIZE		(1 MB)
#ifdef SIZE_16
#define MAX_DIRECTORY_LENGTH 260	//FAT32's longest path.  The W65C816's stack, where these buffers usually are, is in bank 0.
#else
#define MAX_DIRECTORY_LENGTH 65536
#endif // SIZE_16


//Functions on files, folders and path names, in a class with no fields.
//Facility: Paths and files
//Design page: Docs/libraries/baselib/files.md
class CFileUtil
{
public:
	//Disk methods.
	bool	MakeDir(const char* szPathName);
	bool	RemoveDir(const char* szPathName);
	bool	CopyDir(const char* szSource, const char* szDest);
	bool	Touch(const char* szFilename);
	bool	TouchDir(const char* szFilename, bool bLastIsFilename = false);  //MakeDir -P
	bool	Delete(const char* szFilename);
	bool	Rename(const char* szOld, const char* szNew);  //Replaces szNew if it exists.
	bool	SyncFile(const char* szFilename);
	bool	SyncDirectory(const char* szDirectory);
	bool	SyncParentDirectory(const char* szFilename);
	bool	Exists(const char* szFilename);
	bool	IsDirectory(const char* szPathName);
	bool	Compare(const char* szFilename1, const char* szFilename2);
	bool	CompareSize(const char* szFilename1, const char* szFilename2);
	bool	IsSameFile(const char* szFilename1, const char* szFilename2);

	bool	Copy(const char* szSource, const char* szDest);
	filePos	Size(const char* szFilename);
	void*	ReadAll(const char* szFilename, size* puiSize);
	bool	WritePrivate(const char* szFilename, const void* pvContents, size uiSize);  //Readable by its user alone.  Not on the HCP65.
	bool	MakeDirs(bool bRemoveFirst, const char* szPathName, ...);
	bool	RemoveDirs(const char* szPathName, ...);

	//Path name methods
	bool	IsAbsolutePath(const char* szPathName);
	bool	IsPathBelow(const char* szPathName);  //Doesn't leave the folder it is relative to.
	bool	FullPath(CChars* pszPathName);
	char	GetDriveLetter(const char* szPathName);
	bool	CollapsePath(CChars* pszPathName);
	void	RelativePath(CChars* pszPathName, const char* szDirectory);
	bool	CurrentDirectory(CChars* pszDest);
	bool	HomeDirectory(CChars* pszDest);
	bool	DesktopDirectory(CChars* pszDest);
	void	FindRootDirectories(CArrayChars* paszRoots);
	void	SplitPath(const char* szPathName, CChars* pszDestFilename, CChars* pszDestDirectory);
	void	SplitPath(const char* szPathName, CArrayChars* paszComponents);
	void	GetFileName(CChars* pszDest, const char* szPathName);

	void	RemoveExtension(CChars* pszPathName);
	size	FindExtension(const char* szPathName);
	bool	AppendToPath(CChars* pszPathName, const char* szItem);
	void	PrependToPath(CChars* pszPathName, const char* szItem);
	void	RemoveLastFromPath(CChars* pszPathName);
	void	RemovePath(CChars* pszPathName);
	bool	IsExtension(const char* szFilename, const char* szExtension, bool bIgnoreCase = false);
	bool	IsRootDirectory(const char* szPathName);

	//Finder methods
	void	FindFilesWithNameContaining(const char* szPathName, const char* szFilename, CArrayChars* paszFiles, bool bIncludeSubDirs = false, bool bHidden = true);
	void	FindFilesWithExtension(const char* szPathName, const char* szExtension, CArrayChars* paszFiles, bool bIncludeSubDirs = false, bool bHidden = true);
	void	FindAllDirectories(const char* szPathName, CArrayChars* paszFiles, bool bHidden = true);
	bool	FindAllFiles(const char* szPathName, CArrayChars* paszFiles, bool bIncludeSubDirs = false, bool bHidden = true);

	//Miscellaneous methods.  I'm not sure what class this belongs in.
	void	MakeNameFromDirectory(CChars* pszName, CChars* pszFilename, CChars* pszDirectory);
	void	FixSeparators(CChars* pszPathName);

	//Make a path to write to or remove: false if there is no memory for the whole of it.
	bool	InitPath(CChars* pszDest, const char* szPathName);
	bool	InitPathIn(CChars* pszDest, const char* szDirectory, const char* szName);

private:
	bool	AddPath(CArrayChars* paszPaths, CChars* pszPathName);
	bool	InitFilenameWithEnd(CChars* pszDest, const char* szFilename, const char* szEnd);
	bool	IsRootPath(CChars* pszPathName);
	bool	RecurseRemoveDir(const char* szPathName);
	bool	RecurseCopyDir(const char* szSource, const char* szDest);
	bool	CopyDirEntry(const char* szSource, const char* szDest, bool bDirectory);
	bool	FindFiles(const char* szPathName, bool bDirectories, const char* szInName, const char* szExtension, CArrayChars* paszFiles, bool bHidden);
	bool	IsFindMatch(const char* szName, bool bDirectory, bool bDirectories, const char* szInName, const char* szExtension);
	bool	RecurseFindFiles(const char* szPathName, const char* szInName, const char* szExtension, CArrayChars* paszFiles, bool bHidden);
	bool	Compare(const char* szFilename1, const char* szFilename2, bool bSizeOnly);

	size	FindFirstSeparator(const char* szString);
	size	FindLastSeparator(const char* szPathName);
	void	RemoveLastSeparator(CChars* pszPathName);
};


int CompareFileNamesNTFS(const char* szName1, const char* szName2);


//A path taken apart where it is, nothing copied and nothing changed.  '/' and '\' both separate, whichever the
//platform's own is (CFileUtil's methods know the platform's only, after FixSeparators).
bool		IsPathSeparator(char c);
const char*	FindLastPathSeparator(const char* szPathName);	//NULL if it has none.
const char*	FindPathFileName(const char* szPathName);		//What follows the last separator; the path itself if it has none.
const char*	FindPathExtension(const char* szPathName);		//The last '.' of the file's name; NULL if the name has none.
const char*	FindPathStemEnd(const char* szPathName);		//Where the file's name ends without its extension: the extension's '.', else the path's end.


#endif // __FILE_UTIL_H__


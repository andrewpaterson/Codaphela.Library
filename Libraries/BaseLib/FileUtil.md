## [`CFileUtil`]

Functions on files, folders and path names, in a class with no fields.  One is declared where it is needed, with no
Init or Kill, and a function called on it.  The functions are in three groups:

- The disk: whether a file or folder is there, a file's size, making and removing folders, deleting, copying,
  renaming and comparing files, copying a folder with everything in it, and asking the operating system to put a
  file or a folder's list of files on the disk.
- Path names: joining, splitting and collapsing paths, a path's file name and extension, and the current, home,
  desktop and root folders.  These work on text, and most don't look at the disk.
- Finding: the files of a folder, all of them or those with an extension or with some text in their names, or its
  folders, with or without its sub-folders.

Paths are text in the platform's own form.  The separator is [`FILE_SEPARATOR`], `\` on Windows and `/` elsewhere.
FixSeparators changes the other platform's separator into it, and the path functions here know only the platform's
own: a path that may have either is fixed first.  The free functions declared after the class
([`IsPathSeparator`], [`FindLastPathSeparator`], [`FindPathFileName`], [`FindPathExtension`],
[`FindPathStemEnd`]) take either separator and look into a path where it is, copying nothing.
[`CompareFileNamesNTFS`] orders two names as NTFS lists them, upper cased, which is the order the finders give (but for
the HCP65's kernal, FindFiles).

The functions that give a path append it to a [`CChars`] the caller initialised (CurrentDirectory, GetFileName,
SplitPath), and those that change one change it in place (FullPath, CollapsePath, RelativePath, AppendToPath).  A
function that fails returns false and logs nothing, but for RemoveDir of a root or an empty path, Copy of a file onto
itself and CopyDir, which log an error.

The disk functions have a source file for each platform ([`FileUtil_Linux.cpp`], [`FileUtil_Windows.cpp`], and
[`FileUtil_65C64.cpp`] for programs built with Libc65, whose files are the simulator's host's, or the card's under the
HCP65's kernal).  What differs between them is said at each function.  [`MAX_DIRECTORY_LENGTH`], declared with the
class, is the longest path its users make buffers for: 65,536 characters, and 260 where sizes are 16 bits.

Its traps, each told at its function:

- TouchDir returns false for a folder that is already there.
- RemoveDir's result says only whether files couldn't be deleted, but under the HCP65's kernal.

### [`CFileUtil::MakeDir`]

Makes the folder szPathName, whose parent must exist (`#!text mkdir`, Windows' `#!text CreateDirectory`).  TouchDir
makes the parents too.

- Returns: false if it wasn't made, which includes its being there already.

### [`CFileUtil::RemoveDir`]

Removes the folder szPathName and everything in it: files, read-only ones too, and sub-folders.  It refuses a root
folder (IsRootDirectory) and an empty path, which would be the current folder, and logs an error.  A link to a folder (a
symbolic link, or a junction on Windows) is removed, not followed, whether it is inside the folder or is szPathName
itself: what it points to stays.

It works on the folder's full path (FullPath).  A path cut short names another folder, so if there is no memory for the
whole of it nothing is removed and an error is logged.  A thing in the folder whose own path there is no memory for is
left, and so is the folder.

On Linux and Windows the result isn't whether the folder is gone.  It is false only if a file or a link in the folder
itself couldn't be deleted, or there was no memory for a path: what happened in its sub-folders, and whether the folder
could then be removed, aren't in it.  Under the HCP65's kernal it is whether the folder is gone: the removal stops at
the first thing it can't remove.  The kernal also refuses the folder the program is in, and any above it.

- Returns: false for a root folder, an empty path or one there is no memory for, if something couldn't be deleted as
  told above, or, on Linux, if the path is there and couldn't be opened as a folder.  A folder that isn't there returns
  true.

### [`CFileUtil::CopyDir`]

Copies the folder szSource, with every file and sub-folder in it, as the folder szDest.  It makes szDest and the
folders above it if they aren't there; files already in szDest stay unless a copied file has their name.  It logs an
error for each thing that stops it, and stops at the first.  Whether szDest is inside szSource is told from their full
paths, whatever the case of their letters but on Linux.

- Returns: false if szSource isn't a folder, szDest is szSource or is inside it (the copy would never end), szDest
  couldn't be made, a file or folder couldn't be copied, or there was no memory for a path.  What was copied before that
  is left.

### [`CFileUtil::Touch`]

Makes the file szFilename with no bytes in it.  A file that is there already keeps its contents and is given the time
now.  Under Libc65 its time is left as it was, as the host has no call that changes only the time.  The folder must
exist.

- Returns: false if the file couldn't be made or opened for writing.

### [`CFileUtil::TouchDir`]

Makes a folder and every folder above it that isn't there.  It first asks, with one call, whether the folder is
there, since most calls are for one that is, and returns false then.  Otherwise it collapses the path
(CollapsePath) and makes each folder from the first down (MakeDir).

The result is whether the last folder was made by this call.  False doesn't mean the folder isn't there: ask
IsDirectory, as CopyDir does.

- `szFilename`: the folder's path, or a file's path if bLastIsFilename.
- `bLastIsFilename`: the path's last part is a file's name, and the folder to make is the one it is in.  The file
  isn't made.
- Returns: true if the folder was made; false if it was there, the path is empty or a root, it couldn't be made, or
  there was no memory for the path, when nothing is made.

### [`CFileUtil::Delete`]

Deletes the file szFilename.

- Returns: true if the file is gone, which includes its not having been there; false if it couldn't be deleted, as
  for a folder.

### [`CFileUtil::Rename`]

Gives the file szOld the name szNew, replacing a file that has that name, in one step: if it fails, both are as
they were.  Under Libc65 a host whose rename won't replace, as the HCP65's kernal's won't, has the other file deleted
first, so it is two steps there.  When the two names are one file there (they differ only in the case of their
letters, or not at all), nothing is deleted: the file goes through a third name, szNew with `.ren` after it.

- Returns: false if it couldn't be renamed.

### [`CFileUtil::SyncFile`]

Asks the operating system to put the file's contents on the disk, so they survive a power loss (`#!text fsync`,
Windows' `#!text FlushFileBuffers`).  [`CDurableSet`] calls it for a file it has copied in recovery.  Under Libc65 it
only says whether the file is there.

- Returns: false if the file couldn't be opened or the system reported a failure.

### [`CFileUtil::SyncDirectory`]

Asks the operating system to put the folder's list of files on the disk, so that a file made, deleted or renamed in
it survives a power loss.  On Windows a folder that can't be flushed still returns true if it is there: a file
system that won't do it is left to its own journal.  Under Libc65 it only says whether the folder is there.

- Returns: false if the folder isn't there, or, on Linux, the system reported a failure.

### [`CFileUtil::SyncParentDirectory`]

Calls SyncDirectory for the folder the file szFilename is in: the path with its last part taken off
(RemoveLastFromPath), or `.` if nothing is left.  It returns false if there is no memory for the path.  [`CDurableSet`]
and [`CLogFile::Commit`] call it after making, deleting or renaming a file.

### [`CFileUtil::Exists`]

Whether there is a file or a folder named szFilename, whether or not it can be read.

### [`CFileUtil::IsDirectory`]

Whether szPathName is there and is a folder.

### [`CFileUtil::Compare`]

Whether two files have the same bytes.  It opens both, compares their lengths, and then reads and compares them a
megabyte ([`FILE_BLOCK_SIZE`]) at a time, or in smaller blocks if there is no memory for two of those.  The private
overload takes bSizeOnly, which stops after the lengths: Compare passes false and CompareSize true.

- Returns: true if the files are the same, and also if neither can be opened; false if they differ, one can't be
  opened, a read fails, or there is no memory for the smallest blocks.

### [`CFileUtil::CompareSize`]

Whether two files have the same length, by opening both; their bytes aren't read.

- Returns: true also if neither can be opened; false if just one can.

### [`CFileUtil::IsSameFile`]

Whether two names are of one file.  On Linux both must exist, and links to one file are the same file.  On Windows and
under Libc65 the full paths are compared, letters' case ignored, so a link counts as another file.  If there is no
memory for them it returns true, since Copy empties a file that it takes for another.

### [`CFileUtil::Copy`]

Copies the file szSource as szDest, replacing szDest, with a [`CFileCopier`].  If the copy fails part way it deletes
szDest, so that part of a copy isn't left behind.  If either file can't be opened, szDest is left as it was.  The
folder of szDest must exist.

A file isn't copied onto itself, under whichever name (IsSameFile): opening szDest for writing would empty it before
it was read.

- Returns: false if szSource isn't there, szDest is the same file (logged) or the copy failed.

### [`CFileUtil::Size`]

Returns the length of the file szFilename in bytes.

- Returns: -1 if it isn't there or is a folder.

### [`CFileUtil::ReadAll`]

Reads the whole of the file szFilename into a block it allocates with `#!text malloc`, which the caller frees with
`#!text free`.  The block is one byte longer than the file; that byte isn't set, so the block isn't a terminated
string.  [`CTextFile`] is the class for a file read as text.

- `puiSize`: set to the file's length, or 0 if NULL is returned.
- Returns: the block, which for an empty file is a block of no bytes and not NULL; NULL if the file couldn't be
  opened or read, is too long for a [`size`], or the block couldn't be allocated.

### [`CFileUtil::WritePrivate`]

Writes a file that only the user running the program can read or write, for something that lets its reader in, such as
a token.  It writes the bytes to a new file, szFilename with `.new` after it, and renames that to szFilename.  So a
program reading szFilename finds the old file or all of the new one, and the bytes are never in a file others can read.

On Linux the file's mode is 0600 whatever the umask is.  On Windows its access list has the user and the system alone,
and takes nothing from its folder.  It isn't defined for Libc65, whose files have no users: a program built with it
that calls this doesn't link.

- `szFilename`: a file of that name is replaced.  Its folder must exist.
- Returns: false if it couldn't be written, or there was no memory for the new file's name; szFilename is then as it
  was, and the new file is deleted.

### [`CFileUtil::MakeDirs`]

Makes each folder in a list of paths that ends with NULL, with TouchDir, so with the folders above each.  It stops at
the first that can't be made.

- `bRemoveFirst`: remove each folder and everything in it (RemoveDir) before making it, so that each starts empty.  If
  it is false, a folder that is there already is left as it is.
- Returns: true if every folder is there.

### [`CFileUtil::RemoveDirs`]

Removes each folder in a list of paths that ends with NULL, and everything in each, with RemoveDir.  It goes on
after one that fails.

- Returns: false if a RemoveDir returned false.

### [`CFileUtil::IsAbsolutePath`]

Whether szPathName starts at a root: it starts with the separator, or, on Windows, with a drive letter and a colon.
Under Libc65 any of `/`, `\` and a drive letter with a colon will do, as the host may be either.  It reads the text
only.

### [`CFileUtil::IsPathBelow`]

Whether szPathName, taken from a folder, names that folder or something in it or below it.  It is for a name that
comes from somebody else's file, before the file it names is opened.

- Returns: true; false for a path that starts with a separator or a drive letter, or that climbs above where it starts
  (`../a`, `a/../../b`).  Both `/` and `\` separate, whatever the platform's own is.  Only the text is looked at: a
  link in the folder that leads out of it isn't noticed.

### [`CFileUtil::FullPath`]

Makes the path in pszPathName absolute and collapses it, in place.  A relative path gets the current folder and a
separator before it, has its separators fixed (FixSeparators) and is collapsed (CollapsePath).  An absolute path is
only collapsed.  An empty path becomes the current folder.  Only a root folder has a separator at its end.

It doesn't look at the disk: the path needn't exist, and symbolic links aren't resolved.

- Returns: false, with the path as it was, if there is no memory for the full path or the current folder can't be read.

### [`CFileUtil::GetDriveLetter`]

Returns the drive letter of a Windows path: its first character, if its second is a colon.

- Returns: 0 if the path has none, and always on Linux.

### [`CFileUtil::CollapsePath`]

Takes the `.` and `..` parts and the doubled separators out of the path in pszPathName, in place, and a separator at
its end.  `a/./b/../c` becomes `a/c`.  A drive letter and a separator at the start are kept, and on Windows a network
path keeps the two separators it starts with, since with one it would name a folder on the current drive.  It works on
the text only, and moves what is left of it down over what it takes out, so it needs no memory.

A `..` with nothing before it to take away stays at the start of a relative path: `a/../../b` becomes `../b`.  In a
path from the root it is dropped, as nothing is above the root: `/../b` becomes `/b`.

A drive letter alone (`C:`) gets a separator, and is the one path that gets longer.

- Returns: false, with the path as it was, if there is no memory for that separator.

### [`CFileUtil::RelativePath`]

Changes the full path in pszPathName, in place, into one from the full folder szDirectory: `/Boards/Flash/Audio.bin`
from `/Boards/Audio` becomes `../Flash/Audio.bin`.  It splits both (SplitPath), drops the parts they start with in
common, and puts a `..` for each part of the folder that is left before what is left of the path.  Parts are compared
whatever their case on Windows, and exactly elsewhere.  It works on the text only.

A path whose first part isn't the folder's is left as it is.  The first part is the root with the first folder, so that
is a path on another drive or under another of the root's folders, and any path when the folder is `/`.  The folder's
own path becomes the empty path.  Neither path is collapsed, so a `.` or `..` in one is taken as a name (FullPath takes
them out first).

- `szDirectory`: the full path of the folder, with or without a separator at its end.

### [`CFileUtil::CurrentDirectory`]

Appends the process's current folder to pszDest, with no separator at its end unless it is a root folder.

- Returns: false, with nothing appended, if the folder can't be read, or there is no memory for it.

### [`CFileUtil::HomeDirectory`]

Appends the user's home folder to pszDest: the `HOME` environment variable on Linux, `USERPROFILE` on Windows.

- Returns: false, with nothing appended, if it isn't known or there is no memory for it; always under Libc65.

### [`CFileUtil::DesktopDirectory`]

Appends the user's desktop folder to pszDest: where Windows says it is, and on Linux the folder `Desktop` in the
home folder if there is one.

- Returns: false, with nothing appended, if there is none; always under Libc65.

### [`CFileUtil::FindRootDirectories`]

Adds the root folders to paszRoots: `/` on Linux, and on Windows every drive's root (`C:\`), in letter order,
whether or not the drive has anything in it.  Under Libc65 it adds none.  WindowLib's file chooser lists them.

### [`CFileUtil::SplitPath`]

Splits a path, in one of two ways.  Both fix the separators of a copy first.

SplitPath(szPathName, pszDestFilename, pszDestDirectory) appends what follows the last separator to pszDestFilename
and what comes before it to pszDestDirectory, with no separator at its end unless it is the root: `/file` gives the
name `file` and the folder `/`.  A Windows drive's root loses its separator: `C:\file` gives the folder `C:`.  A path
with no separator is all file name.

SplitPath(szPathName, paszComponents) adds each part of the path between separators to paszComponents.  For an
absolute path the first component is the root with the first folder: `/usr/lib/x` gives `/usr`, `lib` and `x`.
TouchDir makes its folders from this.

### [`CFileUtil::GetFileName`]

Appends the file name of szPathName to pszDest: what follows its last separator, or all of it if it has none.  It
appends nothing for a path that is NULL, empty or ends with a separator.

### [`CFileUtil::RemoveExtension`]

Cuts the path in pszPathName at the dot before its extension (FindExtension), if it has one.  A name that starts
with its only dot is all extension: `.hidden` becomes the empty path.

### [`CFileUtil::FindExtension`]

Finds the dot before a path's extension: the last dot in the path, unless a separator comes after it.

- Returns: the dot's place in the path, from 0, or [`ARRAY_ELEMENT_NOT_FOUND`] if the file's name has no dot.

### [`CFileUtil::AppendToPath`]

Appends szItem to the path in pszPathName, with a separator between them unless the path is empty or ends with one.
A NULL or empty item appends nothing.  A separator at the start of the item isn't taken off.

- Returns: false, with the path as it was, if there is no memory for the whole of it.

### [`CFileUtil::PrependToPath`]

Puts szItem and a separator before the path in pszPathName, after the path's drive letter and first separator if it
has them: `/usr/lib` with `x` becomes `/x/usr/lib`.  A NULL or empty item changes nothing.

### [`CFileUtil::RemoveLastFromPath`]

Cuts the path in pszPathName at its last separator, which takes off its last part: `/usr/lib` becomes `/usr`.  A
root keeps its separator (`/usr` becomes `/`), and a relative path with no separator becomes empty.  A path that
ends with a separator only loses that.

### [`CFileUtil::RemovePath`]

Leaves the path in pszPathName as its file name alone: it removes everything up to and including the last
separator.  A path that is NULL, empty or without a separator is left as it is.

### [`CFileUtil::IsExtension`]

Whether the extension of szFilename is szExtension, which is given without its dot.  The whole extension is compared.

- `bIgnoreCase`: compare without regard to letters' case.
- Returns: for a name with no extension, whether szExtension is empty or NULL.

### [`CFileUtil::IsRootDirectory`]

Whether szPathName is a root folder: its full path (FullPath) has one separator, at its end, as `/` and `C:\` have.
RemoveDir refuses such a path.  An empty path is the current folder, so isn't a root folder unless that is.  It returns
false too if there is no memory for the full path; RemoveDir finds that out for itself.

### [`CFileUtil::FindFilesWithNameContaining`]

Adds to paszFiles the full path of each file in the folder szPathName whose name, without its extension, contains
szFilename, letters' case ignored.

- `bIncludeSubDirs`: look in the folder's sub-folders too, each before the folder's own files.
- `bHidden`: include hidden files, and look in hidden sub-folders.

### [`CFileUtil::FindFilesWithExtension`]

Adds to paszFiles the full path of each file in the folder szPathName with the extension szExtension, which is given
without its dot and compared with letters' case regarded.

The whole extension is compared (IsFindMatch), and the empty extension finds the files that have none.

- `bIncludeSubDirs`: look in the folder's sub-folders too, each before the folder's own files.
- `bHidden`: include hidden files, and look in hidden sub-folders.

### [`CFileUtil::FindAllDirectories`]

Adds to paszFiles the full path of each folder in the folder szPathName, not those inside them.  `.` and `..` aren't
among them.

- `bHidden`: include hidden folders.

### [`CFileUtil::FindAllFiles`]

Adds to paszFiles the full path of every file in the folder szPathName.

- `bIncludeSubDirs`: look in the folder's sub-folders too, each before the folder's own files.
- `bHidden`: include hidden files, and look in hidden sub-folders.
- Returns: false if the folder couldn't be listed, or there was no memory for the path of something in it.  A sub-folder
  that couldn't be listed isn't told.

### [`CFileUtil::MakeNameFromDirectory`]

Makes the name a file has within a folder: it initialises pszName with the file's full path, removes from its start
as many characters as the folder's full path has, and a separator after them, and makes the separators that are
left `/`.  `dir/sub/f.txt` in `dir` is `sub/f.txt`.  [`CFileSystem::ReadDirectory`] and
[`CPackFiles::AddDirectory`] name the files they find with it.

It doesn't check that the file is in the folder: for one that isn't, it still removes that many characters and
what is left means nothing.

- `pszName`: the result.  It is initialised here, so it must not be initialised before; the caller kills it, whatever
  is returned.
- Returns: false if there is no memory for the paths; pszName is then empty.

### [`CFileUtil::FixSeparators`]

Changes every one of the other platform's separators ([`OTHER_OS_FILE_SEPARATOR`]) in pszPathName into this
platform's.  On Linux that is every backslash, which a file's name may have there.

### [`CFileUtil::InitPath`]

Initialises pszDest with the path szPathName, for the caller to kill whatever is returned.  A string whose text there is
no memory for is empty, which as a path is the current folder, so what removes or writes files makes its paths with this
and InitPathIn, and does nothing with one that wasn't made.

- Returns: false if there is no memory for it; true for a NULL or empty path, which gives an empty one.

### [`CFileUtil::InitPathIn`]

Initialises pszDest with the path of szName in the folder szDirectory (AppendToPath), for the caller to kill whatever is
returned.

- Returns: false if there is no memory for the whole of it.

### [`CFileUtil::AddPath`]

Adds a copy of pszPathName to paszPaths, for FindFiles.

- Returns: false, with nothing added, if there is no memory for the whole of it.

### [`CFileUtil::InitFilenameWithEnd`]

Initialises pszDest with szFilename and szEnd after it, for the caller to kill whatever is returned: the name of the
file WritePrivate writes first, which without its end would be the file it is to replace.

- Returns: false if there is no memory for the whole of it.

### [`CFileUtil::IsRootPath`]

Whether pszPathName, which must be a full path (FullPath), is a root folder's: it has one separator, at its end.
IsRootDirectory makes the full path first.

### [`CFileUtil::RecurseRemoveDir`]

Removes what is in the folder szPathName and then the folder: each sub-folder with RemoveDir, whose result it
doesn't keep, and each file or symbolic link by unlinking it.  If szPathName is a symbolic link to a folder, or to
nothing, it unlinks only that.  It is RemoveDir's work on Linux and under Libc65, where the host does it in one call.
The Windows source doesn't define it: RemoveDir does the work itself there.

- Returns: what RemoveDir returns: on Linux, false if a file couldn't be deleted, there was no memory for a path, or the
  folder couldn't be opened for a reason other than its not being there, or a link couldn't be unlinked or is to a file.

### [`CFileUtil::RecurseCopyDir`]

Copies each thing in the folder szSource into the folder szDest, which exists, with CopyDirEntry, stopping at the
first that fails.

- Returns: false if szSource couldn't be listed or something couldn't be copied, each with an error logged, or there was
  no memory for a path.

### [`CFileUtil::CopyDirEntry`]

Copies one thing in a folder being copied: a file with Copy, or a folder by making szDest (MakeDir) and copying into
it (RecurseCopyDir).

- `bDirectory`: szSource is a folder.
- Returns: false, with an error logged, if the folder couldn't be made or the file couldn't be copied.

### [`CFileUtil::FindFiles`]

Lists the folder szPathName and adds to paszFiles the full path of each entry that matches (IsFindMatch).  It is
what every finder calls, and each platform has its own.  The entries come in the order NTFS lists them, names
compared upper cased: Windows gives them so, and Linux sorts them with [`CompareFileNamesNTFS`].  Under the HCP65's
kernal they come in the order the card's folder holds them.  `.` and `..` are never added.

A hidden entry is one with the hidden attribute on Windows, and one whose name starts with a dot on Linux and under
Libc65.  On Linux an entry that can't be examined, such as a broken symbolic link, is listed as a file.

- `bDirectories`: add the folders, not the files.
- `szInName`: text the name must contain, or NULL.
- `szExtension`: the extension a file must have, or NULL.
- `bHidden`: include hidden entries.
- Returns: false if the folder couldn't be listed, or there was no memory for the path of an entry, which isn't added.

### [`CFileUtil::IsFindMatch`]

Whether a folder's entry named szName is one FindFiles wants.

- A folder is wanted only when folders are asked for, and a file only when files are.
- If szExtension isn't NULL, a file's extension must be it, letters' case regarded.  A file with no extension matches
  only the empty szExtension.
- If szInName isn't NULL, the name without its extension must contain it, letters' case ignored.

- `bDirectory`: the entry is a folder.
- `bDirectories`: folders are wanted, not files.

### [`CFileUtil::RecurseFindFiles`]

Finds the files of the folder szPathName and of every folder under it: it lists the folder's sub-folders
(FindFiles), calls itself for each, then adds the folder's own matching files.  So a sub-folder's files come before
its parent's.  A hidden sub-folder is not looked in unless bHidden.

- Returns: false if the folder couldn't be listed whole (FindFiles).  What it returned for the sub-folders isn't kept.

### [`CFileUtil::FindFirstSeparator`]

Finds the first separator in a path.

- Returns: its place in the path, from 0, or [`ARRAY_ELEMENT_NOT_FOUND`] if the path has none.

### [`CFileUtil::FindLastSeparator`]

Finds the last separator in a path.

- Returns: its place in the path, from 0, or [`ARRAY_ELEMENT_NOT_FOUND`] if the path has none.

### [`CFileUtil::RemoveLastSeparator`]

Removes the last character of the path in pszPathName if it is a separator.

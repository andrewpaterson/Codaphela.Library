## [`CRecentFiles`]

The files an app opened last, latest first, kept in a file of the user's.  Each file is on the list once, as a full
path.  Paths are compared without regard to case on every system, so on Linux two paths that differ only in case are
taken as the same file.  At most a set number are kept (RECENT_FILES_DEFAULT, 10, unless Init is given another), and
the oldest is dropped.  The list also keeps the file that was open when the app was closed, so that the app can open
it again when it starts.

The HCP65 IDE ([`CIDESolutions`]), LogiCim ([`CLogicimSettings`]) and HCP65-Sculpt ([`CSculptFiles`]) each keep one:

- Their File menus list it (NumFiles, GetFile).
- They call Add when a file is opened, and Remove when one fails to open because it isn't there any more.
- They Read it from the user's file when they start and Write it back each time it changes.
- The IDE also keeps the solution open when it closes (SetOpen) and opens it again on the next start (GetOpen).

The file Write writes, which Read reads:

```xml
<RecentFiles Open="/home/user/Projects/Kernal/HCP65Kernal.hcp65workspace">
	<File Path="/home/user/Projects/ModPlay/HCP65ModPlay.sln"/>
</RecentFiles>
```

### [`CRecentFiles::maszFiles`]

The files, as full paths, the latest first.

### [`CRecentFiles::muiMaxFiles`]

The most files kept.  Add drops the oldest past it, and Read stops at it.

### [`CRecentFiles::mszOpen`]

The file that was open when the app was closed, or "" for none.  SetOpen sets it, Read reads it and Write writes it.

### [`CRecentFiles::Init`]

Initialises the list empty, with no open file, to keep at most uiMaxFiles files.

### [`CRecentFiles::Kill`]

Frees the list and the open file's name.

### [`CRecentFiles::Add`]

Makes szFile the latest: puts its full path first and takes it out of anywhere else in the list.  If that makes the
list longer than the most kept, the oldest file is dropped.

- `szFile`: a path, made full against the current directory ([`CFileUtil::FullPath`]).

### [`CRecentFiles::Remove`]

Takes szFile off the list, finding it as Find does.

- Returns: false if it wasn't on the list.

### [`CRecentFiles::Clear`]

Empties the list.  It leaves the open file as it was; Read clears both.

### [`CRecentFiles::Find`]

Finds szFile in the list, however the path to it is written and whatever its case.

- Returns: its index, 0 being the latest, or MAX_SIZE if it isn't on the list.

### [`CRecentFiles::NumFiles`]

How many files are on the list.

### [`CRecentFiles::GetFile`]

Returns the file at uiIndex, 0 being the latest, or NULL past the end of the list.

### [`CRecentFiles::SetOpen`]

Sets the file that was open when the app was closed; NULL or "" for none.  It keeps szFile as given, without making
it a full path.

### [`CRecentFiles::GetOpen`]

Returns the file that was open when the app was closed, or "" if there was none.

### [`CRecentFiles::Read`]

Reads the list and the open file from szFile, as Write wrote them, in place of those held.  It skips a path that is
empty or already on the list, and stops at the most kept.  It clears the list and the open file first, so after a
failure both are empty.

- Returns: false if szFile isn't there, or isn't an XML file whose root is RecentFiles.

### [`CRecentFiles::Write`]

Writes the list and the open file to szFile, making its directory first if it isn't there.

- Returns: false if the file couldn't be written.

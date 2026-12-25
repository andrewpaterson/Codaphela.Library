## [`CIndexTreeHelper`]

Builds the primary and backup directory names a CDurableFileController is given.  Despite its name it has nothing to
do with index trees: it joins a working directory and two subdirectory names into the two paths that
[`CDurableFileController::Init`] takes, and can delete the working directory before and after.  It makes no
directories itself.

Its callers make one on the stack, Init it, hand its two paths to a controller and Kill it:

- [`CCodabase`] and [`CSequence`] use `Primary` and `Backup` under the directory they are given, which is how a
  Codabase directory gets its two halves.
- [`CIndexTreeWriter::Write`] gives no subdirectories, so its controller writes straight into the directory with no
  backup.
- Most of TestBaseLib's tests that use it, of the index trees and indexed files, pass true to Init and Kill, so each
  starts from an empty directory and leaves nothing behind.

### [`CIndexTreeHelper::mszWorkingDirectory`]

The working directory as Init was given it.  RemoveWorkingDirectory deletes it, and so does Kill when asked to.

### [`CIndexTreeHelper::mszDirectory`]

The primary directory: the working directory with the primary name appended, or the working directory alone if Init
was given no primary name.  GetPrimaryDirectory returns it.

### [`CIndexTreeHelper::mszRewriteDirectory`]

The backup directory: the working directory with the backup name appended, or empty if Init wasn't given both a
primary and a backup name.  GetBackupDirectory returns it.

### [`CIndexTreeHelper::Init`]

Sets the three directory names, first deleting the working directory and everything in it if asked to.  A backup
directory is made only when both a primary and a backup name are given: with no primary name the backup name is
ignored.

- `szWorkingDirectory`: the directory the other two are in.
- `szPrimary`: the primary directory's name within it, or NULL or "" to use the working directory itself.
- `szBackup`: the backup directory's name within it, or NULL or "" for none.
- `bRemoveWorkingDirectory`: whether to delete the working directory first ([`CFileUtil::RemoveDir`]).
- Returns: false if there is no memory for the whole of a name.  The names aren't to be used then, but Kill is still
  called.

### [`CIndexTreeHelper::Kill`]

Frees the three names, first deleting the working directory and everything in it if asked to.

- `bRemoveWorkingDirectory`: whether to delete the working directory.

### [`CIndexTreeHelper::GetPrimaryDirectory`]

Returns the primary directory's path.

### [`CIndexTreeHelper::GetBackupDirectory`]

Returns the backup directory's path, or NULL if there is none.  A [`CDurableFileController`] given NULL keeps no
backup copy.

### [`CIndexTreeHelper::RemoveWorkingDirectory`]

Deletes the working directory and everything in it, keeping the names.

- Returns: what [`CFileUtil::RemoveDir`] returns: whether the directory was deleted.

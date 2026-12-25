## [`SFileStamp`]

A file's size and when it was last written, to tell whether it changed.  Two stamps of one file read at different
times are compared: if they differ, the file was written, made or deleted in between.  It is cheap to read, one call
to the platform that doesn't open the file, and it doesn't see a file rewritten with the same length within the
platform's time step.

The free function [`ReadFileStamp`] reads a file's stamp, and returns false, with the stamp set as missing, if no
file is there.  [`UpdateFileStamps`] keeps a map of stamps ([`CDirectoryWatcherStamps`]) in step with a list of
files.  A [`CDirectoryWatcher`] keeps the stamp of each file it tracks and compares it when the file is said to
have changed; the HCP65 IDE keeps the stamp of each file it has loaded, to notice one changed outside it.

The time is kept as finely as the platform keeps it, not as the whole seconds of `#!text stat`'s older field: a file
saved twice in one second has two stamps.

### [`SFileStamp::iSize`]

The file's length in bytes, or [`FILE_STAMP_MISSING`] (-1) if there is no file.

### [`SFileStamp::iWritten`]

When the file was last written, in the platform's own steps from its own start of time: nanoseconds on Linux
(`st_mtim`), and steps of 100 nanoseconds on Windows (`FILETIME`).  The two platforms also count from different years,
so it is only compared with another stamp read on the same machine, never shown.  It is 0 for a missing file.

### [`SFileStamp::Init`]

Sets the stamp to that of a missing file: the size [`FILE_STAMP_MISSING`] and the time 0.

### [`SFileStamp::Equals`]

Whether the stamp has the same size and the same time as psOther: the file is taken not to have changed.  Two
missing stamps are equal.

### [`SFileStamp::Exists`]

Whether the stamp is of a file that was there when it was read.

## [`SDirectoryWatched`]

A folder the thread watches.  A [`CDirectoryWatcher`]'s thread keeps one for each folder the platform is watching
for it, in [`CDirectoryWatcher::mapcWatched`]: the folder's name and whatever the platform needs to go on watching
it.

Only the watcher's thread makes, reads and frees them.  [`CDirectoryWatcher::WatchNative`] allocates one when the
platform agrees to watch a folder, [`CDirectoryWatcher::FindWatched`] finds one by its folder's name, and removing a
folder, or the thread ending, stops the platform's watch ([`CDirectoryWatcher::UnwatchNative`]), frees the name and
frees the struct.

### [`SDirectoryWatched::szDirectory`]

The folder's name, as [`CDirectoryWatcher::Watch`] was given it.  A change the platform reports is a file's name
within the folder, which is joined to this to make the changed path.  [`CDirectoryWatcher::FindWatched`] compares
it exactly, so the same folder written two ways is two folders.

### [`SDirectoryWatched::pvNative`]

The platform's own handle on the watch.  On Linux it is the watch descriptor that `#!text inotify_add_watch`
returned, an integer kept in the pointer.  On Windows it points to a struct of the platform's source file that has
the directory's handle, the read in progress and its buffer.  [`CDirectoryWatcher::UnwatchNative`] sets it to NULL.

## [`CDirectoryWatcher`]

Watches folders for their files changing, on a thread of its own.  A file written, made, deleted or renamed in a
watched folder is a changed path: the folder's name, as it was given, joined to the file's name.  The folder's own
files are watched, not those in its sub-folders, though a sub-folder made, deleted or renamed in it is a changed
path too.  The thread keeps the changed paths, each once, until TakeChanges hands them over, so whoever uses the
watcher asks when it suits it: the HCP65 IDE, its user outside the tests, asks on its window's tick.

A changed path is only a hint that something happened to it.  A file written twice in a moment is told once, and one
written and put back is told though it is as it was.  The user reads the file's stamp ([`SFileStamp`]) to know what
happened.  Paths are told apart as file names are ([`SHashOfFileName`]): letters' case and which slash separates
are ignored, on Linux too, where two such names can be two files.

It is driven in this order:

1. Init, which starts the thread.  If it returns false nothing is watched, every other call does nothing, and Kill
   is still to be called.
2. Watch and Unwatch say which folders, and Track which files' stamps the thread keeps.
3. TakeChanges, as often as wanted, takes the changed paths and says whether changes were lost.
4. CompareTracked asks for every tracked file to be looked at again.
5. Kill stops the thread and lets every folder go.

The tracked files are those the user holds.  The thread reads each one's stamp when it is first tracked, and again
when the file is told changed.  CompareTracked has the thread read them all again and tell those whose stamps
differ.  It is the backstop for whatever wasn't told (a window made active after a while away), and the thread does
it so that the user's thread isn't held up by thousands of calls to the file system.

Changes can be lost: the platform's queue of them overflows, as when a checkout writes thousands of files at once,
or a folder couldn't be watched, or a watched folder was itself deleted.  The thread then compares the tracked files by
itself, and TakeChanges says that changes were lost.  A folder that was deleted isn't watched any more: when it is made
again, Watch watches it again.

The platform's part is `#!text ReadDirectoryChangesW` on Windows, a directory handle for each folder with their
reads completing to one I/O completion port, and inotify on Linux ([`DirectoryWatcher_Windows.cpp`],
[`DirectoryWatcher_Linux.cpp`]).  The class isn't built for the HCP65, which has neither: its sources compile to
nothing there.

Two threads use an object.  Init, Kill, Watch, Unwatch, Track, CompareTracked, TakeChanges and the counts are called
from one thread, the user's.  They leave requests under the mutex and wake the watcher's thread, which makes every
call to the platform about the folders: on Windows a read of a folder is cancelled when the thread that issued it
ends, so one thread issues them all.  What was asked for has therefore not happened when the call returns:
NumWatched, NumTracked and NumCompares say when it has.

What isn't done:

- If the platform's wait fails, the thread ends.  TakeChanges says once that changes were lost, IsRunning returns
  false, and later requests are never carried out.
- On Linux one folder watched under two spellings of its name has one watch from the platform: its changes are told
  under the spelling watched first, and Unwatch of either ends the watch for both, which counts as lost changes.
- A tracked file's stamp is read again when the file is told changed only if the tracked path is the watched
  folder's name joined to the file's name, letters' case and slashes aside.  A file tracked by another spelling of
  its path is told again by the next compare.

### [`CDirectoryWatcher::mcMutex`]

The mutex over what both threads use: the requests, the changed paths, the lost and stop flags and the counts.  The
thread's own fields (mapcWatched, mcTracked) aren't under it.

### [`CDirectoryWatcher::mcThread`]

The watcher's thread, which runs Run.  Init starts it and Kill joins it.

### [`CDirectoryWatcher::mpvNative`]

The platform's own: a struct of the platform's source file with, on Windows, the completion port, and on Linux, the
inotify descriptor and the event descriptor that wakes the thread.  StartNative allocates it before the thread
starts and StopNative frees it after the thread is joined; the thread only reads it.

### [`CDirectoryWatcher::mbRunning`]

Whether Init started the thread.  It is the user's thread's: Watch, Unwatch, Track, CompareTracked, TakeChanges,
IsRunning and Kill look at it first, and Kill clears it.  NumWatched, NumTracked and NumCompares don't, so they mustn't
be called after Kill, which has killed the mutex they lock.  The thread ending by itself doesn't clear it.

### [`CDirectoryWatcher::mapcWatched`]

The folders the platform is watching, an [`SDirectoryWatched`] each.  It is the thread's own: AddWatched and
RemoveWatched change it, WaitNative takes out one that went away (RemoveWatched), and Run empties it as the thread
ends.

### [`CDirectoryWatcher::mcTracked`]

The tracked files and the stamp the thread last read for each, a map from path to [`SFileStamp`].  It is the
thread's own.

### [`CDirectoryWatcher::maszToWatch`]

The folders Watch asked for that the thread hasn't taken yet.

### [`CDirectoryWatcher::maszToUnwatch`]

The folders Unwatch asked to stop watching that the thread hasn't taken yet.

### [`CDirectoryWatcher::maszToTrack`]

The files of the last Track, while mbTrackAsked is set: the whole list to track, not what to add.

### [`CDirectoryWatcher::mbTrackAsked`]

Whether Track was called since the thread last took the requests.

### [`CDirectoryWatcher::mbCompareAsked`]

Whether a compare of the tracked files is wanted: CompareTracked sets it, and so does Lost.  TakeRequests clears it.

### [`CDirectoryWatcher::mcChanged`]

The changed paths not yet taken, each once.  Changed and CompareFiles add to it and TakeChanges empties it.

### [`CDirectoryWatcher::mbLost`]

Whether changes were lost since the last TakeChanges, which clears it.

### [`CDirectoryWatcher::mbStop`]

Whether the thread is to stop.  Kill sets it; TakeRequests returns false once it is set.

### [`CDirectoryWatcher::mbFailed`]

Whether the thread's wait failed (WaitNative) and the thread has ended by itself.  Init clears it.

### [`CDirectoryWatcher::muiBufferSize`]

How many bytes of notifications Windows keeps for each folder between two reads; past that they are lost.  Init
sets it, 64KB unless given.  It is an [`lsize`] because 64KB is more than a 16 bit size holds.  Linux doesn't use
it.

### [`CDirectoryWatcher::muiWatched`]

How many folders the thread watches, copied from mapcWatched under the mutex each time the thread has carried out
its requests, for NumWatched.

### [`CDirectoryWatcher::muiTracked`]

How many files the thread tracks, copied as muiWatched is, for NumTracked.

### [`CDirectoryWatcher::muiCompares`]

How many compares the thread has finished, for NumCompares.  The thread doesn't count one if another was asked for while
it was made.

### [`CDirectoryWatcher::Init`]

Initialises every field, starts the platform's part (StartNative) and starts the thread.  Init() gives each folder
a notification buffer of 64KB; Init(uiBufferSize) one of that many bytes, which a test makes small to lose changes.

- Returns: false if the platform's part or the thread couldn't be started.  Kill is still to be called.

### [`CDirectoryWatcher::Kill`]

Stops the thread, if Init started it: it sets the stop flag, wakes the thread, waits for it to end, which lets
every folder go, and frees the platform's part (StopNative).  Then it frees the requests, the changed paths not
taken, the tracked files and the mutex.

### [`CDirectoryWatcher::Watch`]

Asks for the files in the folder szDirectory to be watched from now on: it takes the folder out of the folders to
stop watching, adds it to those to watch, and wakes the thread.  The thread watches it later (AddWatched); a folder
already watched is left as it is, and one that can't be watched counts as lost changes.

### [`CDirectoryWatcher::Unwatch`]

Asks for the folder szDirectory to be watched no more: it takes the folder out of the folders to watch, adds it to
those to stop, and wakes the thread.  The name must be spelled as it was for Watch.  Changed paths already kept
stay until taken.

### [`CDirectoryWatcher::Track`]

Asks for paszFiles to be the tracked files from now on, in place of those before: it copies the list, sets
mbTrackAsked and wakes the thread.  The thread then keeps the stamp it has for a file tracked before, forgets a file
no longer in the list, and reads the stamp of a new one as it is then (TrackFiles).

### [`CDirectoryWatcher::CompareTracked`]

Asks the thread to read every tracked file's stamp again and tell each that differs as a changed path.  It returns
at once: NumCompares says when a compare has finished.

### [`CDirectoryWatcher::TakeChanges`]

Adds the paths changed since the last call to paszDest, each once, and empties the kept set.

- `paszDest`: an initialised array the paths are added to.
- `pbLost`: if not NULL, set to whether changes were lost since the last call; the tracked files have then been
  compared by the thread, or are being.
- Returns: false if no path changed and nothing was lost, or the thread was never started.

### [`CDirectoryWatcher::NumWatched`]

How many folders the thread watches now, those deleted since not counted.  A folder asked for is counted once the
thread has watched it, so a caller waits on this to know a Watch has taken effect.

### [`CDirectoryWatcher::NumTracked`]

How many files the thread tracks now: the count of the last Track, once the thread has carried it out.

### [`CDirectoryWatcher::NumCompares`]

How many compares the thread has finished since Init.  A caller notes it, calls CompareTracked, and knows that its
compare is made when it has gone up.  A compare that another was asked for during isn't counted, as it may have read a
file before the caller asked: the one after it is.

### [`CDirectoryWatcher::IsRunning`]

Whether the watcher's thread is running: Init started it, Kill hasn't been called, and its wait hasn't failed.

### [`CDirectoryWatcher::Changed`]

Records that the file szName in the folder szDirectory changed: it joins the two into a path, reads the file's stamp
again if the path is tracked, so that a later compare doesn't tell it a second time, and adds the path to the
changed paths.  It is public for the platform's code to call, on the watcher's thread only.

### [`CDirectoryWatcher::Lost`]

Records that changes were lost: it sets mbLost, for TakeChanges to report, and mbCompareAsked, so that the thread
compares the tracked files before it waits again.  The platform's code and AddWatched call it, on the watcher's
thread.

### [`CDirectoryWatcher::ThreadFunction`]

Calls Run on the watcher pvWatcher: the function the thread is started with.

### [`CDirectoryWatcher::Run`]

Runs the watcher's thread.  Each time round it takes the requests (TakeRequests), stops watching the folders asked
(RemoveWatched), watches those asked (AddWatched), replaces the tracked files if a Track was made (TrackFiles) and
compares them if asked (CompareFiles).  Then it copies the counts for the user, and waits for a folder to change or
to be woken (WaitNative), unless a compare has been asked for meanwhile, which it goes round again to do first.

It ends when TakeRequests says to stop, or when the wait fails, which it records as lost changes.  As it ends it
lets every folder go (UnwatchNative) and frees them.

### [`CDirectoryWatcher::TakeRequests`]

Moves what the user's thread asked for since the last call into the thread's own arrays, under the mutex: the
folders to watch and to stop watching, the files to track if a Track was made, and whether to track and to compare.
It clears the requests.

- Returns: false if the thread is to stop.

### [`CDirectoryWatcher::TrackFiles`]

Makes paszFiles the tracked files, with [`UpdateFileStamps`]: a file tracked before keeps its stamp, one no longer
in the list is forgotten, and a new one's stamp is read.

### [`CDirectoryWatcher::CompareFiles`]

Reads every tracked file's stamp again.  Each file whose stamp isn't the one kept gets the new stamp and is added to
the changed paths.

### [`CDirectoryWatcher::FindWatched`]

Finds the watched folder whose name is exactly szDirectory, letters' case regarded.

- `puiIndex`: if not NULL, set to the folder's place in mapcWatched when it is found.
- Returns: the folder, or NULL if it isn't watched.

### [`CDirectoryWatcher::AddWatched`]

Watches the folder szDirectory, unless it is watched already: it asks the platform (WatchNative) and adds what that
returns to mapcWatched.  If the folder can't be watched, as when it isn't there, it calls Lost, so the tracked files
are compared.

### [`CDirectoryWatcher::RemoveWatched`]

Stops watching the folder szDirectory, if it is watched: it takes it out of mapcWatched, has the platform let it go
(UnwatchNative) and frees it.

### [`CDirectoryWatcher::StartNative`]

Makes the platform's part before the thread starts, and sets mpvNative to it: on Windows an I/O completion port, on
Linux an inotify descriptor and an event descriptor to wake the thread with.

- Returns: false if the platform wouldn't make them.

### [`CDirectoryWatcher::StopNative`]

Closes and frees the platform's part, after the thread has ended.  On Windows it first waits for the reads still
pending on folders let go to complete, cancelled, and frees their memory; a read that doesn't complete within a
second isn't waited for, and its memory is left.

### [`CDirectoryWatcher::WakeNative`]

Wakes the thread from WaitNative so that it looks at its requests: it posts an empty completion to the port on
Windows, and writes to the event descriptor on Linux.  The user's thread calls it.

### [`CDirectoryWatcher::WaitNative`]

Waits, on the watcher's thread, for a watched folder to change or for WakeNative, then tells what the platform
reported: each file named is given to Changed, with its folder's name, and an overflow of the platform's queue or
buffer is given to Lost.  A watched folder that went away is taken out of the folders watched (RemoveWatched) and
counts as lost changes.

On Windows one folder's read is handled a call, and the folder is then read again; one that can't be read again is
taken to have gone away.  On Linux every event waiting is read.  An event there is a file
made, deleted, written, closed after writing, moved in or out, or with its attributes changed.

- Returns: false if the platform's wait itself failed, which ends the thread.

### [`CDirectoryWatcher::WatchNative`]

Asks the platform to watch the folder szDirectory and allocates the [`SDirectoryWatched`] for it.  On Windows it
opens the folder, ties it to the completion port, allocates its buffer of muiBufferSize bytes and issues the first
read.  On Linux it adds an inotify watch, which only a folder can have.

- Returns: the folder's struct, which the caller keeps and frees; NULL if the folder couldn't be watched.

### [`CDirectoryWatcher::UnwatchNative`]

Has the platform stop watching the folder psWatched, and sets its pvNative to NULL.  On Linux it removes the inotify
watch.  On Windows it closes the folder's handle, which completes the read in progress, cancelled; the read's
memory is freed when that completion arrives (WaitNative or StopNative), so that Windows never writes into freed
memory.  The caller frees psWatched itself.

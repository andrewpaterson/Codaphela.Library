## [`CDataConnection`]

Reading and writing objects by index or name.  It is a [`CDataReader`] with the functions that change records: Add,
Set, Put and Remove, and Flush and CommitSoFar to get them to the disk.  [`CObjects`] is given one
([`ObjectsInit(CDataConnection*, CSequenceConnection*)`]) and writes each object to it as one record, so the object
system doesn't know whether it has a store, a transaction or a stack of stores.

BaseLib has three classes that implement it:

- [`CCodabase`], whose writes go through its direct session and fail without one.
- [`CWriteTransaction`], which keeps its writes to itself until it commits.
- [`CLayeredConnection`], which writes to the top store of a stack.

StandardLib's [`CEvolverFile`] is another: it holds a store's records in memory while they are evolved.

The three ways to write differ in what must be there already:

| | The record exists | It doesn't |
|---|---|---|
| Add | fails | adds it |
| Set | changes its bytes | fails |
| Put | changes its bytes | adds it |

A record's name is given when it is added and can't be changed after: there is no rename.  A name belongs to one
record, so adding a second record with a name in use fails.

The connection hands out no indices.  A caller takes a new record's index from a sequence
([`CSequenceConnection`]).

### [`CDataConnection::Add`]

Adds a record that isn't there yet, of index oi, with a copy of uiDataSize bytes from pvData.  The forms with a name
(szName or pszName) name it too.

- Returns: false if a record of that index exists, if the name is in use, or if there are no bytes to add.

### [`CDataConnection::Set`]

Changes the bytes of a record that exists, found by its index (oi) or by its name (szName or pszName).  Its name
stays.  The forms without uiDataSize keep the record's length and read that many bytes from pvData.

- Returns: false if there is no such record.

### [`CDataConnection::Put`]

Writes the record of index oi whether it exists or not: it changes its bytes if it does and adds it if it doesn't.

The forms with a name add a new record under that name, or change the record that has both that index and that name.
They don't name a record that exists without one, and fail if the name is another record's.

- Returns: false if the index and the name don't belong together, or the write fails.

### [`CDataConnection::Remove`]

Removes a record, found by its index (oi) or by its name (szName or pszName), and its name with it.

- Returns: false if there is no such record.

### [`CDataConnection::Flush`]

Writes what the connection's caches hold that hasn't been written.  What that covers is each implementation's: a
transaction has nothing to flush, and a Codabase flushes its store's caches but not its session's writes.

- `bClearCache`: passed down to the store's data cache.
- Returns: false if a write failed.

### [`CDataConnection::CommitSoFar`]

Commits what has been written so far, as far as the connection commits, and goes on taking writes.
[`CObjects::CommitSoFar`] calls it after flushing its objects, which is how an evolution commits a long run of writes
in batches.

- Returns: false if the commit failed.

### [`CDataConnection::StartCommit`]

Commits what has been written so far, as CommitSoFar does, but a connection that can writes it on another thread and
returns before it is on the disk.  What is written and read meanwhile is as if it were done.  This one calls
CommitSoFar.  [`CObjects::Checkpoint`] calls it.

- Returns: false if it couldn't be started, or if the one before it failed.

### [`CDataConnection::CommitProgress`]

Returns how far the commit StartCommit started is:

- CP_None: whatever was started is durable, or nothing was.
- CP_UnderWay: it is still being written.
- CP_Failed: it wasn't made, and no later one can be until the store is killed and made again.

This one returns CP_None, as its StartCommit has committed when it returns.

### [`CDataConnection::UncommittedBytes`]

Returns how many bytes of changes wait in memory for a commit, 0 if none do.  [`CObjects::Checkpoint`] asks on every
call, to commit before they grow past its limit.

### [`CDataConnection::SetWorldState`]

Tells the connection what it has been given since its last commit ([`EWorldState`]):

- [`WS_Whole`]: every change made so far.  It may be committed.  A connection whose user never says is taken to have
  this.
- [`WS_Partial`]: some of the changes.  Objects were saved as they were freed, or were destroyed, and the changes that
  belong with theirs are still in memory.
- [`WS_Discarded`]: some of the changes, and the rest were thrown away ([`ObjectsDiscard`]).

[`CObjects`] calls it, because only it knows which changes are still in memory.  This one does nothing.

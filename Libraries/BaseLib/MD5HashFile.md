## [`CMD5HashFile`]

A file that passes reads and writes to another and hashes them with MD5.  It wraps a [`CAbstractFile`] and is one
itself: each Read and Write is passed on to the wrapped file, and the bytes that went through are added to an MD5
hash ([`SMD5Context`], [`BaseLib/MD5.h`]).  It is the only [`CHashFile`].  [`CChunkFile::InitHashed`] makes one
through the helper [`MD5HashFile`], and [`CHashFile`] says how CChunkFile hashes each chunk with it; TestMD5File
initialises one on the stack around a memory file and checks its digest after Close.

The helper makes one with NewMalloc, initialises it around the file and marks it for its holder to free
([`CAbstractFile::mbBasicFileMustFree`]), so the CFileBasic that CChunkFile is frees it at Kill, and it frees the file
it wraps if a helper made that one too.  One initialised without the helper isn't marked, and its owner kills it.
Its header warns against wrapping another hash file.

A hash starts again by itself: when the file is opened, at every Seek, and when a Read follows a Write or a Write a
Read.  Each is switched by a flag (mbResetMD5OnSeek, mbResetMD5OnOperationChange), but Init sets both and nothing
clears them.  So a hash covers the bytes read or written since the last of those, or since StartHashing or
CopyContextFromSource, until StopHashing finishes it.

Read and Write add to the hash even after StopHashing has finished it.  That doesn't change the digest StopHashing
made, which only another StopHashing would replace, and StopHashing does nothing until a hash is started again.

### [`CMD5HashFile::mpcFile`]

The file wrapped, which Init sets.  Every call is passed on to it, and Kill frees it if a helper made it.

### [`CMD5HashFile::msMD5Context`]

The hash's state, and once StopHashing has finished it, its 16 byte digest.  StartHashing starts it again, Read and
Write add to it, CopyContextToDest and CopyContextFromSource copy it out and in, and CopyDigestToDest and Dump read
its digest.

### [`CMD5HashFile::mbResetMD5OnSeek`]

Whether Seek starts a new hash.  Init sets it true and nothing changes it.

### [`CMD5HashFile::mbResetMD5OnOperationChange`]

Whether a Read after a Write, or a Write after a Read, starts a new hash.  Init sets it true and nothing changes it.

### [`CMD5HashFile::mbHashing`]

Whether a hash is going and not yet finished.  StartHashing sets it, StopHashing clears it as it finishes the hash,
and Open clears it if the file doesn't open.  Only StopHashing reads it: Read and Write hash whether it is set or not.

### [`CMD5HashFile::meLastOp`]

Whether a Read or a Write came last ([`ELastMD5Operation`]), or neither since Init or ResetHash.  Read and Write set
it, and read it to start a new hash when the other kind came last.

### [`CMD5HashFile::Init`]

Initialises it around pcFile: not hashing, the hash state started, no Read or Write yet, and a new hash started at
every Seek and change between reading and writing.  Its digest isn't cleared, so CopyDigestToDest before the first
StopHashing gives whatever its bytes held.

- `pcFile`: the file to wrap.  The header warns against giving it another hash file.

### [`CMD5HashFile::Kill`]

Frees the wrapped file if a helper made it, and forgets it.  It doesn't close it, and it reads the wrapped file's flag
without checking that there is one, so it crashes on a CMD5HashFile initialised around NULL.

### [`CMD5HashFile::Open`]

Opens the wrapped file in eFileMode and starts a new hash if it opened.

- Returns: whether the wrapped file opened.

### [`CMD5HashFile::Close`]

Finishes the hash (StopHashing), then closes the wrapped file.  The digest stays, for CopyDigestToDest after it.

- Returns: whether the wrapped file closed.

### [`CMD5HashFile::Read`]

Reads iCount elements of iSize bytes from the wrapped file into pvBuffer and adds the bytes of the whole elements
read to the hash.  If the last call was a Write, or neither came since Init or ResetHash, it starts a new hash first.

- Returns: how many elements the wrapped file read.

### [`CMD5HashFile::Seek`]

Starts a new hash, then seeks the wrapped file.  [`CChunkFile::WriteChunkEnd`] seeks back to write a chunk's header
and to the end again; the hash it then puts back ([`CMD5HashFile::CopyContextFromSource`]) replaces the ones these
seeks started, so the header and the chunk's index written after it are left out of the hash of the chunk around.

- Returns: whether the wrapped file's seek succeeded.

### [`CMD5HashFile::Write`]

Writes iCount elements of iSize bytes from pvBuffer to the wrapped file and adds the bytes of the whole elements
written to the hash.  If the last call was a Read, or neither came since Init or ResetHash, it starts a new hash
first.

- Returns: how many elements the wrapped file wrote.

### [`CMD5HashFile::Tell`]

Returns the wrapped file's position.

### [`CMD5HashFile::IsOpen`]

Whether the wrapped file is open.

### [`CMD5HashFile::Size`]

Returns the wrapped file's size.

### [`CMD5HashFile::Truncate`]

Logs an error, "Cannot truncate Hash Files.", and truncates nothing.

- Returns: false.

### [`CMD5HashFile::Flush`]

Flushes the wrapped file.

- Returns: whether the wrapped file's flush succeeded.

### [`CMD5HashFile::Delete`]

Deletes the wrapped file, if it isn't open.

- Returns: false if it is open or the wrapped file's Delete failed.

### [`CMD5HashFile::GetFilename`]

Returns the wrapped file's name.

- Returns: NULL if there is no wrapped file, or it has no name.

### [`CMD5HashFile::StopHashing`]

Finishes the hash and keeps its digest, for CopyDigestToDest, if the wrapped file is open and a hash is going.
Otherwise it does nothing, and the digest stays as it was.

### [`CMD5HashFile::StartHashing`]

Starts a new hash, dropping what was hashed before, if the wrapped file is open.  It does nothing while the file is
closed; Open starts one.

### [`CMD5HashFile::ResetHash`]

Starts a new hash, as StartHashing does, and forgets whether a Read or a Write came last, so the next of either
starts a hash again.  [`CChunkFile::WriteClose`] calls it before writing the chunk names.

### [`CMD5HashFile::CopyContextToDest`]

Copies the hash's state into psDestContext, so that it can be put back later with CopyContextFromSource.

### [`CMD5HashFile::CopyContextFromSource`]

Sets the hash's state to the copy in psSourceContext, so that hashing goes on from where that copy was made.  It
doesn't mark a hash as going: [`CChunkFile::WriteChunkEnd`] calls StartHashing just before it, which does.

### [`CMD5HashFile::CopyDigestToDest`]

Copies the 16 byte digest StopHashing last made into pvDest.

### [`CMD5HashFile::Dump`]

Writes the digest StopHashing last made to the debug output ([`CChars::Dump`]), as 32 hexadecimal digits and a new
line.  Nothing calls it.

### [`CMD5HashFile::HashBytes`]

Adds uiBytes bytes from puiBytes to the hash, [`MD5_HASH_PIECE`] of them at a time: [`MD5Update`] counts its bytes in
32 bits, and a Read or a Write, which call this, can be of more.

## [`CHashFile`]

A file that hashes what is read or written through it, as CChunkFile uses.  [`CMD5HashFile`] is the only one: it
wraps another file, passes each Read and Write on to it, and adds the bytes to an MD5 hash.  [`CChunkFile`] calls the
hashing only through this interface, so a program that reads or writes chunk files without hashes
([`CChunkFile::Init`], not [`CChunkFile::InitHashed`]) doesn't link it.

CChunkFile puts a hash in each chunk's header, of the bytes written in that chunk:

- [`CChunkFile::WriteChunkBegin`] copies the hash of the chunk around the new one (CopyContextToDest), then starts a
  new hash for the new chunk.
- [`CChunkFile::WriteChunkEnd`] stops the hash, copies its digest into the chunk's header, and then goes on with the
  saved hash of the chunk around it (CopyContextFromSource).  So a chunk's hash leaves out the chunks inside it.
- [`CChunkFile::WriteClose`] starts the hash again (ResetHash) before it writes the chunk names, and puts that hash,
  of the names, in the file's header.

Reading never checks a hash ([`CChunkFile`] says why).

### [`CHashFile::StopHashing`]

Finishes the hash, so that CopyDigestToDest gives the digest of what was read or written since it was started.
[`CMD5HashFile::StopHashing`] does nothing if its file isn't open or it isn't hashing.

### [`CHashFile::StartHashing`]

Starts a new hash, dropping what was hashed before.  [`CMD5HashFile`] also starts one itself: when its file is opened,
at each Seek, and when a Read follows a Write or a Write follows a Read.

### [`CHashFile::ResetHash`]

Starts a new hash, as StartHashing does.  [`CMD5HashFile::ResetHash`] also forgets whether a read or a write came
last.

### [`CHashFile::CopyContextToDest`]

Copies the hash's state into psDestContext, so that hashing can go on from there later (CopyContextFromSource).

### [`CHashFile::CopyContextFromSource`]

Sets the hash's state to one that CopyContextToDest copied, so that hashing goes on from where that was.

### [`CHashFile::CopyDigestToDest`]

Copies the digest StopHashing made into pvDest: 16 bytes for [`CMD5HashFile`].

## [`CFileReader`]

Typed reads (integers, floats, strings) built on one virtual Read.  A class derived from it says where the bytes
come from by writing Read, and gets every function here.  It is a base of [`CFileIO`], and so of [`CFileBasic`]
(whose Read is its file's), [`CChunkFileFileSystem`] and [`CDurableFile`]; StandardLib's [`CObjectReader`] derives
from it directly.  A class that loads itself takes a `CFileReader*`, so it reads from any of them.  [`CFileWriter`]
is its pair: each function here reads what the function of the same name there wrote.

Each function returns false if its bytes couldn't all be read: the file ended or the read failed.  The macro
[`CheckRead`] is how: it asks Read for one element of the whole size and returns false from the function unless one
came back.  A function that fails may have read some of its bytes, and what it was to fill is then not to be used.

A value is read as its bytes in memory, in the target's own byte order, which is the least significant byte first on
every target BaseLib builds for.  The LittleEndian and BigEndian functions put the bytes in a fixed order whatever
the target, for formats that say which.

A value whose width differs between targets is read at one width, so a file written on one target reads on another:

- A [`size`] or [`lsize`] is four bytes in the file (ReadSize).
- On the W65C816, where an `int` is 16 bits, ReadInt32 and ReadIntArray have overloads that take an `int` and read
  32 bits into it.
- ReadSInt and ReadBool read the target's own `int` and `bool`, so what they read is not the same on every target.

A read of no bytes (ReadData or ReadBits with a length of 0, ReadIntArray with no elements) asks Read for one
element of 0 bytes.  What that returns is the file's own: a [`CMemoryFile`] returns 1, so the read succeeds, and a
[`CDiskFile`] returns 0, so it fails.

### [`CFileReader::ReadData`]

Reads iDataSize bytes into pvData.

- Returns: false unless all of them were read.

### [`CFileReader::ReadStringLength`]

Reads a string's length as [`CFileWriter::WriteString`] wrote it, a size of four bytes (ReadSize): how many
characters follow, the terminating zero counted.  [`CChars::ReadString`] and the other readers that allocate for a
string read the length with this, then the characters with ReadStringChars.  The overload that takes a `size*`
exists only where a size is 16 bits, and fails for a length a size can't hold.

- Returns: false if the length couldn't be read.

### [`CFileReader::ReadStringChars`]

Reads iLength bytes into szString: a string's characters, for a caller that has read the length.  It adds no
terminating zero; the one [`CFileWriter::WriteString`] wrote is among the bytes.

- Returns: false unless all of them were read.

### [`CFileReader::ReadString`]

Reads a string that [`CFileWriter::WriteString`] wrote into szString, a buffer of iMaxLength bytes, and terminates
it.  A string too long for the buffer is cut to iMaxLength less one characters, and the rest of it is read and
dropped, 64 bytes at a time, so the next read starts after the string.

On a [`CDiskFile`] a buffer of one byte fails: there are then no characters to read, and reading none fails there.

- `iMaxLength`: the size of szString in bytes, the terminating zero included.
- Returns: false if iMaxLength is 0, or the length or the characters couldn't be read.

### [`CFileReader::ReadInt8`]

Reads one byte into an [`int8`] or a [`uint8`].

### [`CFileReader::ReadInt16`]

Reads two bytes into an [`int16`] or a [`uint16`], in the target's byte order.

### [`CFileReader::ReadInt32`]

Reads four bytes into an [`int32`] or a [`uint32`], in the target's byte order.

The W65C816 has two more overloads, for an `int16*` and a `uint16*`: an `int` is 16 bits there, and a pointer to one
doesn't convert to a pointer to the 32 bit type.  They read the four bytes and narrow the value, and fail if it
doesn't fit in 16 bits, except that an unsigned value of all ones becomes the 16 bit value of all ones.

- Returns: false if the bytes couldn't be read, or on the W65C816 if the value doesn't fit.

### [`CFileReader::ReadInt64`]

Reads eight bytes into an [`int64`] or a [`uint64`], in the target's byte order.

### [`CFileReader::ReadSInt`]

Reads the target's own `int` or [`uint`]: four bytes on a host, two on the W65C816.  It reads what
[`CFileWriter::WriteSInt`] and [`CFileWriter::WriteInt`] wrote on the same kind of target.  SupportLib's meshes and
materials load their `int`s and enums with it.

### [`CFileReader::ReadSize`]

Reads a size that [`CFileWriter::WriteSize`] wrote: four bytes, sign extended to the width of an [`lsize`].  So all
ones, which is the largest size and the "not found" value of many functions, reads back as all ones on a target
whose sizes are 64 bits.  A size from 2GB up to that, which only a target whose sizes are 32 bits can write, reads
back on a 64 bit target as a value near the top of 64 bits, not as itself.

The overload that takes a `size*` exists only where a size is 16 bits ([`SIZE_IS_LSIZE`] isn't defined).  It reads
the same four bytes, gives [`MAX_SIZE`] for all ones, and fails for any other value a size can't hold.

- Returns: false if the bytes couldn't be read or the value doesn't fit.

### [`CFileReader::ReadSizes`]

Reads iLength sizes into the array pai, each as ReadSize does.  It stops at the first that fails.

### [`CFileReader::ReadFloat`]

Reads a [`float32`], four bytes, or a [`float64`], eight, as its bytes in memory.

### [`CFileReader::ReadChar`]

Reads one byte into a [`char8`].

### [`CFileReader::ReadWChar`]

Reads two bytes into a [`char16`], in the target's byte order.

### [`CFileReader::ReadBool`]

Reads the target's own `bool`, as many bytes as the compiler gives one.

### [`CFileReader::ReadBits`]

Reads iByteLength bytes into pvData, exactly as ReadData does.  [`CArrayBit::Read`] reads its bits with it.

### [`CFileReader::ReadIntArray`]

Reads iLength 32 bit integers into the array pai with one read, in the target's byte order.  The W65C816's overload
for an `int16*` reads each element as ReadInt32 does for an `int`, 32 bits narrowed to 16.

### [`CFileReader::ReadLittleEndianInt16`]

Reads two bytes as a 16 bit integer whose least significant byte comes first, whatever the target's byte order.

### [`CFileReader::ReadLittleEndianInt32`]

Reads four bytes as a 32 bit integer whose least significant byte comes first, whatever the target's byte order.

### [`CFileReader::ReadBigEndianInt16`]

Reads two bytes as a 16 bit integer whose most significant byte comes first, whatever the target's byte order.

### [`CFileReader::ReadBigEndianInt32`]

Reads four bytes as a 32 bit integer whose most significant byte comes first, whatever the target's byte order.

### [`CFileReader::ReadPrimitive`]

Reads `sizeof(M)` bytes into pc, as the value's bytes in memory, for any type M that holds no pointers.  The vectors
load their fields with it ([`SVec3::Load`]).

### [`CFileReader::Read`]

Reads up to iCount elements of iSize bytes into pvDest: the one function a derived class writes, and the one every
function here calls.  It is protected here; [`CFileBasic::Read`] makes it public.

- Returns: how many whole elements were read.

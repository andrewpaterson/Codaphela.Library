## [`CFileWriter`]

Typed writes (integers, floats, strings) built on one virtual Write.  A class derived from it says where the bytes
go by writing Write, and gets every function here.  It is a base of [`CFileIO`], and so of [`CFileBasic`] (whose
Write is its file's), [`CChunkFileFileSystem`] and [`CDurableFile`]; StandardLib's [`CObjectWriter`] derives from it
directly.  A class that saves itself takes a `CFileWriter*`, so it writes to any of them.  [`CFileReader`] is its
pair: each function here writes what the function of the same name there reads.

Each function returns false if its bytes couldn't all be written.  The macro [`CheckWrite`] is how: it asks Write
for one element of the whole size and returns false from the function unless one was written.  A function that fails
may have written some of its bytes.

A value is written as its bytes in memory, in the target's own byte order, which is the least significant byte first
on every target BaseLib builds for.  The LittleEndian and BigEndian functions put the bytes in a fixed order whatever
the target, for formats that say which.

A value whose width differs between targets is written at one width, so a file written on one target reads on
another:

- A [`size`] or [`lsize`] is written as four bytes (WriteSize).
- On the W65C816, where an `int` is 16 bits, WriteInt32 and WriteIntArray have overloads that take an `int` and
  write it as 32 bits.
- WriteInt, WriteSInt and WriteBool write the target's own `int` and `bool`: a file with an `int` written so is two
  bytes shorter on the W65C816 than on a host.

A write of no bytes (WriteData or WriteBits with a length of 0, WriteIntArray with no elements) asks Write for one
element of 0 bytes.  What that returns is the file's own: a [`CMemoryFile`] returns 1, so the write succeeds, and a
[`CDiskFile`] returns 0, so it fails.

### [`CFileWriter::WriteData`]

Writes the iDataSize bytes at pvData.

- Returns: false unless all of them were written.

### [`CFileWriter::WriteString`]

Writes a zero terminated string: its length with the terminating zero counted, as a size of four bytes (WriteSize),
then its characters and the zero.  [`CFileReader::ReadString`] reads it into a buffer; [`CChars::ReadString`] and
others read the length ([`CFileReader::ReadStringLength`]), allocate, and read the characters.  szString must not
be NULL.

- Returns: false if the length or the characters couldn't be written.

### [`CFileWriter::WriteInt`]

Writes the target's own `int` or [`uint`]: four bytes on a host, two on the W65C816.  It writes exactly what WriteSInt
does, and there is no ReadInt: [`CFileReader::ReadSInt`] reads it.  Use WriteInt32 for a value another target is to
read.

### [`CFileWriter::WriteInt8`]

Writes an [`int8`] or a [`uint8`], one byte.

### [`CFileWriter::WriteInt16`]

Writes an [`int16`] or a [`uint16`], two bytes in the target's byte order.

### [`CFileWriter::WriteInt32`]

Writes an [`int32`] or a [`uint32`], four bytes in the target's byte order.

The W65C816 has two more overloads, for an [`int16`] and a [`uint16`]: an `int` is 16 bits there, and without them
a call with an `int` would match neither 32 bit overload better than the other.  They widen the value to 32 bits and
write that, so WriteInt32 of an `int` writes four bytes on every target.

### [`CFileWriter::WriteInt64`]

Writes an [`int64`] or a [`uint64`], eight bytes in the target's byte order.

### [`CFileWriter::WriteSize`]

Writes a size as four bytes, its low 32 bits, so that a file is the same whether sizes are 16, 32 or 64 bits where
it was written.  [`CFileReader::ReadSize`] sign extends the four bytes, so all ones, the largest size, reads back as
the largest size at any width.

Where sizes are 64 bits it writes only a size that would read back as itself: one below 2GB, or one in the top 2GB
of the 64 bit range (all ones among them).  Any other returns false and nothing is written.  Where sizes are 32 bits
every size is written, and one of 2GB or more reads back wrong where sizes are 64 bits.

The overload that takes a [`size`] exists only where a size is 16 bits ([`SIZE_IS_LSIZE`] isn't defined).  It writes
[`MAX_SIZE`] as all ones in 32 bits, so that it reads back as the largest size everywhere, and any other value
widened.

- Returns: false if the size can't be written in four bytes, or the write failed.

### [`CFileWriter::WriteSizes`]

Writes the iLength sizes of the array pai, each as WriteSize does.  It stops at the first that fails.

### [`CFileWriter::WriteSInt`]

Writes the target's own `int` or [`uint`], exactly as WriteInt does.  [`CFileReader::ReadSInt`] reads it.

### [`CFileWriter::WriteFloat`]

Writes a [`float32`], four bytes, or a [`float64`], eight, as its bytes in memory.

### [`CFileWriter::WriteChar`]

Writes a [`char8`], one byte.

### [`CFileWriter::WriteWChar`]

Writes a [`char16`], two bytes in the target's byte order.

### [`CFileWriter::WriteBool`]

Writes the target's own `bool`, as many bytes as the compiler gives one.

### [`CFileWriter::WriteBits`]

Writes the iByteLength bytes at pvData, exactly as WriteData does.  [`CArrayBit::Write`] writes its bits with it.

### [`CFileWriter::WriteIntArray`]

Writes the iLength 32 bit integers of the array pai with one write, in the target's byte order.  The W65C816's
overload for an `int16*` writes each element as WriteInt32 does for an `int`, widened to 32 bits.

### [`CFileWriter::WriteLittleEndianInt16`]

Writes a 16 bit integer as two bytes, the least significant first, whatever the target's byte order.

### [`CFileWriter::WriteLittleEndianInt32`]

Writes a 32 bit integer as four bytes, the least significant first, whatever the target's byte order.

### [`CFileWriter::WriteBigEndianInt16`]

Writes a 16 bit integer as two bytes, the most significant first, whatever the target's byte order.

### [`CFileWriter::WriteBigEndianInt32`]

Writes a 32 bit integer as four bytes, the most significant first, whatever the target's byte order.

### [`CFileWriter::WritePrimitive`]

Writes the `sizeof(M)` bytes of the value c, as they are in memory, for any type M that holds no pointers.  The
vectors save their fields with it ([`SVec3::Save`]).

### [`CFileWriter::Write`]

Writes iCount elements of iSize bytes from pvSource: the one function a derived class writes, and the one every
function here calls.  It is protected here; [`CFileBasic::Write`] makes it public.

- Returns: how many whole elements were written.

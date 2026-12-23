## [`CUnicodeWriter`]

Writes what a CUnicodeReader reads as UTF-8, UTF-16 or Latin-1.  It turns text from one encoding into another: Init
gives it a [`CUnicodeReader`] over the text ([`CUTF8`], [`CUTF16`] or [`CLatin1`]), the encoding to write and the
array to append to, and WriteCharacters reads characters from the reader and appends them.  The clipboards turn
text between the application's UTF-8 and the system's encoding with it.  It owns nothing.

The array must suit the encoding, since the writer casts it: an array of bytes ([`CArrayUint8`]) for
[`UE_UTF8`], [`UE_UTF8BOM`] and [`UE_Latin1`], and an array of 16 bit units ([`CArrayUint16`]) for
[`UE_UTF16LE`].  It is appended to and never emptied.

What it gets wrong, each said again at its member:

- A character that goes through the joined character's buffer is split into code points at the buffer's zero
  bytes, so a code point whose value has a zero byte in it is spoiled: written from UTF-8 to UTF-8, U+4E00 comes out
  as a zero byte, a zero width joiner and "N".  Writing UTF-8, that is every character of three bytes or more in
  the text read; writing UTF-16, only joined characters.
- A joined character of more than 19 bytes of UTF-8 is refused as invalid: an emoji of a family of four is 25.  Its
  values would fit the writer's buffer of 19 bytes, but [`CUTF8::GetCodePointMulti`] compares the buffer with the
  character's length in the text.
- UTF-16 with the high byte first isn't written: WriteCharacters returns 0 for [`UE_UTF16BE`].
- Writing UTF-16, U+FFFD and U+FFFF are refused as invalid, and a code point above U+1FFFF gets another's
  surrogates ([`CUnicode::GetUTF16ElementUint32`]).

### [`CUnicodeWriter::meOutputEncoding`]

The encoding to write.  Init sets it and Kill sets it to [`UE_Unknown`].

### [`CUnicodeWriter::mpcReader`]

The reader the characters come from, which is the caller's.  Its conversions and its copies of the byte order
marks and the zero width joiner are used too.

### [`CUnicodeWriter::mpauiDest`]

The array written to, which is the caller's: of bytes or of 16 bit units, as the encoding needs.

### [`CUnicodeWriter::Init`]

Initialises the writer with the reader to read from, the encoding to write and the array to append to.  It keeps
the pointers to the two and copies nothing.

### [`CUnicodeWriter::Kill`]

Forgets the reader and the array.  It frees nothing: both are the caller's.

### [`CUnicodeWriter::ReadBOM`]

Moves the reader past a byte order mark at the start of its text ([`CUnicodeReader::GetByteOrderMark`]), so that
the mark isn't written as a character.

- Returns: true if the text had one.

### [`CUnicodeWriter::WriteBOM`]

Appends the byte order mark of the encoding being written: EF BB BF for [`UE_UTF8BOM`], and the unit 0xFEFF or
0xFFFE for the two UTF-16 orders.  For [`UE_UTF8`] it appends nothing and still returns true.  WriteCharacters
never writes a mark: this is the only way one is written.

- Returns: false for [`UE_Latin1`] and [`UE_Unknown`], which have no mark; true for the others.

### [`CUnicodeWriter::WriteCharacters`]

Reads characters from the reader and appends them in the encoding, until the text ends or uiMaxToWrite elements of
the array have been written: bytes for UTF-8 and Latin-1, 16 bit units for UTF-16.  The count is tested before each
character, so the last character can take it past uiMaxToWrite.  Call it again while it returns 1.

- `uiMaxToWrite`: about how many elements to write in this call; left out, all the text.
- Returns: -1 if the text ended; 1 if it wrote uiMaxToWrite or more, which it also returns when the text happened
  to end there, the next call then returning -1; 0 if the text isn't valid where the reader now is or the encoding
  isn't one it writes.  What was written before a 0 stays in the array.

### [`CUnicodeWriter::WriteUTF16LE`]

Appends the reader's characters as UTF-16 units, low byte first.  A character of up to four bytes in the text read
is one code point, taken with [`CUnicodeReader::GetCodePointUint32`] and written as one unit or a pair of
surrogates.  A longer one is a joined character: it is taken with [`CUnicodeReader::GetCodePointMulti`] into a
buffer of 19 bytes, and each code point in it is written with a zero width joiner between.

Its faults: U+FFFD and U+FFFF are returned as invalid, being the values the conversions fail with, and the reader
has by then moved past them; a code point above U+1FFFF is written as another's pair; a joined character is split
at the buffer's zero bytes, which spoils a code point with a zero byte in its value; one longer than the buffer is
returned as invalid.

- `pcUnicodeReader`: the reader, which WriteCharacters passes from mpcReader.
- `puiUTF16Dest`: the array to append to.
- `uiMaxToWrite`: stop before the next character once this many units are written.
- Returns: how many units were written; [`ARRAY_ELEMENT_NOT_FOUND`] if the text isn't valid.

### [`CUnicodeWriter::WriteUTF16BE`]

Returns [`ARRAY_ELEMENT_NOT_FOUND`] and writes nothing: UTF-16 with the high byte first isn't written yet.

### [`CUnicodeWriter::WriteUTF8`]

Appends the reader's characters as UTF-8 bytes.  A character of one or two bytes in the text read is one code
point, taken with [`CUnicodeReader::GetCodePointUint32`] and written as its one to three bytes of UTF-8.  Anything
longer, a single code point of three or four bytes as much as a joined character, is taken with
[`CUnicodeReader::GetCodePointMulti`] into a buffer of 19 bytes and each code point in it written, with a zero width
joiner between.

This is a bug: the code points in the buffer are split at its zero bytes, so one with a zero byte in its value is
written as a zero byte, a joiner and what is left.  Reading UTF-8 that is U+3000, U+4E00 and every other three byte
character whose code point ends in 00, and above U+FFFF those with a zero byte, as U+20000; reading UTF-16 only
the last, since a character of one unit doesn't go through the buffer.  A joined character longer than the buffer
is returned as invalid.

- `pcUnicodeReader`: the reader, which WriteCharacters passes from mpcReader.
- `puiUTF8Dest`: the array to append to.
- `uiMaxToWrite`: stop before the next character once this many bytes are written.
- Returns: how many bytes were written; [`ARRAY_ELEMENT_NOT_FOUND`] if the text isn't valid, or has a code point
  UTF-8 can't hold, as half a surrogate pair read from UTF-16.

### [`CUnicodeWriter::WriteLatin1`]

Appends the reader's characters as Latin-1 bytes.  A code point up to U+00FF is its own byte.  Any other, and a
joined character, is written as a question mark.

- `pcUnicodeReader`: the reader, which WriteCharacters passes from mpcReader.
- `puiLatin1Dest`: the array to append to.
- `uiMaxToWrite`: stop once this many characters, which are bytes, are written.
- Returns: how many bytes were written; [`ARRAY_ELEMENT_NOT_FOUND`] if the text isn't valid.

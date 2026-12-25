## [`CUnicodeWriter`]

Writes what a CUnicodeReader reads as UTF-8, UTF-16 or Latin-1.  It turns text from one encoding into another: Init
gives it a [`CUnicodeReader`] over the text ([`CUTF8`], [`CUTF16`] or [`CLatin1`]), the encoding to write and the
array to append to, and WriteCharacters reads characters from the reader and appends them.  The clipboards turn
text between the application's UTF-8 and the system's encoding with it.  It owns nothing.

The array must suit the encoding, since the writer casts it: an array of bytes ([`CArrayUint8`]) for [`UE_UTF8`],
[`UE_UTF8BOM`] and [`UE_Latin1`], and an array of 16 bit units ([`CArrayUint16`]) for [`UE_UTF16LE`] and
[`UE_UTF16BE`].  It is appended to and never emptied.

A joined character is written code point by code point with its joiners, however long it is.  Latin-1 has neither
joiners nor most code points: a joined character is one question mark there, and so is a code point above U+00FF.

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

- Returns: false for [`UE_Latin1`] and [`UE_Unknown`], which have no mark, and if the array can't grow; true for the
  others.

### [`CUnicodeWriter::WriteCharacters`]

Reads characters from the reader and appends them in the encoding (WriteCharacter), until the text ends or
uiMaxToWrite elements of the array have been written: bytes for UTF-8 and Latin-1, 16 bit units for UTF-16.  The count
is tested before each character, so the last character can take it past uiMaxToWrite.  While it returns 1 there may be
more to write: call it again.

- `uiMaxToWrite`: about how many elements to write in this call; left out, all the text.
- Returns: -1 if the text ended; 1 if it wrote uiMaxToWrite or more, which it also returns when the text happened
  to end there, the next call then returning -1; 0 if the text isn't valid where the reader now is, the encoding isn't
  one it writes or the array can't grow.  What was written before a 0 stays in the array.

### [`CUnicodeWriter::WriteCharacter`]

Takes the reader's next character, one code point or several joined, and appends it: each code point with
WriteCodePoint, the joiners among them.  For Latin-1 a joined character is read past and written as one question mark.

- `uiCharacterLength`: how many bytes the character is in the text read, as [`CUnicodeReader::PeekUTFBytes`] says.
- Returns: how many bytes or units were appended; 0 for an encoding that isn't one it writes.

### [`CUnicodeWriter::WriteCodePoint`]

Appends one code point to the array in the encoding: one to four bytes of UTF-8, one or two units of UTF-16 with their
bytes swapped for [`UE_UTF16BE`], or a byte of Latin-1.

- Returns: how many bytes or units were appended; 0, and nothing appended, for an encoding that isn't one it writes or
  if the array can't grow.

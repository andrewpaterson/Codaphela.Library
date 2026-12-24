## [`CLatin1`]

Reads Latin-1 (ISO 8859-1) text, every byte a code point.  It is the [`CUnicodeReader`] for Latin-1: each byte is a
character, the code point of the same value, so Latin-1 text is never invalid and none of its functions returns an
error.  X11's STRING is Latin-1, and X11Lib's clipboard reads one with this so that a [`CUnicodeWriter`] can write
it as UTF-8 or UTF-16.  It doesn't own or copy the text, and the position is in bytes.

### [`CLatin1::mszText`]

The text being read, which belongs to the caller.

### [`CLatin1::muiTextLength`]

How many bytes the text has.

### [`CLatin1::muiPos`]

The position: the index of the next byte to read.

### [`CLatin1::Init`]

Initialises the reader at the start of a text: a C string's, up to its zero, or uiLength bytes at sz.  The text
must outlast the reader and not move.

### [`CLatin1::Kill`]

Forgets the text.  It frees nothing.

### [`CLatin1::GetByteOrderMark`]

Returns false and moves nowhere: Latin-1 has no byte order mark.

### [`CLatin1::GetCurrentData`]

Returns a pointer to the byte at the position.

### [`CLatin1::GetCodePointUint16`]

Takes the next byte as a code point and moves past it.

- Returns: the code point, 0 to 0xFF; 0 at the end of the text.

### [`CLatin1::GetCodePointUint32`]

Takes the next byte as a code point and moves past it.

- Returns: the code point, 0 to 0xFF; 0 at the end of the text.

### [`CLatin1::GetCodePointMulti`]

Takes the next byte into puiBuffer as a joined character of one code point, as
[`CUnicodeReader::GetCodePointMulti`] says, and moves past it: Latin-1 has no joined characters.  The byte 0xFF
is put in as two bytes, FF 00 ([`CUnicode::GetUnicodeCodePointLength`]).  A zero follows if there is room.  If the
buffer is too small nothing is put in it, and the byte is taken and its length returned all the same.

- Returns: how many bytes the code point takes in the buffer, 1 or 2; 0 at the end of the text.

### [`CLatin1::PeekUTFBytes`]

Returns how many bytes the next character takes in the text: 1, or 0 at the end of the text.

### [`CLatin1::GetPosition`]

Returns the position, in bytes from the text's start.

## [`UTF8ToLatin1`]

Appends the UTF-8 text szUTF8 to pszLatin1 as Latin-1, a byte for each code point.

- Returns: false, with nothing appended, if the text isn't valid UTF-8 or has a code point past 0xFF.  An accent
  written as a character of its own after its letter is such a one.

## [`Latin1ToUTF8`]

Appends the Latin-1 text szLatin1 to pszUTF8 as UTF-8.  Every byte is a character, so it can't fail.

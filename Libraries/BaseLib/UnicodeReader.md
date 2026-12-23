## [`CUnicodeReader`]

The interface of a reader of encoded text: CUTF8, CUTF16 and CLatin1.  A reader is given text it doesn't own and
keeps a position in it.  Each call takes the next character and moves the position on.  Code that reads text
whatever its encoding, as a [`CUnicodeWriter`] or a font does, holds a pointer to this class.

A character can be taken three ways:

- as one code point in 16 bits (GetCodePointUint16);
- as one code point in 32 bits (GetCodePointUint32);
- as a joined character (GetCodePointMulti): one code point, or several joined by zero width joiners (U+200D), as
  an emoji of a family is.  PeekUTFBytes says how long the next one is in the text without taking it.

Each returns 0 at the end of the text.  For text that isn't valid they return the error value, 0xFFFF, and for a
code point that doesn't fit the too small value, 0xFFFD ([`CUnicode`] has both), and the position stays where it
was: a caller that goes on calling without testing (IsError, IsTooSmallOrError) never ends.  Both values are code
points as well, so U+FFFF and U+FFFD in a text are taken for the failures.

The class also keeps the bytes of the zero width joiner and of the byte order mark in each encoding, for the
writer.

### [`CUnicodeReader::muiUTF8ZWJBytes`]

The zero width joiner in UTF-8, the bytes E2 80 8D, kept as a number whose first byte in memory is the first of
them.

### [`CUnicodeReader::muiUTF16LEZWJBytes`]

The zero width joiner as a UTF-16 unit, low byte first: 0x200D.

### [`CUnicodeReader::muiUTF16BEZWJBytes`]

The zero width joiner as a UTF-16 unit, high byte first: the bytes 20 0D.

### [`CUnicodeReader::muiUTF8BOMBytes`]

UTF-8's byte order mark, the bytes EF BB BF ([`UTF8_BOM`]).

### [`CUnicodeReader::muiUTF16LEBOMBytes`]

The byte order mark of UTF-16 with the low byte first, the bytes FF FE ([`UTF16_LITTLE_ENDIAN_BOM`]).

### [`CUnicodeReader::muiUTF16BEBOMBytes`]

The byte order mark of UTF-16 with the high byte first, the bytes FE FF ([`UTF16_BIG_ENDIAN_BOM`]).

### [`CUnicodeReader::Init`]

Sets [`CUnicode`]'s values and the six numbers above.  Each reader's own Init calls it.

### [`CUnicodeReader::Kill`]

Calls [`CUnicode::Kill`], which does nothing.

### [`CUnicodeReader::GetCodePointUint16`]

Takes the next code point, if it fits in 16 bits, and moves past it.

- Returns: the code point; 0 at the end of the text; the too small value, 0xFFFD, for one above U+FFFF and the
  error value, 0xFFFF, for text that isn't valid, the position not moved for either.

### [`CUnicodeReader::GetCodePointUint32`]

Takes the next code point and moves past it.  The comment beside it in the header, "0xFFFD if larger than uint32",
was copied from the function above: every code point fits.

- Returns: the code point; 0 at the end of the text; the error value, 0xFFFF, for text that isn't valid, the
  position not moved.  [`CUTF8`]'s also returns 0xFFFD, for a byte that can't start a character.

### [`CUnicodeReader::GetCodePointMulti`]

Takes the next joined character, one code point or several joined by zero width joiners, and moves past all of it.
It puts each code point's value in puiBuffer, lowest byte first, in as many bytes as
[`CUnicode::GetUnicodeCodePointLength`] says (1 to 3), with one zero byte where each joiner was, and one more zero
after the last if there is room.  SupportLib's fonts use these bytes as the key they find a character's glyph by,
and [`CUnicodeWriter`] turns them back into code points.

This is a trap: a code point whose value has a zero byte in it (U+0100, U+4E00, U+20000) can't be told from the
zeros between code points by a reader of the buffer that goes by zeros, as the writer does.

- `puiBuffer`: gets the bytes.
- `uiBufferLength`: how many bytes it has.
- Returns: how many bytes were put in, not counting the last zero; 0 at the end of the text; the error value,
  0xFFFF, for text that isn't valid or a buffer that is too small, the position not moved, though some of the
  buffer may have been written.

### [`CUnicodeReader::GetCurrentData`]

Returns a pointer to the text at the position: the next byte or unit to be read.

### [`CUnicodeReader::GetByteOrderMark`]

Moves past a byte order mark if the text has one at the position.  It is called once, before any character is
taken.

- Returns: true if there was a mark.

### [`CUnicodeReader::PeekUTFBytes`]

Returns how many bytes of the text the next joined character takes, without moving: what GetCodePointMulti would
move past.  A caller chooses by it between taking one code point and taking a joined character.

- Returns: the length in bytes; 0 at the end of the text; the error value, 0xFFFF, if the text isn't valid there.

### [`CUnicodeReader::GetPosition`]

Returns the position: how far into the text the reader is, in the reader's own units, which are bytes for
[`CUTF8`] and [`CLatin1`] and 16 bit units for [`CUTF16`].

### [`CUnicodeReader::GetZWJLength`]

Returns how many bytes the zero width joiner is in an encoding: 3 in UTF-8, 2 in UTF-16, and 0 for any other,
which has none.

### [`CUnicodeReader::GetZWJBytes`]

Returns a pointer to the zero width joiner's bytes in an encoding, which are in this object and good while it is;
NULL for an encoding that has none.

### [`CUnicodeReader::GetBOMLength`]

Returns how many bytes an encoding's byte order mark is: 3 for [`UE_UTF8BOM`], 2 for UTF-16 of either order, and 0
for [`UE_UTF8`] and the others, which have none.

### [`CUnicodeReader::GetBOMBytes`]

Returns a pointer to an encoding's byte order mark, which is in this object and good while it is; NULL for an
encoding that has none.

### [`CUnicodeReader::IsTooSmallOrError`]

Whether a value is the error value or the too small value, so not a code point that was read or bytes that were
made.  It takes 16 bits, and a wider value passed to it is cut to its low 16.

### [`CUnicodeReader::IsError`]

Whether a value, a code point or a length, is the error value, 0xFFFF.

### [`CUnicodeReader::IsTooSmall`]

Whether a value is the too small value, 0xFFFD.  Nothing calls it.

### [`CUnicodeReader::MakeCodePointUint32FromBuffer`]

Makes a code point from the bytes GetCodePointMulti put in a buffer for it: uiBufferLength bytes, the lowest
first.  The length must be 4 or less.

### [`CUnicodeReader::MakeCodePointUint16FromBuffer`]

Makes a code point from one byte of a buffer, or from two when uiBufferLength is 2, the lowest first.  Nothing
calls it.

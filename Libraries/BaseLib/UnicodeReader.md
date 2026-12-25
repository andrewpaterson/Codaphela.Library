## [`CUnicodeReader`]

The interface of a reader of encoded text: CUTF8, CUTF16 and CLatin1.  A reader is given text it doesn't own and
keeps a position in it.  Each call takes the next character and moves the position on.  Code that reads text
whatever its encoding, as a [`CUnicodeWriter`] or a font does, holds a pointer to this class.

A character can be taken three ways:

- as one code point in 16 bits (GetCodePointUint16);
- as one code point in 32 bits (GetCodePointUint32);
- as a joined character (GetCodePointMulti): one code point, or several joined by zero width joiners (U+200D), as
  an emoji of a family is.  PeekUTFBytes says how long the next one is in the text without taking it.

Each returns 0 at the end of the text.  For text that isn't valid they return the error value and for a code point
that doesn't fit the too small value ([`CUnicode`] has both; neither can be a code point read from a text).  The
position then stays where it was, so a caller that goes on calling without testing (IsError, IsTooSmallOrError) never
ends.

The class also keeps each encoding's byte order mark, for the writer, and its zero width joiner, which only a test asks
for.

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

- Returns: the code point; 0 at the end of the text; the too small value for one that doesn't fit and the error value
  for text that isn't valid, the position not moved for either.  [`CUTF8`]'s finds one too small above U+07FF.

### [`CUnicodeReader::GetCodePointUint32`]

Takes the next code point and moves past it.

- Returns: the code point; 0 at the end of the text; the error value for text that isn't valid, the position not
  moved.

### [`CUnicodeReader::GetCodePointMulti`]

Takes the next joined character, one code point or several joined by zero width joiners, and moves past all of it.
It puts each code point's value in puiBuffer, lowest byte first, in as many bytes as
[`CUnicode::GetUnicodeCodePointLength`] says (1 to 3), with one zero byte where each joiner was, and one more zero
after the last if there is room.  SupportLib's fonts use these bytes as the key they find a character's glyph by.

This is a trap: a code point whose value has a zero byte in it (U+0100, U+4E00, U+20000) can't be told from the zeros
between code points.  So the bytes will do as a key, but they can't always be turned back into code points: take those
one at a time with GetCodePointUint32, up to where PeekUTFBytes says the character ends, as [`CUnicodeWriter`] does.

- `puiBuffer`: gets the bytes.
- `uiBufferLength`: how many bytes it has.
- Returns: how many bytes were put in, not counting the last zero; 0 at the end of the text; the error value for text
  that isn't valid there or a buffer that is too small, the position not moved, though some of the buffer may have
  been written.

### [`CUnicodeReader::GetJoinedCodePoints`]

Is GetCodePointMulti for a reader of an encoding that has a zero width joiner: [`CUTF8::GetCodePointMulti`] and
[`CUTF16::GetCodePointMulti`] call it.  It takes code points with GetCodePointUint32 for as long as a joiner is
between them, and leaves the position after the last.  What comes after it ends the character, valid or not.

- `puiPos`: the reader's own position, put back if it fails.  It must be before the end of the text: the reader
  answers 0 there itself.
- Returns: what GetCodePointMulti does.

### [`CUnicodeReader::GetCurrentData`]

Returns a pointer to the text at the position: the next byte or unit to be read.

### [`CUnicodeReader::GetByteOrderMark`]

Moves past a byte order mark if the text has one at the position.  It is called once, before any character is
taken.

- Returns: true if there was a mark.

### [`CUnicodeReader::PeekUTFBytes`]

Returns how many bytes of the text the next joined character takes, without moving: what GetCodePointMulti would
move past.  A caller chooses by it between taking one code point and taking a joined character.

- Returns: the length in bytes; 0 at the end of the text; the error value if the text isn't valid there.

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

Whether a value, a code point or a length, is the error value.

### [`CUnicodeReader::GetElementLength`]

What a reader says of the element at its position, from the code point read there and its length: the length, or
the code point itself if it is the error value or a zero width joiner ([`UNICODE_ZWJ`]).  CUTF8's
GetUTF8ElementLength and CUTF16's GetUTF16ElementLength are this.

### [`CUnicodeReader::IsTooSmall`]

Whether a value is the too small value: a code point that has to be read with GetCodePointUint32.  SupportLib's fonts
and text layout ask it after GetCodePointUint16.

### [`CUnicodeReader::MakeCodePointUint32FromBuffer`]

Makes a code point from the bytes GetCodePointMulti put in a buffer for it: uiBufferLength bytes, the lowest
first.  The length must be 4 or less.

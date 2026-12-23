## [`CUnicode`]

The Unicode values and conversions the readers and the writer share.  It is the base of [`CUnicodeReader`], and so
of [`CUTF8`], [`CUTF16`] and [`CLatin1`]; a [`CUnicodeWriter`] calls its conversions through the reader it is given.
It keeps no text: the functions turn one code point into its UTF-8 bytes or its UTF-16 units, say how long those
are, and put a code point's value into a buffer.

A function that can fail returns one of two values in place of its answer: 0xDFFF ([`UNICODE_ERROR`], kept in
muiError) for something that isn't a code point, and 0xDFFE ([`UNICODE_TOO_SMALL`], kept in muiTooSmall) for an answer
that doesn't fit the type returned.  Both are halves of a surrogate pair, which is never a code point, so neither can
be taken for one, and U+FFFD and U+FFFF are code points like any other.  Lengths fail with the same two values: a
joined character would have to be over 57,000 bytes long to be taken for a failure.

The conversions pack their bytes into a number so that its first byte in memory is the first to write.  That is
right on a machine that keeps a number's low byte first, which every target is.

[`Unicode.h`] also has the encodings' names ([`EUnicodeEncoding`]), the byte order marks ([`UTF8_BOM`],
[`UTF16_LITTLE_ENDIAN_BOM`], [`UTF16_BIG_ENDIAN_BOM`]) and the free function [`GetUnicodeEncoding`], which says what
encoding some bytes are in from the byte order mark they start with: UTF-8 with a mark, UTF-16 of either order, and
plain UTF-8 for anything else.  It reads no more than the first three of them, and no more than it is given.

### [`CUnicode::muiError`]

The value returned for something that isn't a code point, or for text that isn't valid: 0xDFFF.  Init sets it and
nothing changes it.

### [`CUnicode::muiTooSmall`]

The value returned when the answer doesn't fit the type asked for: 0xDFFE.  Init sets it and nothing changes it.

### [`CUnicode::muiZWJ`]

The zero width joiner's code point, 0x200D ([`UNICODE_ZWJ`]).  Init sets it; only GetZWJCodePoint reads it, and the
readers use the macro.

### [`CUnicode::Init`]

Sets the three values: the error value, the too small value and the zero width joiner.

### [`CUnicode::Kill`]

Does nothing: the object owns nothing.  It is there because the class is a [`CKillable`].

### [`CUnicode::GetUnicodeCodePointLength`]

Returns how many bytes a code point's value is kept in when it is put in a buffer (AppendCodePoint): 1 below 0xFF,
2 below 0xFFFF, 3 below 0xFFFFFF and otherwise 4; the form that takes a uint16 answers 1 or 2.  It is not the
length of any encoding.  The comparisons are "below", so 0xFF is given 2 bytes and 0xFFFF 3, one more than each
needs; the value is still kept whole.

### [`CUnicode::AppendCodePoint`]

Copies the low uiCodePointLength bytes of a code point's value, lowest first, into puiBuffer at index uiBufferPos.
The readers build a joined character's bytes with it.

- `uiCodePointLength`: how many bytes to copy: 1 to 4, or 1 to 2 for the form that takes a uint16.
- `uiBufferLength`: how many bytes puiBuffer has.
- Returns: the index after the bytes copied; the error value and nothing copied, if they don't fit or the
  length isn't one of those.

### [`CUnicode::GetUTF16Length`]

Returns how many 16 bit units a code point is in UTF-16, not bytes: 1 up to U+FFFF and 2 above; the error value
for one above U+10FFFF or in the surrogates' range, U+D800 to U+DFFF.

### [`CUnicode::GetUTF16ElementUint16`]

Returns the one UTF-16 unit of a code point up to U+FFFF, which is the code point itself.

- Returns: the unit; the too small value for a code point above U+FFFF, which needs two; the error value for one
  that isn't a code point.

### [`CUnicode::GetUTF16ElementUint32`]

Returns a code point's UTF-16 units in one number: the code point itself up to U+FFFF, and above that the pair of
surrogates, the high one in the low 16 bits so that it is first in memory.

U+20000 is D840 DC00, so 0xDC00D840.

- Returns: the units; the error value for one that isn't a code point.

### [`CUnicode::GetUTF8Length`]

Returns how many bytes a code point is in UTF-8, 1 to 4; the error value for one above U+10FFFF or in the
surrogates' range.

### [`CUnicode::GetUTF8ElementUint16`]

Returns the UTF-8 bytes of a code point up to U+07FF in one number, the first byte lowest.

- Returns: the one or two bytes; the too small value for a code point above U+07FF, which needs more; the error
  value for one that isn't a code point.

### [`CUnicode::GetUTF8ElementUint32`]

Returns a code point's UTF-8 bytes in one number, the first byte lowest: U+20AC, whose bytes are E2 82 AC, is
0x00AC82E2.

- Returns: the one to four bytes; the error value for one that isn't a code point.

### [`CUnicode::GetError`]

Returns the error value.  Nothing calls it: the readers' IsError is what code tests with.

### [`CUnicode::GetZWJCodePoint`]

Returns the zero width joiner's code point, 0x200D.  Nothing calls it.

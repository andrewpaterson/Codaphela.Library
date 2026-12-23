## [`CUTF16`]

Reads UTF-16 text, a code point or a joined character at a time.  It is the [`CUnicodeReader`] for UTF-16: Init
gives it text it doesn't own and doesn't copy, and each call takes the next character and moves on.  The Windows
clipboard's text and SupportLib's text layout are read with it.  The text's length and the position are counted in
16 bit units, not bytes; only PeekUTFBytes answers in bytes.

This is a fault: it reads units as the machine keeps them, low byte first.  A text with the high byte first is
noted (GetByteOrderMark, SetBigEndian set mbLittleEndian) and then read the same way, so its characters come out
with their bytes swapped.

A low surrogate with no high one before it is returned as a code point, not as an error.  The code point functions
and GetCodePointMulti leave the position where it is when the text isn't valid, so a loop must stop on the error
value.

### [`CUTF16::mszText`]

The text being read, an array of 16 bit units which belongs to the caller.

### [`CUTF16::muiTextLength`]

How many 16 bit units the text has.

### [`CUTF16::mbLittleEndian`]

Whether the text's units have their low byte first.  Init sets it true and SetBigEndian false.  Nothing reads it.

### [`CUTF16::muiPos`]

The position: the index of the next unit to read.

### [`CUTF16::Init`]

Initialises the reader at the start of a text of uiLength units, taken to have the low byte first.  The text must
outlast the reader and not move.

### [`CUTF16::Kill`]

Forgets the text.  It frees nothing.

### [`CUTF16::Reset`]

Points a reader that is already initialised at another text, from its start: uiLengthShorts units; or
uiLengthLongs 32 bit values read as twice as many units; or uiByteLength bytes read as half as many, an odd last
byte left out.  It leaves mbLittleEndian as it was.  Nothing calls it.

### [`CUTF16::SetBigEndian`]

Notes that the text's units have their high byte first.  Nothing acts on the note: see the class.

### [`CUTF16::GetByteOrderMark`]

Moves past a byte order mark if the next unit is one, and for the mark of the high byte first order (the unit reads
as 0xFFFE) calls SetBigEndian.  It reads the unit without checking that the text has one.

- Returns: true if there was a mark of either order.

### [`CUTF16::GetCurrentData`]

Returns a pointer to the unit at the position.

### [`CUTF16::GetCodePointUint16`]

Takes the next code point if it is one unit, so up to U+FFFF, and moves past it.  A low surrogate alone is returned
as it is.

- Returns: the code point; 0 at the end of the text; the too small value, 0xFFFD, the position not moved, if the
  next unit is a high surrogate, the first of a pair.

### [`CUTF16::GetCodePointUint32`]

Takes the next code point, one unit or a pair of surrogates, and moves past it.  A low surrogate alone is returned
as it is.

- Returns: the code point; 0 at the end of the text; the error value, 0xFFFF, the position not moved, for a high
  surrogate with no low one after it.

### [`CUTF16::GetCodePointMulti`]

Takes the next joined character into puiBuffer, as [`CUnicodeReader::GetCodePointMulti`] says, and moves past it:
code points with a zero width joiner (the unit 0x200D) between each and the next.  A joiner that comes first, or
straight after another, is an error.

This is a bug: the test that the buffer is big enough compares its length in bytes with the character's length in
units, and a code point of one unit can take two bytes of the buffer.  Three such code points joined, in a buffer of
six bytes, returned 8 and moved on, having written six.

Like [`CUTF8`]'s, it returns the error for a character followed by a unit that isn't valid, where PeekUTFBytes
gives the character's length.

- Returns: how many bytes the character needs in the buffer; 0 at the end of the text; the error value, 0xFFFF,
  the position not moved, for text that isn't valid there or just after the character, or a buffer with fewer bytes
  than the character has units.

### [`CUTF16::PeekUTFBytes`]

Returns how many bytes the next joined character takes in the text, twice its units, without moving.  A unit that
isn't valid after a whole character only ends it.

- Returns: the length in bytes; 0 at the end of the text; the error value, 0xFFFF, if the first thing there isn't
  valid, is a joiner, or two joiners come together.

### [`CUTF16::GetPosition`]

Returns the position, in 16 bit units from the text's start.

### [`CUTF16::GetUTF16ElementLength`]

Works out what is at the position without moving: how many units the code point there takes.  GetCodePointMulti
and PeekUTFBytes go through the text with it.

- Returns: 1, or 2 for a pair of surrogates; 0 at the end of the text; 0x200D ([`UNICODE_ZWJ`]) if it is a zero
  width joiner, which is one unit; the error value, 0xFFFF, for a high surrogate with no low one after it.

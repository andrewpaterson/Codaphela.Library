## [`CUTF16`]

Reads UTF-16 text, a code point or a joined character at a time.  It is the [`CUnicodeReader`] for UTF-16: Init
gives it text it doesn't own and doesn't copy, and each call takes the next character and moves on.  The Windows
clipboard's text and SupportLib's text layout are read with it.  The text's length and the position are counted in
16 bit units, not bytes; only PeekUTFBytes answers in bytes.

It reads units of either byte order.  Init takes them to be as the machine keeps them, low byte first; the mark of the
other order (GetByteOrderMark) or SetBigEndian makes it swap each unit's bytes as it reads (GetUnit).

Half of a surrogate pair without the other, whichever half, is an error.  The functions leave the position where it is
when the text isn't valid, so a loop must stop on the error value.

### [`CUTF16::mszText`]

The text being read, an array of 16 bit units which belongs to the caller.

### [`CUTF16::muiTextLength`]

How many 16 bit units the text has.

### [`CUTF16::mbLittleEndian`]

Whether the text's units have their low byte first.  Init sets it true, SetBigEndian sets it false, and
GetByteOrderMark sets it as the mark says.  GetUnit reads it.

### [`CUTF16::muiPos`]

The position: the index of the next unit to read.

### [`CUTF16::Init`]

Initialises the reader at the start of a text of uiLength units, taken to have the low byte first.  The text must
outlast the reader and not move.

### [`CUTF16::Kill`]

Forgets the text.  It frees nothing.

### [`CUTF16::Reset`]

Points a reader that is already initialised at another text, from its start: uiLengthShorts units; or uiLengthLongs 32
bit values read as twice as many units; or uiByteLength bytes read as half as many, an odd last byte left out.  It
leaves mbLittleEndian as it was.  SupportLib's text layout gives its reader each text with it.

### [`CUTF16::SetBigEndian`]

Takes the text's units to have their high byte first from here on, for a text without a mark whose order is known
another way.

### [`CUTF16::GetByteOrderMark`]

Moves past a byte order mark if the next unit is one, and sets mbLittleEndian to the order it says.

- Returns: true if there was a mark of either order.

### [`CUTF16::GetCurrentData`]

Returns a pointer to the unit at the position.

### [`CUTF16::GetCodePointUint16`]

Takes the next code point if it is one unit, so up to U+FFFF, and moves past it.

- Returns: the code point; 0 at the end of the text; the too small value for a pair of surrogates; the error value for
  half of one.  The position doesn't move for the last three.

### [`CUTF16::GetCodePointUint32`]

Takes the next code point, one unit or a pair of surrogates, and moves past it.

- Returns: the code point; 0 at the end of the text; the error value, the position not moved, for half of a pair.

### [`CUTF16::GetCodePointMulti`]

Takes the next joined character into puiBuffer, as [`CUnicodeReader::GetCodePointMulti`] says, and moves past it: code
points with a zero width joiner (the unit 0x200D) between each and the next.  A joiner that comes first, or straight
after another, is an error.  A unit that isn't valid after a whole character only ends it.

- Returns: how many bytes were put in the buffer; 0 at the end of the text; the error value, the position not moved,
  for text that isn't valid there or a buffer with fewer bytes than the character needs in it.

### [`CUTF16::PeekUTFBytes`]

Returns how many bytes the next joined character takes in the text, twice its units, without moving.  A unit that
isn't valid after a whole character only ends it.

- Returns: the length in bytes; 0 at the end of the text; the error value if the first thing there isn't valid or is a
  joiner, or if what follows a joiner isn't valid or is another joiner.

### [`CUTF16::GetPosition`]

Returns the position, in 16 bit units from the text's start.

### [`CUTF16::GetUTF16ElementLength`]

Works out what is at the position without moving: how many units the code point there takes (ReadCodePoint).
PeekUTFBytes goes through the text with it.

- Returns: 1, or 2 for a pair of surrogates; 0 at the end of the text; 0x200D ([`UNICODE_ZWJ`]) if it is a zero width
  joiner, which is one unit; the error value for half of a pair.

### [`CUTF16::GetUnit`]

Returns the unit at index uiPos as a number, its bytes swapped if the text has the high byte first (mbLittleEndian).
It doesn't check uiPos.

### [`CUTF16::ReadCodePoint`]

Reads the code point at the position without moving: a unit, or a pair of surrogates put together.  Every other
function that reads the text calls it.

- `puiLength`: is set to how many units the code point takes; 0 at the end of the text and for half of a pair.
- Returns: the code point; 0 at the end of the text; the error value for half of a pair.

## [`CUTF8`]

Reads UTF-8 text, a code point or a joined character at a time.  It is the [`CUnicodeReader`] for UTF-8: Init
gives it text it doesn't own and doesn't copy, and each call takes the next character and moves on.  The fonts, the
text layout and the clipboards read their text with it, and a [`CUnicodeWriter`] writes what it reads in another
encoding.  The position is in bytes.

What it checks: a three or four byte character's following bytes, that it isn't written longer than it needs to
be, that it isn't a surrogate and isn't above U+10FFFF.  What it doesn't, which is a fault: a two byte character's
second byte is taken whatever it is, so C3 41 reads as U+00C1 and C0 80 as 0.

The two code point functions and GetCodePointMulti leave the position where it is when the text isn't valid, so a
loop must stop on the error value.

### [`CUTF8::mszText`]

The text being read, which belongs to the caller.

### [`CUTF8::muiTextLength`]

How many bytes the text has.

### [`CUTF8::muiPos`]

The position: the index of the next byte to read.

### [`CUTF8::Init`]

Initialises the reader at the start of a text: a [`CChars`]'s, by its length; a C string's, up to its zero; or
uiLength bytes at sz, which needn't end with a zero.  The text must outlast the reader and not move.

### [`CUTF8::Kill`]

Forgets the text.  It frees nothing.

### [`CUTF8::GetByteOrderMark`]

Moves past UTF-8's byte order mark, EF BB BF, if the next three bytes are it.  It reads four bytes at the position
at once whatever the text's length, so on a text with fewer than four bytes left it reads past the end.

- Returns: true if there was a mark.

### [`CUTF8::GetCurrentData`]

Returns a pointer to the byte at the position.

### [`CUTF8::GetCodePointUint16`]

Takes the next code point if it is one or two bytes in the text, so up to U+07FF, and moves past it.  A two byte
character's second byte isn't checked.

- Returns: the code point; 0 at the end of the text; the too small value, 0xFFFD, for a character of three or four
  bytes; the error value, 0xFFFF, for a byte that can't start a character or a two byte character cut off by the
  text's end.  The position doesn't move for the last three.

### [`CUTF8::GetCodePointUint32`]

Takes the next code point and moves past it.  A three or four byte character must have following bytes that are
ones, must need that many bytes, and must not be a surrogate or above U+10FFFF.  A two byte character's second byte
isn't checked.

- Returns: the code point; 0 at the end of the text; the error value, 0xFFFF, for a character that fails those
  checks or is cut off by the text's end; 0xFFFD, the too small value, for a byte that can't start a character (a
  following byte, or F8 and up).  The position doesn't move for the failures.

### [`CUTF8::GetCodePointMulti`]

Takes the next joined character into puiBuffer, as [`CUnicodeReader::GetCodePointMulti`] says, and moves past it:
code points with a zero width joiner (E2 80 8D) between each and the next.  A joiner that comes first, or straight
after another, is an error.  A joiner that is the last thing in the text joins the character to a code point of 0.

This doesn't agree with PeekUTFBytes about a character followed by bytes that aren't valid: PeekUTFBytes gives the
character's length, and this returns the error and takes nothing.

- Returns: how many bytes were put in the buffer; 0 at the end of the text; the error value, 0xFFFF, the position
  not moved, for text that isn't valid there or just after the character, or a buffer shorter than the character
  is in the text.

### [`CUTF8::PeekUTFBytes`]

Returns how many bytes the next joined character takes in the text, without moving.  Bytes that aren't valid after
a whole character only end it.

- Returns: the length; 0 at the end of the text; the error value, 0xFFFF, if the first thing there isn't valid, is
  a joiner, or two joiners come together.

### [`CUTF8::GetPosition`]

Returns the position, in bytes from the text's start.

### [`CUTF8::GetUTF8ElementLength`]

Works out what is at the position without moving: how many bytes the code point there takes, 1 to 4, with the same
checks as GetCodePointUint32.  GetCodePointMulti and PeekUTFBytes go through the text with it.

- Returns: the length; 0 at the end of the text; 0x200D ([`UNICODE_ZWJ`]) if it is a zero width joiner, which is
  three bytes; the error value, 0xFFFF, if it isn't valid.

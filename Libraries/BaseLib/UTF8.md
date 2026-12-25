## [`CUTF8`]

Reads UTF-8 text, a code point or a joined character at a time.  It is the [`CUnicodeReader`] for UTF-8: Init
gives it text it doesn't own and doesn't copy, and each call takes the next character and moves on.  The fonts, the
text layout and the clipboards read their text with it, and a [`CUnicodeWriter`] writes what it reads in another
encoding.  The position is in bytes.

A character is valid if every byte after its first is a following byte (80 to BF), if it isn't written longer than it
needs to be, and if it isn't a surrogate or above U+10FFFF.  Anything else gives the error value, from every function
here.

The functions leave the position where it is when the text isn't valid, so a loop must stop on the error value.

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

Moves past UTF-8's byte order mark, EF BB BF, if the next three bytes are it.

- Returns: true if there was a mark.

### [`CUTF8::GetCurrentData`]

Returns a pointer to the byte at the position.

### [`CUTF8::GetCodePointUint16`]

Takes the next code point if it is one or two bytes in the text, so up to U+07FF, and moves past it.

- Returns: the code point; 0 at the end of the text; the too small value for a character of three or four bytes; the
  error value for text that isn't valid.  The position doesn't move for the last three.

### [`CUTF8::GetCodePointUint32`]

Takes the next code point and moves past it.

- Returns: the code point; 0 at the end of the text; the error value, the position not moved, for text that isn't
  valid (see the class).

### [`CUTF8::GetCodePointMulti`]

Takes the next joined character into puiBuffer, as [`CUnicodeReader::GetCodePointMulti`] says, and moves past it: code
points with a zero width joiner (E2 80 8D) between each and the next.  A joiner that comes first, or straight after
another, is an error.  A joiner that is the last thing in the text joins the character to a code point of 0.  Bytes
that aren't valid after a whole character only end it.

- Returns: how many bytes were put in the buffer; 0 at the end of the text; the error value, the position not moved,
  for text that isn't valid there or a buffer with fewer bytes than the character needs in it.

### [`CUTF8::PeekUTFBytes`]

Returns how many bytes the next joined character takes in the text, without moving.  Bytes that aren't valid after
a whole character only end it.

- Returns: the length; 0 at the end of the text; the error value if the first thing there isn't valid or is a joiner, or
  if what follows a joiner isn't valid or is another joiner.

### [`CUTF8::GetPosition`]

Returns the position, in bytes from the text's start.

### [`CUTF8::GetUTF8ElementLength`]

Works out what is at the position without moving: how many bytes the code point there takes, 1 to 4 (ReadCodePoint).
PeekUTFBytes goes through the text with it.

- Returns: the length; 0 at the end of the text; 0x200D ([`UNICODE_ZWJ`]) if it is a zero width joiner, which is three
  bytes; the error value if it isn't valid.

### [`CUTF8::ReadCodePoint`]

Reads the code point at the position without moving, and makes the checks the class's section lists.  Every other
function that reads the text calls it.

- `puiLength`: is set to how many bytes the code point takes; 0 at the end of the text and for text that isn't valid.
- Returns: the code point; 0 at the end of the text; the error value for text that isn't valid.

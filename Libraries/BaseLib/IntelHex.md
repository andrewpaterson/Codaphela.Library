## [`SIntelHexSegment`]

A run of bytes at consecutive addresses.  A [`CIntelHex`] holds what a file gave it as an array of these
([`CArrayIntelHexSegments`]): after a file is read they are in address order and no two touch or overlap, so each is
a stretch of memory the file fills, with a gap the file says nothing about before the next.

### [`SIntelHexSegment::uiAddress`]

The address of the segment's first byte, 32 bits.

### [`SIntelHexSegment::cBytes`]

The segment's bytes: the byte at place n is the one for address uiAddress + n.  It is a large array, as a segment
can pass 64KB.  The [`CIntelHex`] initialises and frees it.

## [`CIntelHex`]

The bytes of an Intel HEX file, as segments in address order.  An Intel HEX file is text that says which bytes go at
which addresses: a record a line, each a colon and then hex digits for a count, a 16 bit address, a type, the data
and a checksum.  It is what ROM programmers and emulators take.  The assembler includes one in a program with it
([`CAsm65BaseAssembler::IncludeHex`]) and writes its image as one ([`CAsm65Image::Write`]).

Reading is driven in this order: Init; Read with a file's name, or Parse with the text; if that returned false,
GetError for why; otherwise the bytes, through the segments (NumSegments, GetSegment), one address (Get) or a range
copied out with a fill byte where the file has nothing (Fill); then Kill.  Writing is one static call, WriteFile,
which needs no object.

The record types it reads:

| Type | Record | What it does |
|------|--------|--------------|
| 00 | Data | Puts its bytes at the base address plus the record's 16 bit address. |
| 01 | End of file | Must be the last record; a file without one is an error. |
| 02 | Extended segment address | Sets the base address to its 16 bit value times 16. |
| 04 | Extended linear address | Sets the base address to its 16 bit value times 65,536. |
| 03, 05 | Start address | Ignored, after its checksum is checked. |

Addresses are 32 bits.  The segments are sorted by address and joined where one ends just where the next starts, so
the order of a file's records doesn't matter.  A byte given twice is an error, not the later one winning.

An error empties the object and leaves a message for GetError.  A record's fault is reported as `Line 3: Bad
checksum`, lines counted from 1, and so is a record whose data there is no memory for.  Three errors name no line:
`Could not read` and the file's name, when the file can't be read; `Address 00001000 is given more than once`, which
names the address at which a later run of bytes starts inside an earlier one, since the check is made after every
record is read; and `There is no memory to join the data at 00001000`.

### [`CIntelHex::macSegments`]

The segments.  While a file is being parsed they are in the order its records gave them; after a Read or Parse that
succeeded they are in address order with none touching.

### [`CIntelHex::mszError`]

The message of the last Read or Parse that failed; empty if it succeeded.

### [`CIntelHex::Init`]

Initialises the object with no segments and no error.

### [`CIntelHex::Kill`]

Frees every segment's bytes, the segments and the error.

### [`CIntelHex::Read`]

Reads the text file szFilename ([`CTextFile::Read`]) and parses it (Parse), replacing what the object held.

- Returns: false if the file couldn't be read or isn't a correct Intel HEX file; the object is then empty and
  GetError says why.

### [`CIntelHex::Parse`]

Replaces the object's bytes with those of the Intel HEX text szText.  It takes the text a line at a time, ending
at any platform's line end, drops the spaces and tabs at a line's end, skips empty lines, and gives each other line
to ParseRecord.  Then it sorts and joins the segments (Join).

- Returns: false if a record is wrong, a record follows the end of file record, there is no end of file record
  (the error then names the line after the last), a byte is given twice, or there is no memory for the bytes.

### [`CIntelHex::GetError`]

Returns the message of the last Read or Parse that failed, as text the object holds; the empty string if it
succeeded.

### [`CIntelHex::NumSegments`]

How many segments the object holds.

### [`CIntelHex::GetSegment`]

Returns the segment at place uiIndex, in address order from 0.  The index isn't checked: it must be less than
NumSegments.

### [`CIntelHex::IsEmpty`]

Whether the object holds no bytes: before a file is read, after an error, or after a file with no data.

### [`CIntelHex::GetLowAddress`]

Returns the lowest address the file gave a byte for.

- Returns: 0 if the object is empty, which is also a real address: ask IsEmpty.

### [`CIntelHex::GetEndAddress`]

Returns the address after the highest byte the file gave.  It is 64 bits because the end of a file that fills the
last address is one past what 32 bits hold.

- Returns: 0 if the object is empty.

### [`CIntelHex::Get`]

Gets the byte the file gave for uiAddress into puiByte, by looking through the segments in turn.

- Returns: false if the file gave none; puiByte is then left as it was.

### [`CIntelHex::Fill`]

Copies the range of uiLength addresses from uiAddress into puiDest: it sets every byte to uiFill, then copies in the
part of each segment that lies in the range.  It is how a ROM's image is made of a file.

- `uiFill`: the byte for an address the file gave nothing for; an erased ROM's is 0xFF.
- `puiDest`: uiLength bytes to fill.

### [`CIntelHex::WriteFile`]

Writes the uiLength bytes at puiBytes as an Intel HEX file that puts them at uiAddress onwards.  It is static.

- A data record has at most [`INTEL_HEX_WRITTEN_BYTES`] (32) bytes, and starts at an address that is a multiple of
  that, but for the first if uiAddress isn't one.
- A record whose bytes are all uiFill is left out, so an image that is mostly erased ROM makes a short file.
- An extended linear address record is written before a data record whose upper 16 address bits differ from the
  last one written; none is written while they are 0.
- The file ends with an end of file record, and has only that if every byte is uiFill.

It builds the whole text in memory and writes it with [`CTextFile::Write`].

- `uiFill`: the byte that needn't be written.
- Returns: false if the file couldn't be written.  If there is no memory for the text, no file is made or changed.

### [`CIntelHex::Clear`]

Frees every segment's bytes and empties the segments and the error, leaving the object as Init does.

### [`CIntelHex::ParseRecord`]

Checks one record and does what it says: adds a data record's bytes (Write), sets the base address, or notes that
the end of file record was seen.  It checks, in this order: the colon, the length (an odd count of characters, 11 to
521), the hex digits, that the count byte agrees with the length, that the bytes sum to 0, and the type.  The
first that fails is the error (Error).

- `szLine`: the record, which needn't be zero terminated.
- `uiLength`: how many characters the record has.
- `uiLine`: the line's number, for the error.
- `puiBase`: the base address the address records set and the data records add to.
- `pbEnd`: set to true by an end of file record.
- Returns: false, with the error set, if the record is wrong, its data would pass the last 32 bit address, or there is
  no memory for it.

### [`CIntelHex::Write`]

Adds uiLength bytes at uiAddress to the segments: to the end of the last segment if they start just where it ends,
which is the usual case of one record following another, or else as a new segment.  It doesn't look for bytes
given twice: Join does.

- Returns: false if there is no memory for the bytes.  None of them are added, though an empty segment may be left:
  ParseRecord empties the object.

### [`CIntelHex::Join`]

Sorts the segments by address, then goes through them joining each that starts just where the one before ends.
If one starts before the one before it ends, a byte was given twice: it empties the object and sets the error.

- Returns: false if a byte was given twice, or there is no memory to join two segments; either empties the object.

### [`CIntelHex::Error`]

Empties the object and sets the error to `Line`, the number uiLine, and szMessage.

- Returns: false, for the caller to return.

### [`CIntelHex::AppendRecord`]

Appends one record to pszDest as a line of text: the colon, the count uiLength, the low 16 bits of uiAddress, the
type uiType, the bytes, and the checksum that makes the record's bytes sum to 0, in upper case hex.

- Returns: false if there is no memory for the whole record; the text is then no use.

## [`CGuidClass`]

A GUID in Windows' layout, read from text in three forms.  The layout is Windows' `#!text GUID`: a 32 bit number,
two of 16 bits and eight bytes, sixteen bytes in all with no padding, so one can be copied to or from a Windows
structure.  WinInputLib names input devices with them ([`CRawInputDeviceDetail`]).

Init(sz) reads these forms, each with or without braces or parentheses round it:

- `3F2504E0-4F89-11D3-9A0C-0305E82C3301`, the usual one (Get8_4_4_4_12Format);
- `3F2504E04F8911D39A0C0305E82C3301`, 32 digits (Get32Format);
- `{0x3F2504E0,0x4F89,0x11D3,{0x9A,0x0C,0x03,0x05,0xE8,0x2C,0x33,0x01}}`, as C code writes one (Get0xFormat).

It has no Kill: there is nothing to free.  It has no compare either; two are compared as sixteen bytes.

Append writes the first of them in braces and lower case.

### [`CGuidClass::muiData1`]

The first eight hexadecimal digits, as a number.

### [`CGuidClass::muiData2`]

The next four digits, as a number.

### [`CGuidClass::muiData3`]

The four digits after those, as a number.

### [`CGuidClass::mauiData4`]

The last sixteen digits as eight bytes, in the order they are written: the first two digits are byte 0.

### [`CGuidClass::Init`]

Init(uiData1, uiData2, uiData3, puiData4) sets the four fields, copying eight bytes from puiData4.

Init(sz) reads the GUID from text with a [`CTextParser`].  It skips white space before the GUID, takes an opening
`{` or `(` if there is one, reads one of the three forms, and then needs the matching `}` or `)` if it took an
opening one.  Text after the GUID isn't looked at.  When it fails it clears the GUID to zeros.

- Returns: Init(sz) returns [`TRITRUE`] if it read a GUID, [`TRIFALSE`] if the text is empty, and [`TRIERROR`] if
  the text is none of the three forms or its closing bracket is missing.

### [`CGuidClass::Clear`]

Sets all sixteen bytes to zero.

### [`CGuidClass::Get32Format`]

Reads the second half of a GUID written as 32 digits with nothing between them, and sets the fields.  Init(sz)
calls it when the first run of digits it read was sixteen long.

- `pcParser`: the parser, just after the first sixteen digits.
- `uiValue`: those sixteen digits as a number: its top 32 bits are muiData1, then muiData2 and muiData3.
- Returns: false if sixteen more digits don't follow, in which case the fields aren't set.

### [`CGuidClass::Get8_4_4_4_12Format`]

Reads the rest of a GUID written with hyphens, after its first eight digits: a hyphen and four digits three times,
then a hyphen and twelve digits.  The first two groups are muiData2 and muiData3; the third and the twelve digits
are mauiData4's eight bytes.

- `pcParser`: the parser, just after the first eight digits.
- `uiValue`: those eight digits as a number, which becomes muiData1.
- Returns: false if a hyphen is missing or a group isn't exactly as long as it should be; the fields aren't set
  then.

### [`CGuidClass::Get0xFormat`]

Reads the rest of a GUID written as C code writes one, after its first number: a comma and a number twice, a
comma, then eight numbers with commas between them, in braces or parentheses of their own or in none.  Each number
is hexadecimal with `0x` before it.  A number too big for its field is cut to the field's size.

It sets muiData1, muiData2 and muiData3 before it reads the eight bytes, so when it fails part way the fields hold
some of the text; Init(sz) clears them then.

- `pcParser`: the parser, just after the first number.
- `uiValue`: the first number, which becomes muiData1.
- Returns: false if a comma, a number or the inner closing bracket is missing.

### [`CGuidClass::Append`]

Appends the GUID to psz as text in braces, in lower case: `{3f2504e0-4f89-11d3-9a0c-0305e82c3301}`.  Init(sz) reads it
back.

### [`CGuidClass::SetData4`]

Sets mauiData4 from its sixteen digits read as a number, the number's top byte first.

### [`CGuidClass::GetDashAndDigits`]

Reads a `-` and the hexadecimal digits after it.  Get8_4_4_4_12Format calls it for each group but the first.

- `puiValue`: gets the digits as a number.
- `uiNumDigits`: how many digits there must be.
- Returns: false if the `-` isn't next or there are fewer digits.

## [`CTypeConverter`]

Converts a value of one primitive type to another's by scaling its range.  There is one, the global
[`gcTypeConverter`], which [`TypeConverterInit`] fills at the start of a program.  A caller gives Do the two types and
a pointer to each value.

It doesn't cast.  It was made for colour and sound channels, where a value is a share of its type's range, and it
keeps the share:

- An integer made wider fills the new range: a [`uint8`] of 0xff becomes a [`uint16`] of 0xffff, and an [`int8`] of
  -128 an [`int16`] of -32768.  Made narrower it keeps its top bits.
- A float of 0 to 1 is an unsigned integer's whole range and -1 to 1 a signed one's, and a float outside that is
  clamped: 0.5 becomes a [`uint8`] of 127.  An integer made a float is the reverse: an [`int16`] of 32767 becomes 1.
- An unsigned integer made signed is halved, so that its range is the signed type's positive half: a [`uint8`] of 200
  becomes an [`int8`] of 100.  A signed one made unsigned is doubled, and a negative one becomes 0.
- An integer made into a type smaller than a byte is divided so that its highest values become the type's highest: a
  [`uint8`] of 0xff is a [`PT_bit`] of 1 and one of 0xfe is 0.  One of those types made into a smaller one keeps its
  top bits.

So it is wrong for counting numbers: a [`uint8`] of 3 becomes a [`uint16`] of 0x0303, not 3.

It is a table of functions, one for each pair of the eight integer types, the two floats, [`char8`] and the six types
smaller than a byte.  The table's filling is generated text ([`TypeConverter_Mapping.inl`]).  Not every pair converts:
90 of them have a function that only sets the user's error ([`gcUserError`]).  Those are a signed integer or a
[`uint64`] made a bit, a nybble, a nickle or six bits, and most pairs with a type smaller than a byte as the source.  Any other pair,
[`PT_bool`] and the vectors among them, has a function that does the same.

One pair of those types is missing from the table: [`int8`] to [`char8`].  It sets the error like an undefined pair,
though [`char8`] to [`int8`] and every other pair with either is there.  Tested: the destination is left as it was.

StandardLib's channel accessors and SupportLib's image accessors convert pixels and samples with it.

### [`CTypeConverter::mapvScaleTuncateConversion`]

The table: the function that converts to the type of the first index from the type of the second.  It has a row and a
column for every type below [`PRIMTIVE_CONVERTER_END`], which is more than the table converts; the entries with no
conversion point at a function that sets the user's error.

### [`CTypeConverter::Init`]

Sets every entry of the table to the function that sets the user's error, then sets the 288 pairs of
[`TypeConverter_Mapping.inl`].

### [`CTypeConverter::Kill`]

Does nothing: the table owns nothing.

### [`CTypeConverter::Do`]

Converts the value at pvSource, of the type eSource, to the type eDest and writes it at pvDest, by calling the table's
function for the pair.  The two may be the same type, which copies.

A pair with no conversion leaves pvDest untouched and sets the user's error: to `Conversion not defined for types` for
one of the 90 pairs, with `(invalid).` after it for a pair not in [`TypeConverter_Mapping.inl`], and with
`(out of bounds).` for a type past the table.  Nothing is returned, so a caller that
may pass such a pair checks the error.

- `pvDest`: where the converted value is written; it must have room for eDest.
- `pvSource`: the value to convert.

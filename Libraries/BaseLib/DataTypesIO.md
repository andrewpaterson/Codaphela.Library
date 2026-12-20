## [`SIOInt8`]

An int8 that saves and loads itself, gcDataTypesIO's "Byte".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds an int8, and its Save and Load write and read that value as
one byte, in the machine's byte order, through [`CFileWriter::WriteInt8`] and [`CFileReader::ReadInt8`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Byte", the pretty name of
PT_int8, and StandardLib calls them on an int8 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOInt8", the struct's name, and ClassSize returns sizeof(SIOInt8), the size
  of its int8.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Byte", not under this
  name.
- mVal holds the int8 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt8`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt8`]) and returns false if the file ended or the read
  failed.

## [`SIOInt16`]

An int16 that saves and loads itself, gcDataTypesIO's "Short".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds an int16, and its Save and Load write and read that value
as 2 bytes, in the machine's byte order, through [`CFileWriter::WriteInt16`] and [`CFileReader::ReadInt16`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Short", the pretty name of
PT_int16, and StandardLib calls them on an int16 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOInt16", the struct's name, and ClassSize returns sizeof(SIOInt16), the size
  of its int16.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Short", not under this
  name.
- mVal holds the int16 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt16`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt16`]) and returns false if the file ended or the read
  failed.

## [`SIOInt32`]

An int32 that saves and loads itself, gcDataTypesIO's "Int".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds an int32, and its Save and Load write and read that value
as 4 bytes, in the machine's byte order, through [`CFileWriter::WriteInt32`] and [`CFileReader::ReadInt32`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Int", the pretty name of
PT_int32, and StandardLib calls them on an int32 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOInt32", the struct's name, and ClassSize returns sizeof(SIOInt32), the size
  of its int32.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Int", not under this
  name.
- mVal holds the int32 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt32`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt32`]) and returns false if the file ended or the read
  failed.

## [`SIOInt64`]

An int64 that saves and loads itself, gcDataTypesIO's "Long".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds an int64, and its Save and Load write and read that value
as 8 bytes, in the machine's byte order, through [`CFileWriter::WriteInt64`] and [`CFileReader::ReadInt64`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Long", the pretty name of
PT_int64, and StandardLib calls them on an int64 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOInt64", the struct's name, and ClassSize returns sizeof(SIOInt64), the size
  of its int64.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Long", not under this
  name.
- mVal holds the int64 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt64`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt64`]) and returns false if the file ended or the read
  failed.

## [`SIOUInt8`]

A uint8 that saves and loads itself, gcDataTypesIO's "UByte".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a uint8, and its Save and Load write and read that value as
one byte, in the machine's byte order, through [`CFileWriter::WriteInt8`] and [`CFileReader::ReadInt8`].  It writes
with the unsigned overload of WriteInt8, which writes the same bytes as the signed one.

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "UByte", the pretty name of
PT_uint8, and StandardLib calls them on a uint8 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOUInt8", the struct's name, and ClassSize returns sizeof(SIOUInt8), the size
  of its uint8.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "UByte", not under this
  name.
- mVal holds the uint8 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt8`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt8`]) and returns false if the file ended or the read
  failed.

## [`SIOUInt16`]

A uint16 that saves and loads itself, gcDataTypesIO's "UShort".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a uint16, and its Save and Load write and read that value
as 2 bytes, in the machine's byte order, through [`CFileWriter::WriteInt16`] and [`CFileReader::ReadInt16`].  It
writes with the unsigned overload of WriteInt16, which writes the same bytes as the signed one.

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "UShort", the pretty name of
PT_uint16, and StandardLib calls them on a uint16 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOUInt16", the struct's name, and ClassSize returns sizeof(SIOUInt16), the
  size of its uint16.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "UShort", not
  under this name.
- mVal holds the uint16 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt16`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt16`]) and returns false if the file ended or the read
  failed.

## [`SIOUInt32`]

A uint32 that saves and loads itself, gcDataTypesIO's "UInt".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a uint32, and its Save and Load write and read that value
as 4 bytes, in the machine's byte order, through [`CFileWriter::WriteInt32`] and [`CFileReader::ReadInt32`].  It
writes with the unsigned overload of WriteInt32, which writes the same bytes as the signed one.

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "UInt", the pretty name of
PT_uint32, and StandardLib calls them on a uint32 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOUInt32", the struct's name, and ClassSize returns sizeof(SIOUInt32), the
  size of its uint32.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "UInt", not under
  this name.
- mVal holds the uint32 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt32`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt32`]) and returns false if the file ended or the read
  failed.

## [`SIOUInt64`]

A uint64 that saves and loads itself, gcDataTypesIO's "ULong".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a uint64, and its Save and Load write and read that value
as 8 bytes, in the machine's byte order, through [`CFileWriter::WriteInt64`] and [`CFileReader::ReadInt64`].  It
writes with the unsigned overload of WriteInt64, which writes the same bytes as the signed one.

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "ULong", the pretty name of
PT_uint64, and StandardLib calls them on a uint64 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOUInt64", the struct's name, and ClassSize returns sizeof(SIOUInt64), the
  size of its uint64.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "ULong", not
  under this name.
- mVal holds the uint64 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteInt64`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadInt64`]) and returns false if the file ended or the read
  failed.

## [`SIOBool`]

A bool that saves and loads itself, gcDataTypesIO's "Bool".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a bool, and its Save and Load write and read that value as
sizeof(bool) bytes, in the machine's byte order, through [`CFileWriter::WriteBool`] and [`CFileReader::ReadBool`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Bool", the pretty name of
PT_bool, and StandardLib calls them on a bool field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOBool", the struct's name, and ClassSize returns sizeof(SIOBool), the size
  of its bool.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Bool", not under this
  name.
- mVal holds the bool saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteBool`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadBool`]) and returns false if the file ended or the read
  failed.

## [`SIOChar8`]

A char8 that saves and loads itself, gcDataTypesIO's "Char".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a char8, and its Save and Load write and read that value as
one byte, in the machine's byte order, through [`CFileWriter::WriteChar`] and [`CFileReader::ReadChar`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Char", the pretty name of
PT_char8, and StandardLib calls them on a char8 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOChar8", the struct's name, and ClassSize returns sizeof(SIOChar8), the size
  of its char8.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Char", not under this
  name.
- mVal holds the char8 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteChar`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadChar`]) and returns false if the file ended or the read
  failed.

## [`SIOChar16`]

A char16 that saves and loads itself, gcDataTypesIO's "Widechar".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes
one struct for each primitive type: its one field, mVal, holds a char16, and its Save and Load write and read that
value as 2 bytes, in the machine's byte order, through [`CFileWriter::WriteWChar`] and [`CFileReader::ReadWChar`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Widechar", the pretty name of
PT_char16, and StandardLib calls them on a char16 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOChar16", the struct's name, and ClassSize returns sizeof(SIOChar16), the
  size of its char16.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Widechar", not
  under this name.
- mVal holds the char16 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteWChar`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadWChar`]) and returns false if the file ended or the read
  failed.

## [`SIOFloat32`]

A float32 that saves and loads itself, gcDataTypesIO's "Float".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes one
struct for each primitive type: its one field, mVal, holds a float32, and its Save and Load write and read that value
as 4 bytes, in the machine's byte order, through [`CFileWriter::WriteFloat`] and [`CFileReader::ReadFloat`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Float", the pretty name of
PT_float32, and StandardLib calls them on a float32 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOFloat32", the struct's name, and ClassSize returns sizeof(SIOFloat32), the
  size of its float32.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Float", not
  under this name.
- mVal holds the float32 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteFloat`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadFloat`]) and returns false if the file ended or the read
  failed.

## [`SIOFloat64`]

A float64 that saves and loads itself, gcDataTypesIO's "Double".  [`DATA_TYPE_IO_DEFINITION`] makes it, as it makes
one struct for each primitive type: its one field, mVal, holds a float64, and its Save and Load write and read that
value as 8 bytes, in the machine's byte order, through [`CFileWriter::WriteFloat`] and [`CFileReader::ReadFloat`].

Nothing makes one.  [`DataIOInit`] adds its Save and Load to [`gcDataTypesIO`] under "Double", the pretty name of
PT_float64, and StandardLib calls them on a float64 field of an object ([`CBaseObject::SavePrimitives`],
[`CBaseObject::LoadPrimitives`]): the field's address is taken as the struct's, which works because mVal is the
struct's only field and starts it.

[`DATA_TYPE_IO_DEFINITION`] writes its members, so they have no sections of their own:

- StaticClassName and ClassName return "SIOFloat64", the struct's name, and ClassSize returns sizeof(SIOFloat64), the
  size of its float64.  [`NAMED_CLASS`] writes these three.  [`gcDataTypesIO`] keeps the struct under "Double", not
  under this name.
- mVal holds the float64 saved and loaded.  In StandardLib's use it is an object's primitive field, seen through the
  struct.
- Save writes mVal to pcFileWriter ([`CFileWriter::WriteFloat`]) and returns false if it couldn't be written.
- Load reads mVal from pcFileReader ([`CFileReader::ReadFloat`]) and returns false if the file ended or the read
  failed.

## [`SIOVoid`]

A void field's stand-in, which saves and loads nothing: gcDataTypesIO's "Void".  It holds nothing, and its Save and
Load write and read nothing and return true.  [`DataIOInit`] adds them to [`gcDataTypesIO`] under "Void", the pretty
name of PT_void, so that a void type has an entry like every other primitive type.  The code doesn't settle whether
anything looks that entry up.

[`NAMED_CLASS`] writes StaticClassName and ClassName, which return "SIOVoid", the struct's name, and ClassSize, which
returns sizeof(SIOVoid): 1, as C++ gives an empty struct.

### [`SIOVoid::Save`]

Writes nothing.

- Returns: true.

### [`SIOVoid::Load`]

Reads nothing.

- Returns: true.

## [`SIOData`]

One byte of data that saves and loads itself, gcDataTypesIO's "Data".  It declares no field: its Save and Load write
and read the one byte at the struct's own address ([`CFileWriter::WriteData`], [`CFileReader::ReadData`]).
[`DataIOInit`] adds them to [`gcDataTypesIO`] under "Data", the pretty name of PT_Data, a one-byte type, so the byte
is that of a Data field of an object ([`CBaseObject::SavePrimitives`] takes the field's address as the struct's).
Nothing makes one itself.

[`NAMED_CLASS`] writes StaticClassName and ClassName, which return "SIOData", the struct's name, and ClassSize, which
returns sizeof(SIOData): 1, as C++ gives an empty struct, the byte Save writes.

### [`SIOData::Save`]

Writes the byte at the struct's address to pcFileWriter.

- Returns: false if it couldn't be written.

### [`SIOData::Load`]

Reads a byte from pcFileReader into the struct's address.

- Returns: false if the file ended or the read failed.

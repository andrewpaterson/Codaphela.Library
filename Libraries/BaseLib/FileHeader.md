## [`CFileHeader`]

The 256 bytes at the start of a file that say what wrote it.  A format puts one first in its file: the name
"Codaphela", the version of the libraries that wrote it, the writer's type (a name the format chooses for itself)
and the writer's version (the format's own version text).  A reader loads it and is told if the file is another
format's or another version's, before it reads anything that would mislead it.

The four fields are fixed arrays of characters that fill [`FILE_HEADER_SIZE`] bytes exactly, each a zero terminated
text with zeros after it.  The object is written and read as its bytes in memory, so the header is the same on every
target.

[`CPackFiles`] is its one user: [`CPackFiles::WriteHeader`] calls Save and [`CPackFiles::ReadHeader`] calls Load.

It has no Init or Kill: Save and Load each fill the whole object.

### [`CFileHeader::mszCodaphela`]

The name [`ENGINE_NAME`], "Codaphela": the first bytes of the file.  Save sets it.  Load doesn't check it.

### [`CFileHeader::mszEngineVersion`]

The version of the libraries that wrote the file, [`ENGINE_VERSION`].  Save sets it.  Load doesn't check it;
IsEngineVersion compares it.

### [`CFileHeader::mszWriterType`]

The writer's type: the name of the format, as its writer gave it to Save.  Load checks it.

### [`CFileHeader::mszWriterVersion`]

The writer's version: the format's version, as text, as its writer gave it to Save.  Load checks it.

### [`CFileHeader::Load`]

Reads the 256 bytes from pcReader into this header and checks that the file is the expected format, comparing the
whole text of the version first and then of the type.  It logs an error that says which differed, with what was
expected and what was read.  It checks neither the name nor the libraries' version.

- `szExpectedWriterType`: the type the file must have.
- `szExpectedWriterVersion`: the version the file must have.
- Returns: false if the bytes couldn't be read, or the version or the type isn't the expected one.

### [`CFileHeader::Save`]

Fills the header in and writes its 256 bytes to pcWriter: zeros everywhere, then the name, the libraries' version,
szWriterType and szWriterVersion, each cut to fit its field ([`StrCpySafe`]): 107 characters for the type and for
the version.

- Returns: false if the bytes couldn't be written.

### [`CFileHeader::GetEngineVersion`]

Returns the libraries' version in the header, as text in the header itself.  Nothing calls it.

### [`CFileHeader::GetWriterVersion`]

Returns the writer's version in the header, as text in the header itself.  Nothing calls it.

### [`CFileHeader::GetWriterType`]

Returns the writer's type in the header, as text in the header itself.  Nothing calls it.

### [`CFileHeader::IsWriterType`]

Whether the header's writer type is exactly szWriterType.

### [`CFileHeader::IsEngineVersion`]

Whether the header's libraries' version is exactly szEngineVersion.  Nothing calls it.

### [`CFileHeader::IsWriterVersion`]

Whether the header's writer version is exactly the text given.  The header declares its parameter as
szEngineVersion, but it is the writer's version that is compared.

### [`CFileHeader::CheckHeaderSize`]

Whether the class is [`FILE_HEADER_SIZE`] bytes, as the compiler laid it out.  Save and Load call it first and
don't touch the file if it fails.

### [`CFileHeader::FailHeaderSize`]

Logs an error that the class's size isn't the expected one, with both sizes, in the name of the function szMethod.

- Returns: false, for Save and Load to return.

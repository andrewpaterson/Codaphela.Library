## [`CTextFile`]

A text file read whole into memory, or a text written as a file.  The text is a [`CLargeChars`], so it is zero
terminated and can pass 64KB on the W65C816.  It is how most of the libraries read a file they are going to parse,
and write one they have built as a string: the XML and YAML readers, the IDE's project files and refactorings, the
assembler's reports.

To read: Init, Read with a file's name, then Text and Length, or mcText itself, for the text; then Kill.  To write:
Init, build the text in mcText (or Init with the text), Write with a file's name, then Kill.  Both fields are public,
and callers use mcText as the string it is.

The file's bytes are taken as they are: there is no encoding, and line ends are the file's.  PassifyNewlines takes
the carriage returns out, for a caller that wants each line to end in a newline alone, as [`CTextParser`] does.
Write writes the text as it is, with no line ends changed.  A file with a zero byte in it reads whole, and Length is
the file's, but the text ends at that byte for whatever reads it as a C string.

For a file read as bytes, not text, there is [`CNaiveFile`].

Its traps:

- Write of an empty text returns false, though it has made the empty file: writing no bytes to a [`CDiskFile`]
  fails.
- Read(pcAbstractFile) doesn't check for NULL.

### [`CTextFile::mszFilename`]

The name of the file last read or written by name.  Read(szFilename) and Write set it; nothing else in the class
reads it.

### [`CTextFile::mcText`]

The text: what Read read, or what the caller builds for Write.  It is public, and callers append to it, parse it and
take it over as they would any string.

### [`CTextFile::Init`]

Initialises the object with no file name and, for Init(), an empty text, or, for Init(szText), a copy of szText.

- Returns: Init() returns the object itself, so a call can be chained on it; Init(szText) returns nothing.

### [`CTextFile::Kill`]

Frees the text and the name (KillExceptBuffer).

### [`CTextFile::KillExceptBuffer`]

Frees the name only.  Kill calls it after freeing the text; nothing else does.

### [`CTextFile::Read`]

Reads a whole file as the text, replacing the text the object had.  Read(szFilename) remembers the name and reads
the disk file of that name.  Read(pcAbstractFile) opens the file it is given, which must be closed, sets the text's
length to the file's size, reads the file's bytes into it, closes the file, and kills and frees it if it is marked
for that ([`CFileBasic::Kill`]).  It doesn't check that the text could be made that long.

An empty file reads as an empty text and returns true.

- Returns: false if szFilename is NULL, the file couldn't be opened, or not every byte could be read; the text is
  then empty, but for a file that couldn't be opened, which leaves the text as it was.

### [`CTextFile::Read(CFileBasic*)`]

Reads a whole file as Read(pcAbstractFile) does, but the file stays the caller's: it is left closed and isn't killed,
so it can be read again.  [`CObjectConverterText::Convert`] reads its source's file with it.

- Returns: as the others.

### [`CTextFile::Write`]

Writes the text to the disk file szFilename, replacing it, and remembers the name.  It writes the text's characters
without the terminating zero, with one [`CFileWriter::WriteData`].

That write fails for no bytes: an empty text makes an empty file and returns false.

- Returns: false if szFilename is NULL, or the file couldn't be opened, written or closed.

### [`CTextFile::Text`]

Returns the text, zero terminated: Text() from its start, and Text(iOffset) from iOffset characters in
([`CChars::Text`]).  It is the object's own, until the text is next changed.

### [`CTextFile::Length`]

How many characters the text has, the terminating zero not counted.  After Read it is the file's size in bytes.

### [`CTextFile::PassifyNewlines`]

Takes every carriage return out of the text ([`CChars::PassifyNewlines`]), so that a Windows file's lines end in a
newline alone.  A carriage return that isn't followed by a newline is taken out too, not made a newline.  It
works on the text up to its first zero byte.

### [`CTextFile::Dump`]

Prints the text through [`CChars::Dump`].  Nothing calls it.

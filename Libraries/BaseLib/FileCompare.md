## [`CFileCompare`]

Compares a file with another file or with memory, and says how they differ.  TestLib's file asserts
([`PrivateAssertFile`] and [`PrivateAssertFileMemory`]) are its only users: they compare an expected file with what a
test wrote, and show the two texts it fills when they differ.

It reads each file whole into memory ([`CNaiveFile::Read`]) and hands the bytes to [`MemCompare`], which writes the
differences.  The caller gives two strings, psz1 for the first file and psz2 for the second (or the memory), already
initialised; the compare appends to them and the caller frees them.  What they get:

- A file that is there and one that isn't: `<name> exists` in one and `<name> does not exist` in the other.
- Sizes that differ: `<name> size [<n>]` in each, and no bytes are compared.
- Bytes that differ: the two names, then `0x<offset>:[0x<byte>]` for each of the first 16 differences, then
  `... <n> more differences` if there are more.

[`MemCompare`] means to pad the shorter name with spaces so the two lists line up, but when the second name is the
longer it pads the second again, not the first.

### [`CFileCompare::Compare`]

Compares the file szName1 with another and returns whether they are the same.  The overloads differ in what the second
is:

- `Compare(szName1, szName2, psz1, psz2)` reads both files.  If neither is there they count as the same; TestLib
  checks first that the expected file is there for that reason.
- `Compare(szName1, pvMemory, iLength, psz1, psz2)` compares the file with iLength bytes at pvMemory, named "Memory"
  in the texts.  A missing file and a NULL pvMemory count as the same.  A missing file with memory differs: psz1 gets
  `<name> does not exist` and psz2 "Memory is NOT NULL".  So does a file with a NULL pvMemory: `<name> exists` and
  "Memory is NULL".  In the paths that return early this overload doesn't Kill its CNaiveFile, so the copy of the
  file's name that [`CNaiveFile::Read`] made is not freed.
- The protected one, given both names, buffers and lengths, only calls [`MemCompare`]; the other two call it once they
  have both buffers.

Two empty files, or an empty file and zero bytes of memory, are the same.

- Returns: true if the two are the same, as above; false otherwise, with the differences appended to psz1 and psz2.

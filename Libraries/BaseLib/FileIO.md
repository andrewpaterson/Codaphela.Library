## [`CFileIO`]

CFileReader's and CFileWriter's typed reads and writes, in one class.  It adds nothing of its own: it joins
[`CFileReader`] and [`CFileWriter`] so that one object can both read and write integers, floats, strings and CChars.
Each of those builds its typed calls on one pure virtual function, [`CFileReader::Read`] and [`CFileWriter::Write`],
which CFileIO leaves pure: a class derived from it says where the bytes come from and go.

[`CFileBasic`] is the one most code uses: it passes the bytes to an open [`CAbstractFile`] it is given (a
[`CDiskFile`], a [`CMemoryFile`]), and is what a file's reader or writer is handed.  [`CChunkFileFileSystem`] and
[`CDurableFile`] derive from CFileIO too, each with a Read and Write of its own.

## [`CFilePosIndex`]

A place in a set of files: a file's number and a byte offset into it.  The indexed data files ([`CIndexedFiles`]) keep
their data in numbered files, each holding elements of one size; CFilePosIndex names a place in them by bytes, and
[`CFileDataIndex`] by element.

[`CIndexedDataDescriptor`] keeps one for the data it describes, with the data's size, and turns it into a
[`CFileDataIndex`] when the files need one ([`CIndexedDataDescriptor::GetFileDataIndex`]).
[`CIndexedFilesEvicting::WriteThroughData`] makes one from the [`CFileDataIndex`] that writing the data gave.

No file is muiFile set to MAX_UINT32 (-1 as a uint32): Init without arguments sets that, and HasFile tests it.  The
class has no constructor, so a CFilePosIndex holds whatever its memory held until it is initialised.

### [`CFilePosIndex::mulliFilePos`]

The offset into the file, in bytes from its start.  Init(void) sets it to -1, Kill to 0.

### [`CFilePosIndex::muiFile`]

The file's number among the indexed files ([`CIndexedFile::GetFileIndex`]), or MAX_UINT32 for none.

### [`CFilePosIndex::Init`]

Initialises the index.  Init(void) makes it name no file: muiFile MAX_UINT32 and mulliFilePos -1.  Init(uiFile,
ulliFilePos) sets both, as SetIndex does.

### [`CFilePosIndex::Kill`]

Sets muiFile to MAX_UINT32, so it names no file, and mulliFilePos to 0.  It frees nothing.  Nothing calls it.

### [`CFilePosIndex::HasFile`]

Whether it names a file: muiFile isn't MAX_UINT32.

### [`CFilePosIndex::SetIndex`]

Sets the file's number and the offset.  [`CIndexedDataDescriptor::SetIndexes`] calls it.

### [`CFilePosIndex::ToFileDataIndex`]

Makes the [`CFileDataIndex`] of the same place, for elements of uiDataSize bytes: the same file, and the offset
divided by uiDataSize as the element's index.  The index is cut to 32 bits without a check.

- `uiDataSize`: the size of each element in the file.
- Returns: the element's index; one naming no file if this names none, or if the offset isn't a multiple of
  uiDataSize, which it also logs as an error.

## [`CFileDataIndex`]

A place in a set of files: a file's number and an element's index in it.  The indexed data files ([`CIndexedFiles`])
keep their data in numbered files, each holding elements of one size, so an element is found by its file's number and
its index there.  [`CIndexedFiles::WriteNew`] returns one for the element it wrote, and [`CIndexedFiles::Read`],
[`CIndexedFiles::WriteExisting`] and [`CIndexedFiles::Delete`] take one.  Multiplied by the element's size it is the
byte offset a [`CFilePosIndex`] holds (ToFilePosIndex).

The index tree's file nodes keep one each for where the node is written ([`CIndexTreeNodeFile`], and its children
through [`CIndexTreeChildNode`]).  [`CIndexTreeFile::WriteRootFileIndex`] writes the root node's one to the root file
as its bytes, and [`CIndexTreeFile::ReadRootFileIndex`] reads it back, so its layout, two uint32s, the index then the
file, is part of that file.

No file is muiFile set to MAX_UINT32: Init without arguments sets that, and HasFile tests it.  The class has no
constructor, so a CFileDataIndex holds whatever its memory held until it is initialised.

### [`CFileDataIndex::muiIndex`]

The element's index in the file, counted in elements of the file's size, not in bytes.  Init(void) sets it to
MAX_UINT32, Kill to 0.

### [`CFileDataIndex::muiFile`]

The file's number among the indexed files ([`CIndexedFile::GetFileIndex`]), or MAX_UINT32 for none.

### [`CFileDataIndex::Init`]

Initialises the index.  Init(void) makes it name no file: muiFile and muiIndex both MAX_UINT32.  Init(uiFile, uiIndex)
sets both, as SetIndex does.

### [`CFileDataIndex::Kill`]

Sets muiFile to MAX_UINT32, so it names no file, and muiIndex to 0.  It frees nothing.  Nothing calls it.

### [`CFileDataIndex::HasFile`]

Whether it names a file: muiFile isn't MAX_UINT32.

### [`CFileDataIndex::SetIndex`]

Sets the file's number and the element's index: SetIndex(uiFile, uiIndex) from the two, SetIndex(pcSource) from
another CFileDataIndex.  Nothing calls either.

### [`CFileDataIndex::Equals`]

Whether pcOther names the same file and the same element.  [`CIndexTreeFile::WriteBackPathWriteThrough`] and
[`CIndexTreeFile::WriteBackPathCaching`] use it to see whether writing a node moved it, so that its parent, which
holds its index, is marked to be written again.

### [`CFileDataIndex::ToFilePosIndex`]

Makes the [`CFilePosIndex`] of the same place: the same file, and the element's index times uiDataSize as the byte
offset.

- `uiDataSize`: the size of each element in the file.
- Returns: the byte position; one naming no file if this names none.

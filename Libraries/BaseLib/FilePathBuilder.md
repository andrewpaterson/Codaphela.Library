## [`CFilePathBuilder`]

Joins names into one path, putting the system's file separator between them.  It is for a call that needs a path built
from a subdirectory and a file name and then has no more use for it: [`CIndexedFiles::Init`] and
[`CIndexTreeFile::Init`] build their descriptor and root file names with it, pass them to [`CDurableFile::Init`],
which copies them, and then Kill it.

The separator is FILE_SEPARATOR, a backslash on Windows and '/' elsewhere.  Each name is added as
[`CFileUtil::AppendToPath`] adds it: an empty name is skipped, and no separator is added after a path that already
ends with one.

The path belongs to the builder: Build returns its text, which Kill frees.

### [`CFilePathBuilder::szPath`]

The path Build joined, kept until Kill frees it.

### [`CFilePathBuilder::Build`]

Starts a new path and appends each name to it, from szElements through the names after it, up to the first NULL.  The
list must end with a NULL.  The first NULL ends the list wherever it is, so a NULL szElements gives an empty path and
the names after it are left out.  [`CIndexTreeFile::Init`] and [`CIndexedFiles::Init`] pass their subdirectory, which
may be NULL, through NullToEmpty for that reason.

Build starts the path again without freeing the one before, so building twice without a Kill between loses the first
path's memory.

- `szElements`: the first name; the rest follow it as further `const char*` arguments, ending with NULL.
- Returns: the path's text, owned by the builder until Kill; NULL if there is no memory for the whole of it, as a path
  without its end is another file's.  Kill is still called.

### [`CFilePathBuilder::Kill`]

Frees the path.  A pointer Build returned is not valid after it.

## [`CXMLFile`]

An XML file read into a markup tree, its entities' files with it.  It holds a [`CMarkup`] and fills it from a file:
Init, Read, walk the tree from the markup's root tag, Kill.  It is how nearly every XML file in the projects is read:
solutions and projects, settings, circuits, device descriptions.

Read does what a [`CXMLParser`] alone doesn't:

- It reads the file and turns its line ends into line feeds, which the text parser needs.
- It makes the entities the file's DOCTYPE declared into substitutes of the document.  An internal entity (`<!ENTITY
  who "World">`) becomes a text.  An external one (`<!ENTITY part SYSTEM "part.xml">`) names another XML file, from the
  directory of the file that declares it.  That is read into a document of its own, with its own entities, in the same
  way.
- It joins each `&name;` of the main file, and of the files it includes, to what the name stands for
  ([`CMarkupDoc::FixReferences`]), so that the tree reads as if the entity's text or the other file's root element were
  written there.

An entity's file name comes from the XML, which may be anyone's, so it is checked ([`CFileUtil::IsPathBelow`]): a name
that leads out of the directory given to Read fails the read, unless the program lets Read include files from any
folder.  A file that includes itself, or one that is including it, always fails the read.  Nothing limits how many
files a file may include, or how often it includes the same one.

One object reads one file: a second Read fails, as the tree has a root already.  Kill and Init between.

Not done, or wrong:

- The parse's errors mostly have no message ([`CXMLParser`]), so a false from Read for a file that exists says only
  that it isn't XML this parser reads.
- Write isn't written.  [`CXMLWriter`] writes XML.

### [`CXMLFile::mcMarkup`]

The tree.  After a Read that returned true its root tag is the file's root element ([`CMarkup::GetRootTag`]).  After
one that returned false it may hold part of a tree, and is only to be killed.

### [`CXMLFile::Init`]

Initialises the markup, empty.

### [`CXMLFile::Kill`]

Kills the markup, which frees the whole tree.

### [`CXMLFile::Read`]

Two functions.  The public one, Read(szFilename, szDirectory, bAnyFolder), reads the XML file szFilename of the
directory szDirectory into the markup, then its external entities' files, and joins the references of the main document
and of those it refers to.

The private one, Read(szFilename, pcDoc, pszDirectory, psIncluder, bAnyFolder), reads one file into one document:
reads the text, turns its line ends into line feeds, parses it with a [`CXMLParser`] logging to the global logger, and
makes its entities (Entities, which reads their files through this function again).  The public one calls it for the
main file.

- `szFilename`: the file's name, which is also the name the parser's messages use.  An included file's is from
  pszDirectory too, unless it is an absolute path.
- `pcDoc`: the document to fill.
- `pszDirectory`: the public one's szDirectory, for an included file too.
- `psIncluder`: the file whose entity names this one, or NULL for the main file, whose name is the program's own and
  isn't checked.
- `bAnyFolder`: whether an entity may name a file outside the directory, by a path that leads out of it or an absolute
  one.  False if the public one isn't given it.
- Returns: true; false if the file or one of its entities' files can't be read, is outside the directory or is being
  read already (an error naming the path is logged), if one doesn't parse, or, from the public one, if a reference
  names an entity that wasn't declared.

### [`CXMLFile::ReadIfThere`]

Reads the XML file at szPath, for a program's settings, which aren't there until they are first written.  It splits the
path into the name and directory that Read takes.

- `szPath`: the file's path, with or without a directory.
- `szRoot`: the name its root element must have.
- Returns: the root tag, which is the markup's and goes with it at Kill; NULL if there is no such file, which logs
  nothing, if it can't be read, or if its root has another name.

### [`CXMLFile::Entities`]

Makes each entity pcXMLParser read from its DOCTYPE into a substitute of the document it parsed.  An internal entity
becomes a [`CMarkupSubText`] with its text.  An external one becomes a [`CMarkupSubDoc`] with a new document, which
the file the entity names is read into at once (the private Read, so that file's entities are made too).

- `pszDirectory`: the directory given to Read.  An entity's file name is from that of the file that declares it.
- `psReading`: the file whose entities they are, and those that include it.
- `bAnyFolder`: whether their files may be outside pszDirectory.
- Returns: true; false as soon as one entity's file can't be read or parsed, with the entities after it not made.

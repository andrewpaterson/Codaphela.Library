## [`CXMLFile`]

An XML file read into a markup tree, its entities' files with it.  It holds a [`CMarkup`] and fills it from a file:
Init, Read, walk the tree from the markup's root tag, Kill.  It is how nearly every XML file in the projects is read:
solutions and projects, settings, circuits, device descriptions.

Read does what a [`CXMLParser`] alone doesn't:

- It reads the file and turns its line ends into line feeds, which the text parser needs.
- It makes the entities the file's DOCTYPE declared into substitutes of the document.  An internal entity (`<!ENTITY
  who "World">`) becomes a text.  An external one (`<!ENTITY part SYSTEM "part.xml">`) names another XML file in the
  same directory or below it, which is read into a document of its own, with its own entities, in the same way.
- It joins each `&name;` of the main file to what the name stands for ([`CMarkupDoc::FixReferences`]), so that the
  tree reads as if the entity's text or the other file's root element were written there.

An entity's file name comes from the XML, which may be anyone's, so it is checked ([`CFileUtil::IsPathBelow`]): a name
that leads out of the directory fails the read, unless the program lets Read include files from any folder.  A file
that includes itself, or one that is including it, always fails the read.  Nothing limits how many files a file may
include, or how often it includes the same one.

One object reads one file: a second Read would add to a tree that has a root already.  Kill and Init between.

Not done, or wrong:

- References inside an included file aren't joined: only the main document's are.  An `&name;` written in an external
  entity's file stays a named reference and reads as nothing (tested).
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

### [`CXMLFile::Read(const char*, const char*, bool)`]

Reads the XML file szFilename of the directory szDirectory into the markup, then its external entities' files, and
joins the main document's references.

- `szFilename`: the file's name, which is also the name the parser's messages use.
- `szDirectory`: the directory the file is in, and the one its external entities' files are looked for in.  It is made
  a full path first.
- `bAnyFolder`: whether an entity may name a file outside szDirectory, by a path that leads out of it or an absolute
  one.  False if it isn't given.
- Returns: true; false if the file or one of its entities' files can't be read or mayn't be included (an error naming
  the path is logged),
  if one doesn't parse, or if a reference names an entity that wasn't declared.

### [`CXMLFile::Write`]

Returns false: writing isn't written.  Nothing calls it.

### [`CXMLFile::Entities`]

Makes each entity pcXMLParser read from its DOCTYPE into a substitute of the document it parsed.  An internal entity
becomes a [`CMarkupSubText`] with its text.  An external one becomes a [`CMarkupSubDoc`] with a new document, which
the file the entity names is read into at once (the private Read, so that file's entities are made too).

- `pszDirectory`: where the entities' files are.
- `psReading`: the file whose entities they are, and those that include it.
- `bAnyFolder`: whether their files may be outside pszDirectory.
- Returns: true; false as soon as one entity's file can't be read or parsed, with the entities after it not made.

### [`CXMLFile::Read(const char*, CMarkupDoc*, CChars*, CXMLFile::SReading*, bool)`]

Reads one file into one document: reads the text, turns its line ends into line feeds, parses it with a [`CXMLParser`]
logging to the global logger, and makes its entities (Entities, which reads their files through this function again).
The public Read calls it for the main file.

- `pcDoc`: the document to fill.
- `psIncluder`: the file whose entity names this one, or NULL for the main file, whose name is the program's own and
  isn't checked.
- Returns: true; false if the file is outside the directory, is being read already or can't be read, with an error
  logged, or doesn't parse, or one of its entities
  fails.

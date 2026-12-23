## [`CYAMLFile`]

A YAML file read into a markup tree, as CXMLFile reads an XML file.  It holds a [`CMarkup`] and fills it from a file
with a [`CYAMLParser`]: Init, Read, walk the tree from the markup's root tag, Kill.  [`CXMLFile`] is the same thing
for XML.  The HCP65 IDE's index reads the website's `mkdocs.yml` with it.

The tree is the shape the JSON parser makes, which [`CYAMLParser`] describes: a mapping is a tag, its plain values are
attributes, and its mappings and sequences are child tags.

One object reads one file: Kill and Init before another.  There is no writer.

### [`CYAMLFile::mcMarkup`]

The tree.  After a Read that returned true its root tag is the document's root mapping or sequence, a tag with no
name; an empty document has no root tag.  After a Read that returned false it may hold part of a tree, and is only to
be killed.

### [`CYAMLFile::Init`]

Initialises the markup, empty.

### [`CYAMLFile::Kill`]

Kills the markup, which frees the whole tree.

### [`CYAMLFile::Read`]

Reads the YAML file szFilename of the directory szDirectory into the markup: reads the text, turns its line ends into
line feeds, and parses it.  The form without a logger logs to the global one ([`gcLogger`]).

- `szFilename`: the file's name, which is also the name the parser's errors start with.
- `szDirectory`: the directory the file is in.  It is made a full path first.
- `pcLogger`: where the errors go: that the file couldn't be read, and the parser's, each with its line.
- Returns: true; false if the file can't be read or isn't YAML the parser reads.

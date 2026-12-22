## [`CPropertiesFile`]

A file of name = value lines, kept as a map of strings.  The file is text, a property a line: a name, which is an
identifier, then `=`, then the value, which is the rest of the line.  A name on a line by itself is a property
whose value is empty.  In memory the properties are a [`CMapStringString`] from name to value.

It is driven in this order: Init with the file's name, which reads nothing; Read to load the file, or Set to make
properties; Get and Set as needed; Write to save them; Kill.  Names are case sensitive, and a name set or read twice
keeps the last value.

Only the tests use it, and Read is not safe on a file a person wrote.  Its bugs:

- Read never returns for a file whose last line has a value and no newline after it.
- Read never returns for a file with a line that starts with something that is neither a name nor `=`: a comment, a
  digit, or what follows a name with a dot in it (`A.b = 1`).  Nothing steps over such a line.
- A line that ends at its `=` takes the next line as its value: `A=` followed by `B=2` reads as one property, A,
  with the value `B=2`.  If it is the file's last line the property is dropped.
- The spaces before a value are dropped and those after it are kept.

There are no comments, no quotes and no escapes: a value can't start with a space or hold a newline.

### [`CPropertiesFile::mcProperties`]

The properties: a map from each name to its value, both copied into the map, sorted by name.  A property with no
value has the empty string.

### [`CPropertiesFile::mszName`]

The file's name, which Init copied.  Read and Write open the file by it.

### [`CPropertiesFile::Init`]

Copies the file's name and initialises the map with no properties.  It doesn't open or read the file.

### [`CPropertiesFile::Kill`]

Frees the map and the name.  It doesn't write anything.

### [`CPropertiesFile::Get`]

Returns the value of the property szProperty, as the text the map holds: until the property is set again or the
object killed.

- Returns: NULL if there is no such property; the empty string for one with no value.

### [`CPropertiesFile::Set`]

Puts the property szProperty in the map with a copy of szValue, replacing the value it had.  Nothing is written to
the file until Write.  A NULL value or an empty name is refused by the map ([`CMapStringString::Put`]), which this
function doesn't report.

### [`CPropertiesFile::Read`]

Reads the file ([`CTextFile::Read`]) and adds its properties to the map, on top of any already there.  It takes
the carriage returns out of the text, so that every line ends at a newline, then takes the lines one by one with a
[`CTextParser`]:

- A name, `=` and text: the property, with the text from the first character after the `=` that isn't white space
  up to the end of the line.
- A name alone: the property, with an empty value.
- `=` and text with no name: nothing.
- An empty line: nothing.

White space between lines and before a name is skipped, which is how a line that ends at its `=` comes to take the
next line: the newline is white space too.  The class's text lists the files it never returns for.

A name is read into a buffer of 1,024 bytes on the stack, with no check of its length.

- Returns: false only if the file couldn't be read.  It returns true for a file it stopped part of the way through.

### [`CPropertiesFile::Write`]

Writes the properties to the file, replacing it ([`CTextFile::Write`]): a line each, in the map's order, which is
sorted by name, as `name = value`, or the name alone if the value is empty.

With no properties there is no text to write, and writing none to a disk file fails: it makes an empty file and
returns false.

- Returns: false if the file couldn't be written.

### [`CPropertiesFile::NumProperties`]

How many properties the map holds.

### [`CPropertiesFile::Print`]

Appends the properties to pszDest exactly as Write writes them to the file: a line each, in order of name.

### [`CPropertiesFile::Dump`]

Prints the properties, as Print makes them, through [`CChars::DumpKill`].  Nothing calls it.

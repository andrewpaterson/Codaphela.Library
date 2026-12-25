## [`CPropertiesFile`]

A file of name = value lines, kept as a map of strings.  The file is text, a property a line: a name, which is an
identifier, then `=`, then the value, which is the rest of the line.  A name on a line by itself is a property
whose value is empty.  In memory the properties are a [`CMapStringString`] from name to value.

It is driven in this order: Init with the file's name, which reads nothing; Read to load the file, or Set to make
properties; Get and Set as needed; Write to save them; Kill.  Names are case sensitive, and a name set or read twice
keeps the last value.

A line that is none of these gives no property and is skipped, with nothing logged: a comment, a line that starts with
a digit, a name with a dot in it (`A.b = 1`).  The spaces before a value are dropped and those after it are kept.
There are no quotes and no escapes: a value can't start with a space or hold a newline, and a `#` or `//` after an `=`
is part of the value.  Only the tests use the class.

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

Reads the file ([`CTextFile::Read`]) and adds its properties to the map, on top of any already there.  It makes every
line end a newline ([`CChars::PassifyNewlines`]), then takes the lines one by one ([`CPropertiesFile::ReadLine`]):

- A name, `=` and text: the property, with the text from the first character after the `=` that isn't white space
  up to the end of the line.
- A name alone: the property, with an empty value.
- A name and `=` with nothing after it: the same.
- Anything else: nothing.

The last line needs no newline after it.

- Returns: false if the file couldn't be read, or if a line is longer than a [`size`] counts (65,534 characters on the
  W65C816): the other lines' properties are still added.

### [`CPropertiesFile::ReadLine`]

Puts the property one line of the file gives in the map, if it gives one.  White space before the name is skipped as
C++ skips it, comments with it; between the `=` and the value only spaces and tabs are, so a value may start with `//`.

- `szLine`: the line, in the file's text.
- `uiLength`: its length without the newline.

### [`CPropertiesFile::Write`]

Writes the properties to the file, replacing it ([`CTextFile::Write`]): a line each, in the map's order, which is
sorted by name, as `name = value`, or the name alone if the value is empty.

With no properties it makes an empty file.

- Returns: false if the file couldn't be written.

### [`CPropertiesFile::NumProperties`]

How many properties the map holds.

### [`CPropertiesFile::Print`]

Appends the properties to pszDest exactly as Write writes them to the file: a line each, in order of name.

### [`CPropertiesFile::Dump`]

Prints the properties, as Print makes them, through [`CChars::DumpKill`].  Nothing calls it.

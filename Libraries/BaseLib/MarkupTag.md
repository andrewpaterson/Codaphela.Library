## [`STagIterator`]

Where a walk of a tag's child tags has got to.  A caller declares one, gives it to [`CMarkupTag::GetTag`] to start a
walk and to [`CMarkupTag::GetNextTag`] for each tag after, until that returns NULL, and reads nothing in it.

GetTag sets all three fields, so it needs no initialising.  It belongs to the tag the walk started on: the same tag is
given the GetNextTag calls.

### [`STagIterator::iIndex`]

The index, among all of the tag's children, of the child the walk last returned.  [`ARRAY_ELEMENT_NOT_FOUND`] before
the first, so that the search starts at child 0.

### [`STagIterator::mpcCurrent`]

The tag the walk last returned, or NULL if the walk has found none.  A walk by name takes the name to look for next
from it.

### [`STagIterator::bNamed`]

Whether the walk is by name ([`CMarkupTag::GetTag`] with a name) or over every child tag.

## [`CMarkupTag`]

An element of a markup tree: its name, its attributes and its children.  It is the node a program reading a parsed
file works with: an XML element, a JSON object or array, a YAML mapping or sequence.

What it holds:

- A name, which may be empty: an element of a JSON array has none, nor has a JSON or YAML root.
- Attributes, in the order they were added.  Each has a value, a type and a name, and the name may be missing.  An XML
  attribute is a named string.  A JSON or YAML value that isn't an object or array is an attribute of the tag it is
  in: a named one in an object, an unnamed one in an array.  The type says what the value points at:
  [`PT_char8Pointer`] a zero terminated string, [`PT_Number`] a [`CNumber`], [`PT_bool`] a bool, and [`PT_void`]
  nothing, for a null.
- Children, in the file's order: tags, texts ([`CMarkupText`]) and references to entities ([`CMarkupReference`]).

How it is read.  Child tags are found by name with GetTag, and walked with an [`STagIterator`] and GetNextTag.
Attributes are read by name (GetStringAttribute, GetInt32Attribute and the rest) or by index.  The text inside an
element is read with GetText.  A reference joined to an included file reads as that file's root tag, and one joined to
a text as that text, so a caller doesn't see them.

The typed attribute readers (GetInt32Attribute, GetBoolAttribute, GetFloat64Attribute) read string attributes only,
which is what XML has.  For a number or boolean attribute of a JSON or YAML tree they return false; a caller reads
those with GetAttribute and the type (tested).

How it is built.  A parser appends tags through its document ([`CMarkupDoc::AppendTag`]), and adds attributes and text
with the Add and Append functions here.  Everything is allocated from the tree's memory ([`CMarkup`]), names and
values copied.  Nothing removes an attribute or a child.

Names are compared exactly, case and all.

### [`CMarkupTag::macBases`]

The children, in order: pointers to tags, texts and references.

### [`CMarkupTag::mcAttributes`]

The attributes, in the order they were added: for each a pointer to its value, the value's type and a pointer to its
name, NULL for an unnamed one.  The values and names are allocations of the tree's memory, which Kill frees.

### [`CMarkupTag::mszName`]

The tag's name, empty for an unnamed tag.

### [`CMarkupTag::Init`]

Initialises the node as a tag, a child of pcParent, with no attributes or children, and with the name szName or an
empty one.  The line and column start as [`ARRAY_LARGE_ELEMENT_NOT_FOUND`], until the parser sets them.  It doesn't
add the tag to pcParent's children: AppendTag does that.

### [`CMarkupTag::Kill`]

Frees the name, frees each attribute's value and name back to the tree's memory, and kills every child.  A child that
is a reference lets go of its substitute.  The children's own memory isn't freed: it goes with the markup.

### [`CMarkupTag::IsEmpty`]

Whether the tag has no children.  Its attributes aren't counted.  Nothing calls it.

### [`CMarkupTag::GetAttribute(const char*, void**, uint*)`]

Finds the first attribute named szAttribute and gives a pointer to its value and its type.  The pointer is to the
tree's own copy: a string's characters, a [`CNumber`], a bool, or NULL for a null.

- `ppvData`: is set to the value.  May be NULL, to ask only whether the attribute exists.
- `puiType`: is set to the value's type.  May be NULL.
- Returns: whether there is one.

### [`CMarkupTag::GetAttribute(size, uint*, char**)`]

Returns a pointer to the value of the attribute at uiIndex, from 0, and gives its type and name.  It is how unnamed
attributes, a JSON array's elements, are read, with GetNumAttributes for how many there are.

An index past the last attribute isn't tested for: the pointer returned for one is whatever was in memory, and the
type and name aren't set.

- `puiType`: is set to the value's type.  May be NULL.
- `pszName`: is set to the attribute's name, NULL for an unnamed one.  May be NULL.
- Returns: the value: a string's characters, a [`CNumber`], a bool, or NULL for a null.

### [`CMarkupTag::GetStringAttribute`]

Returns the value of the first attribute named szAttribute if it is a string, the tree's own zero terminated copy.

- Returns: the string; NULL if there is no such attribute or its value isn't a string.

### [`CMarkupTag::GetInt32Attribute`]

Reads the string attribute named szAttribute as a decimal whole number of 32 bits
(GetInt64Attribute, then a test of the range).

- Returns: true with the number in piValue; false, with piValue untouched, if there is no such string attribute, it
  isn't all a number, or the number doesn't fit.

### [`CMarkupTag::GetInt64Attribute`]

Reads the string attribute named szAttribute as a decimal whole number with `#!text strtoll`.  The whole string must
be the number: white space is allowed before it, nothing after.

- Returns: true with the number in piValue; false, with piValue untouched, if there is no such string attribute, it is
  empty, it isn't all a number, or the number doesn't fit 64 bits.

### [`CMarkupTag::GetBoolAttribute`]

Reads the string attribute named szAttribute as a boolean: exactly `true` or `false`, in lower case.

- Returns: true with the value in pbValue; false, with pbValue untouched, for no such string attribute or any other
  text.

### [`CMarkupTag::GetFloat32Attribute`]

Reads the string attribute named szAttribute as a floating point number (GetFloat64Attribute) and narrows it to 32
bits.

- Returns: true with the number in pfValue; false, with pfValue untouched, as GetFloat64Attribute.

### [`CMarkupTag::GetFloat64Attribute`]

Reads the string attribute named szAttribute as a floating point number with `#!text strtod`.  The whole string must
be the number.  What `#!text strtod` takes is taken: exponents, hexadecimal floats, `inf` and `nan`, and in a program
that has set a locale, that locale's decimal point.  A number too big isn't refused: it reads as infinity.

- Returns: true with the number in pfValue; false, with pfValue untouched, if there is no such string attribute, it is
  empty, or it isn't all a number.

### [`CMarkupTag::GetNumAttributes`]

How many attributes the tag has, named and unnamed.

### [`CMarkupTag::GetTag`]

Finds a child tag.  Three forms:

- GetTag(szTagName, psIter) returns the first child tag named szTagName, and starts a walk by name if psIter is given.
- GetTag(psIter) returns the first child tag whatever its name, and starts a walk of them all.
- GetTag(szTagName, iTagNumber) returns the child tag named szTagName that has iTagNumber others of that name before
  it: 0 is the first.  It searches from the start each call, so a loop over it is slower than a walk.

Only the tag's own children are searched, not theirs.  A child that is a reference to an included document counts as
that document's root tag.  Texts are skipped.

- `psIter`: is set to where the walk is, for GetNextTag.  May be NULL when only the first is wanted.
- Returns: the tag, or NULL if there is none.

### [`CMarkupTag::GetNextTag`]

Returns the next child tag of a walk GetTag started: the next of the same name for a walk by name, else the next child
tag.  It is called on the tag the walk started on.

- Returns: the tag, or NULL when there are no more, or when GetTag found none to start with.

### [`CMarkupTag::GetTagFromIndex`]

Returns the first child tag after the index in psIter, with the name szTagName or (in the form without a name) any,
and sets psIter to it.  A reference to an included document is tested by its root tag's name and returned as that root
tag.  GetTag and GetNextTag are written with it; a caller uses those.

- Returns: the tag, or NULL, with psIter unchanged, if there is none.

### [`CMarkupTag::Is`]

Whether the tag's name is szName.

### [`CMarkupTag::GetText`]

Appends the text inside the tag to psz: the tag's own texts and the texts of its references, joined with nothing
between them, as the file had them but with XML's five entities turned into characters.  The text of child tags isn't
included.

With the defaults it appends the text before the first child tag and stops, which for an element that holds only text
is all of it.  A tag whose first child is a tag gives nothing, though text follows (read from the code).

- `bFirstContiguous`: stop at the first text that comes after a child tag.  False appends every text, those between
  and after child tags too.
- `bFirstTag`: stop after the first text or text reference, whatever follows.  Despite its name it has nothing to do
  with tags.
- Returns: true if no text was met after a child tag, which is to say all the tag's text is one run; false if one was,
  whether or not it was appended.

### [`CMarkupTag::SetName`]

Sets the tag's name to a copy of szName.  Nothing calls it.

### [`CMarkupTag::GetName`]

Returns the tag's name, an empty string for an unnamed tag.

### [`CMarkupTag::AppendTag`]

Allocates a tag from the tree's memory, initialises it as a child of this one, with the name szName or none, and adds
it after the tag's other children.  [`CMarkupDoc::AppendTag`] calls it and sets the new tag's line and column.

- Returns: the new tag.

### [`CMarkupTag::AppendText`]

Allocates a [`CMarkupText`] from the tree's memory, initialises it as a child of this tag, empty or with a copy of
szText, and adds it after the tag's other children.

- Returns: the new text.

### [`CMarkupTag::AppendNamedReference`]

Allocates a [`CMarkupNamedRef`] from the tree's memory, initialises it as a child of this tag with the entity's name
szIdentifier, adds it after the tag's other children, and adds it to the document's references for
[`CMarkupDoc::FixReferences`] to join.

- Returns: the new reference.

### [`CMarkupTag::AddStringAttribute`]

Adds a string attribute, with a copy of szString as its value: AddStringAttribute(szString) an unnamed one,
AddStringAttribute(szAttribute, szString, bAllowDuplicates) one named szAttribute.

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.  The first of the name is still the one
  found by name.
- Returns: true; false, with nothing added, for an empty or NULL name, or a name the tag has when duplicates aren't
  allowed.  The unnamed form always returns true.

### [`CMarkupTag::AddNumberAttribute`]

Adds a number attribute, with a copy of pcNumber as its value, unnamed or named szAttribute.  The copy is as many
bytes as the number says it has ([`CNumber::ByteSize`]), so a number of any precision is kept whole.

Unlike AddStringAttribute, the named form doesn't refuse an empty name; it is given a real one by
[`CBaseParser::AddNumberAttribute`].

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: true; false, with nothing added, for a name the tag has when duplicates aren't allowed.

### [`CMarkupTag::AddBooleanAttribute`]

Adds a boolean attribute with the value bValue, unnamed or named szAttribute.  The named form doesn't refuse an empty
name.

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: true; false, with nothing added, for a name the tag has when duplicates aren't allowed.

### [`CMarkupTag::AddNullAttribute`]

Adds a null attribute, one with the type [`PT_void`] and no value, unnamed or named szAttribute.  It is how a JSON or
YAML `null` is kept, so that a key that is there with no value can be told from one that isn't there.  The named form
doesn't refuse an empty name.

- `bAllowDuplicates`: add it even if the tag has an attribute of that name.
- Returns: true; false, with nothing added, for a name the tag has when duplicates aren't allowed.

### [`CMarkupTag::ContainsOnlyText`]

Whether every child is a text or a text reference.  True for a tag with no children too.  Print asks it, to write such
a tag on one line.

### [`CMarkupTag::Swap`]

Puts pcNew where pcOld is among the children.  It doesn't kill pcOld or set pcNew's parent.
[`CMarkupDoc::FixReferences`] swaps a joined reference in for a named one with it.

- Returns: true; false if pcOld isn't a child.

### [`CMarkupTag::GetMalloc`]

Returns the tree's allocator, reached through the tag's document and its markup, which attributes are allocated from
and freed to.

### [`CMarkupTag::Print`]

Appends the tag and everything under it to psz as text, a line for each tag, indented two spaces for each level of
iDepth.  Print(psz) starts at depth 0 and line 0.  The form is a debugging one, near XML but not XML:

- A tag with children is `<name ...>`, its children on the lines under it, then `</name>`.  If the children are only
  text and it has no line feed, the text and the `</name>` are on the tag's line.
- A named tag with no children is `<name .../>`.
- Attributes follow the name with commas between them: `<a x="1", y=2.5, z=true>`.  A string is in double quotes,
  without escaping; a number, `true`, `false` and `null` are bare; an unnamed attribute has no `name=`.
- An unnamed tag with attributes and no children is written in square brackets, `[1, 2, 3]`, which is how a JSON array
  of numbers shows.
- An unnamed tag with neither children nor attributes writes nothing.

It also sets the tag's line and column to where it was printed, overwriting the place the parser read it from
(tested).  The code doesn't say why; an error reported after a print names the wrong line ([`CMarkupTextParser`]).

- `iLine`: the line psz has reached.
- Returns: the line psz has reached after the tag.

### [`CMarkupTag::Dump`]

Prints the tag as Print writes it.  Nothing calls it: it is for debugging.

### [`CMarkupTag::Error`]

Sets pszError, which is initialised, to what is wrong with the tag: szMessage, szDetail (which may be NULL) and the tag's
name and line, from 1, as in "Missing Type (<Board> line 12)".

- Returns: false, so that what reads a tag can return it.

### [`CMarkupTag::PrintType`]

Appends one attribute's value to psz as Print shows it: a string in double quotes, a number as its digits, a boolean
as `true` or `false`, a null as `null`.  A value of any other type appends nothing.

- `szValue`: the pointer to the value, whatever its type.

### [`CMarkupTag::MallocString`]

Returns a copy of szSource, with its zero, allocated from the tree's memory, or NULL if the allocation failed.  The
attributes' names and string values are made with it.

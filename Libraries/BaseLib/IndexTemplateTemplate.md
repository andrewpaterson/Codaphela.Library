## [`CIndexTemplateTemplate`]

Meant as CIndexBlock with keys of type M and values of type D; unfinished.  M and D are the class template's
parameters: each key was to be the sizeof(M) bytes of an M given by pointer, and each value a block of sizeof(D)
bytes, as [`CIndexPrimitiveTemplate`] does with keys given by value.

None of it can be used.  Its members are private (the class has no `public:`), and they hide CIndexBlock's of the
same names, so only the [`CIndexBlock`] calls it doesn't name (Init, Kill, NumElements, GetLongestPartial and the
rest) can be called on one.  Their bodies wouldn't compile either: each passes an M* where CIndexBlock takes a
uint8*, and several call forms of CIndexBlock's that don't exist.  A template's members are compiled only when
called, so nothing reports it.  TestBaseLib's TestIndexTemplateTemplate only Inits and Kills one.  For a struct key
use [`CIndexPrimitiveTemplate`], or, unless prefixes are wanted, a [`CHashMapTemplate`].

### [`CIndexTemplateTemplate::Get`]

Meant to find the value of the key at pvKey.  It is private, and doesn't compile: it passes pvKey, an M*, as
[`CIndexBlock::Get`]'s uint8*, and the two argument form ppvData, a D**, as its void**.

### [`CIndexTemplateTemplate::Put`]

Meant to put a value for the key at pvKey.  It is private, and doesn't compile: the one argument form calls a two
argument [`CIndexBlock::Put(uint8*, size, size)`] that doesn't exist, and the two argument form passes pvKey as a
uint8*, returns a void* as its bool, and never copies pvData.

### [`CIndexTemplateTemplate::Remove`]

Meant to remove the key at pvKey ([`CIndexBlock::Remove`]).  It is private, and doesn't compile: it passes an M* as a
uint8*.

### [`CIndexTemplateTemplate::DataSize`]

Meant to return the size of the value of the key at pvKey ([`CIndexBlock::DataSize`]).  It is private, and doesn't
compile: it passes an M* as a uint8*.

### [`CIndexTemplateTemplate::HasKey`]

Meant to say whether the key at pvKey has a value ([`CIndexBlock::HasKey`]).  It is private, and doesn't compile: it
passes an M* as a uint8*.

### [`CIndexTemplateTemplate::StartIteration`]

Meant to start a walk of the keys.  It is private, and doesn't compile: it calls a four argument
[`CIndexBlock::StartIteration`] that doesn't exist.

### [`CIndexTemplateTemplate::Iterate`]

Meant to move the walk on.  It is private, and doesn't compile: it calls a three argument [`CIndexBlock::Iterate`]
that doesn't exist.

## [`CIndexStringInt`]

CIndexBlock with keys of text and int values.  It is a [`CIndexStringPrimitive`] whose D is an int, and declares
nothing of its own: Get returns a key's int, or -1 for a key that has none unless another null value is given.
Nothing outside TestBaseLib (TestIndexStringInt) uses it; a map from text to a number is a [`CHashMapString`] unless
the keys are walked in order or looked up by their beginnings.

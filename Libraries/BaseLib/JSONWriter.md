## [`CJSONWriter`]

Writes JSON (RFC 8259) onto the end of a [`CChars`], a value at a time.  It writes no line end and no blank, so what
it writes is one line, as a stream of messages with one on each line needs.  The HCP65 IDE's index server answers Claude
Code with it.  [`CJSONDocument`] reads JSON.

```cpp
cWriter.Init(&szText);
cWriter.StartObject();
cWriter.WriteString("name", "Maths.cpp");
cWriter.StartArray("lines");
cWriter.WriteInt(NULL, 12);
cWriter.EndArray();
cWriter.EndObject();  //{"name":"Maths.cpp","lines":[12]}
cWriter.Kill();
```

How it is driven:

- Each value in an object is given its name.  A value in an array, or on its own, has NULL.
- The commas between values are put in.  The writer sees from the text's last character whether one is needed, so
  nothing else may add to the text between Init and the last value.
- Text that was in the string before Init is left as it was, and the first value has no comma before it.

What it writes for a string is UTF-8, with only what JSON says must be escaped escaped: the quote, the `\` and the
control characters.  A byte that isn't part of a valid UTF-8 character, as a Latin-1 file has, is written as U+FFFD, the
replacement character, because a reader may refuse a whole message for one such byte.

What it doesn't check: that a value has a name in an object and none in an array, that a name isn't used twice, and that
each StartObject and StartArray has its End.  If the string can't grow, what was being added is left out and nothing
says so.

### [`CJSONWriter::mpszDest`]

The string that is written to.  It is the caller's: the writer neither makes it nor kills it.

### [`CJSONWriter::muiStart`]

How long the string was at Init.  At that length nothing has been written, so no comma is needed.

### [`CJSONWriter::Init`]

Starts writing at the end of pszDest, which must have been initialised.

### [`CJSONWriter::Kill`]

Lets go of the string, which keeps what was written.

### [`CJSONWriter::StartObject`]

Writes an object's `{`.  Its members come next, then EndObject.

- `szName`: the object's name if it is in an object itself; NULL, the default, if it isn't.

### [`CJSONWriter::EndObject`]

Writes the `}`.

### [`CJSONWriter::StartArray`]

Writes an array's `[`.  Its elements come next, then EndArray.

- `szName`: as for StartObject.

### [`CJSONWriter::EndArray`]

Writes the `]`.

### [`CJSONWriter::WriteString`]

Writes a string.  WriteString(szName, szValue) writes a C string, and WriteString(szName, szValue, uiLength) that many
bytes, zeros among them too, as `\u0000`.

### [`CJSONWriter::WriteInt`]

Writes a whole number.  A reader that keeps numbers as doubles, as JavaScript does, is exact only up to 2 to the power
of 53.

### [`CJSONWriter::WriteBool`]

Writes `true` or `false`.

### [`CJSONWriter::WriteNull`]

Writes `null`.

### [`CJSONWriter::WriteWritten`]

Writes a value that is JSON already, as it is: a number that [`CJSONDocument::GetText`] gave, or one with decimals, for
which the writer has no function.  The text isn't checked.

### [`CJSONWriter::StartValue`]

Writes what comes before any value: a comma, unless it is the first of its object or array or of the text, and the name
with its `:` if szName isn't NULL.

### [`CJSONWriter::AppendString`]

Adds uiLength bytes of szText in quotes, escaped, for a name or a value.

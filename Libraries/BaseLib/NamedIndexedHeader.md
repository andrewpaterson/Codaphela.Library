## [`CNamedIndexedHeader`]

The start of each named indexed data record: the name's length and the name.  [`CNamedIndexedData`] stores every
record, named or not, as this header followed by the record's data, so that the name can be found from the index
(the name to index direction is [`CNamedIndexes`]).  The class is laid over the record's bytes: its one field is the
name's length, and the name and data follow it in the same block.

| Part | Bytes |
|---|---|
| Name length | 4, a 32-bit integer on every CPU, so a record written on one reads on another; 0 for no name |
| Name | the name's length, then a zero byte; left out when there is no name |
| Data | the rest of the record |

The data isn't aligned: it starts straight after the name's zero.  The sizes to allocate for a record come from the
three NamedIndexedHeaderSize functions beside the class: [`NamedIndexedHeaderSize(int, lsize)`] for a name of a known
length, [`NamedIndexedHeaderSize(const char*, lsize)`] for a name to measure, and [`NamedIndexedHeaderSize(lsize)`]
for no name.  [`CNamedIndexedData`] allocates that much (on the stack, up to 2 KB) and calls Init on it, and
[`CWriteTransaction`] uses the size to count a transaction's new records of a given size.

### [`CNamedIndexedHeader::miNameLength`]

The name's length in bytes, not counting its zero, or 0 for a record with no name.  Init sets it, and every other
member works out where the name and data are from it.

### [`CNamedIndexedHeader::Init`]

Sets the name's length and copies the name, its ending zero and the data after the header, into the memory that
follows it.  The block must be as long as NamedIndexedHeaderSize says.  Without a name, or with iNameLength 0 or
less, it writes a header with no name and the data straight after it.

- `szName`: the name; only its first iNameLength characters are copied, so it needn't end there.
- `iNameLength`: the name's length in bytes.
- `pvData`: the record's data.
- `uiDataSize`: the data's size in bytes.

### [`CNamedIndexedHeader::GetName`]

Returns the name, which ends with a zero, or NULL if the record has no name.

### [`CNamedIndexedHeader::GetData`]

Returns the record's data, which starts GetHeaderSize bytes after the header.

### [`CNamedIndexedHeader::GetNameLength`]

How long the name is in bytes, without its zero; 0 for no name.

### [`CNamedIndexedHeader::GetHeaderSize`]

How many bytes come before the data: 4 with no name, and the name and its zero besides with one.  The record's data
size is the record's size less this.

### [`CNamedIndexedHeader::HasName`]

Whether the record has a name.

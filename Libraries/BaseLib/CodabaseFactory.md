## [`CCodabaseFactory`]

Makes a started Codabase with the usual caches, or with small ones.  It has no fields.  Its functions build the two
configs a [`CCodabase`] needs, allocate the Codabase, initialise it and start it, so what they return can be opened
and used at once.  The caller kills and frees it ([`SafeKill`]).

The store's records and their index tree go in the directory's `Index` subdirectory and its names in `Names`, under
`Primary` and `Backup`.  Both trees are given an eviction strategy that goes by access order ([`ITESST_Access`]).

The cache sizes, in bytes:

| Cache | Create, on a host | Create, on the W65C816 | CreateSmall |
|---|---|---|---|
| Data | 16 MB | 2 MB | 256 KB |
| Index | 8 MB | 1 MB | 256 KB |
| Names | 1 MB | 256 KB | 64 KB |

The small sizes are [`CODABASE_SMALL_DATA_CACHE_SIZE`], [`CODABASE_SMALL_INDEX_CACHE_SIZE`] and
[`CODABASE_SMALL_NAMES_CACHE_SIZE`].

### [`CCodabaseFactory::Create`]

Makes a Codabase over szDirectory and starts it ([`CCodabase::Start`]), which recovers a commit a crash interrupted
and loads the store.  The form without cache sizes uses the usual ones; the other takes each cache's size in bytes.

- `eWriteThrough`: whether the store writes each change at once ([`IWT_Yes`]) or keeps changes in its caches until
  they are flushed ([`IWT_No`]).
- `eSync`: whether each commit is synced to the disk ([`EDurableSync`]).
- Returns: the Codabase, started and not open; NULL if it couldn't be started, when it has been killed and freed.

### [`CCodabaseFactory::CreateSmall`]

Makes a Codabase as Create does, with the small caches.  It is for a store that holds little, such as the one a
[`CLayeredConnection`] keeps its removals in, so that several Codabases fit in a small machine's memory.

- Returns: the Codabase, or NULL if it couldn't be started.

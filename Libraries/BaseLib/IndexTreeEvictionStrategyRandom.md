## [`CIndexTreeEvictionStrategyRandom`]

Evicts a node found by a random walk down the nodes in memory.  Each attempt starts at the root and steps to one of
the node's children in memory, chosen at random, until it reaches a node with no children in memory, which it
evicts.  Only such an end node can go: [`CIndexTreeFile::CanEvict`] refuses a node with children in memory.  If the
walk ends on the node just touched, the attempt fails, and Run tries again, up to a set number of attempts.

The walk needs no order kept as keys are used, so it costs nothing until memory runs out, but it evicts what is
still in use as readily as what isn't.  The random numbers come from a seeded [`CRandom`], so a run evicts the same
nodes each time.  Most of the tests use it (TestNamedIndexes, TestIndexTreeEvicting, TestIndexedData, and
TestStandardLib's objects tests).  [`CIndexTreeEvictionStrategyFactory`] makes one for [`ITESST_Random`].

When only the root is in memory the walk ends on the root.  Evicting it frees nothing and still succeeds
([`CIndexTreeFile::EvictNode`] stops at the root), so Run returns true; [`CIndexTreeEvicting::PotentiallyEvict`]
stops because the memory used didn't go down.

### [`CIndexTreeEvictionStrategyRandom::mcRandom`]

The random numbers the walks choose children by, seeded by Init.

### [`CIndexTreeEvictionStrategyRandom::miMaxAttempts`]

How many walks Run tries before it gives up, which Init sets.

### [`CIndexTreeEvictionStrategyRandom::Init`]

Initialises it with no tree, the random numbers seeded with uiSeed, and the most attempts Run makes.  Without
uiSeed the seed is 67; without iMaxAttempts it tries 15 times.

### [`CIndexTreeEvictionStrategyRandom::Kill`]

Frees the random numbers and forgets the tree.

### [`CIndexTreeEvictionStrategyRandom::Run`]

Tries EvictRandomNode up to miMaxAttempts times, stopping at the first that evicts a node.

- `pcDontEvict`: the node of the key just touched, which a walk mustn't end on, or NULL.
- Returns: false if every attempt failed.

### [`CIndexTreeEvictionStrategyRandom::GetRandom`]

Returns the random numbers the walks use.  TestNamedIndexes shuffles its names with them, so the shuffle and the
evictions come from one seeded sequence.

### [`CIndexTreeEvictionStrategyRandom::EvictRandomNode`]

Walks from the root to a node with no children in memory, choosing among each node's children in memory at random,
and evicts it with EvictNode.  It keeps a count of the walk's depth that nothing reads.

- Returns: false if the walk ended on pcDontEvict, or if the eviction failed (the tree's callback refused, or the
  node couldn't be written).

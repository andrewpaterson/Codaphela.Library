## [`CIndexTreeEvictionStrategyFactory`]

Makes an eviction strategy by its type, for an evicting index tree.  [`CCodabaseFactory::Create`] asks it for the
Codabase's index tree's and names' strategies, both [`ITESST_Access`].  What it returns is allocated and initialised,
and owned by whoever it is given to: the tree kills and frees it.

**Every ordered type gets a creation orderer.**  [`ITESST_Creation`], [`ITESST_Modification`] and [`ITESST_Access`]
all make a [`CIndexTreeEvictionStrategyDataOrderer`] with a [`CCreationDataOrderer`], so the Codabase's trees evict
the data that came into memory first, not the least recently used as [`ITESST_Access`] names.  It looks like a
copying slip ([`CAccessDataOrderer`] and [`CModificationDataOrderer`] exist, and the file includes the second's
header), but whether the Codabase's tests rely on the order it gives is unsettled.

### [`CIndexTreeEvictionStrategyFactory::Create`]

Allocates and initialises the strategy eType names: a [`CIndexTreeEvictionStrategyRandom`] with its defaults (15
attempts, seed 67) for [`ITESST_Random`], or a [`CIndexTreeEvictionStrategyDataOrderer`] owning a new
[`CCreationDataOrderer`] for the other three.  The tree it is given to must be given the strategy's orderer too
([`CIndexTreeEvictionStrategyDataOrderer`] says why); [`CValueNamedIndexesConfig::Create`] does that.

- Returns: the strategy, in a [`CLifeInit`] telling its owner to kill and free it; a null one for a type it doesn't
  know.

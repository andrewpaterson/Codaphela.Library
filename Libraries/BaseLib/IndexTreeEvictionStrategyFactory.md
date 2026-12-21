## [`CIndexTreeEvictionStrategyFactory`]

Makes an eviction strategy by its type, for an evicting index tree.  [`CCodabaseFactory::Create`] asks it for the
Codabase's index tree's and names' strategies, both [`ITESST_Access`].  What it returns is allocated and initialised,
and owned by whoever it is given to: the tree kills and frees it.

Each ordered type gets the orderer it names, so the Codabase's trees evict the data least recently used.

### [`CIndexTreeEvictionStrategyFactory::Create`]

Allocates and initialises the strategy eType names: a [`CIndexTreeEvictionStrategyRandom`] with its defaults (15
attempts, seed 67) for [`ITESST_Random`], or a [`CIndexTreeEvictionStrategyDataOrderer`] owning a new orderer for the
other three: a [`CCreationDataOrderer`] for [`ITESST_Creation`], a [`CModificationDataOrderer`] for
[`ITESST_Modification`] and a [`CAccessDataOrderer`] for [`ITESST_Access`].  The tree it is given to must be given the
strategy's orderer too ([`CIndexTreeEvictionStrategyDataOrderer`] says why); [`CValueNamedIndexesConfig::Create`] does
that.

- Returns: the strategy, in a [`CLifeInit`] telling its owner to kill and free it; a null one for a type it doesn't
  know.

## [`CRandom`]

Random integers in a range from a seeded [`CMersenneTwister`].  It is the random number generator most code
holds: the collections' shuffles ([`CArrayBlock::Shuffle`]), the index tree's random eviction, TestLib's words and
the circuit simulator take one.  The same seed gives the same numbers on every machine, which is what a test that
shuffles needs.

It adds nothing to the twister but a narrower face: one Next, with a range.  Every function calls the twister's
of the same name.  It isn't for secrets, and an object isn't safe to share between threads without a lock.
Whatever the file's name suggests, nothing of the C++ library's is used.

### [`CRandom::mcRNG`]

The generator.  It is about 2.5 KB, in the object.

### [`CRandom::Init`]

Seeds the generator: Init(uiSeed) from the seed, so the sequence is the same each time; Init() from the clock, so
it differs from run to run ([`CMersenneTwister::Init`]).

### [`CRandom::Kill`]

Kills the generator, which has nothing to free.

### [`CRandom::Next`]

Returns the next number from iMin to iMaxInclusive, both included, each as likely as any other
([`CMersenneTwister::Next`]).

- `iMaxInclusive`: the greatest number wanted; if it isn't more than iMin, the answer is iMin.

### [`CRandom::Write`]

Writes the generator's whole state to a file and leaves it as it was ([`CMersenneTwister::Write`]).

- `pcFileWriter`: the file, written from where it is.

### [`CRandom::Read`]

Reads a state that Write wrote, so that the numbers go on from there.  Returns false if it couldn't be read or isn't a
state there can be ([`CMersenneTwister::Read`]).

- `pcFileReader`: the file, read from where it is.

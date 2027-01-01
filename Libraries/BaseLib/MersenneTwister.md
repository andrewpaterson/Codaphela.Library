## [`CMersenneTwister`]

MT19937, the 32 bit Mersenne Twister: a seed gives the same numbers anywhere.  It is the standard generator of
that name (Matsumoto and Nishimura), written out here and not taken from the C++ library, so that a seed gives the
same sequence on every compiler and target.  The step that the C++ library leaves to each implementation, fitting
a number into a range, is written out too (Next with a range).

It is for tests, shuffles, procedural content and simulations.  It is not for secrets: its numbers can be
predicted from 624 of them, and Init() seeds it from the clock.  [`CRandom`] is the class most code holds; it has
one of these inside.

The state is 624 words ([`MERSENNE_TWISTER_STATE_SIZE`]), about 2.5 KB in the object, with nothing on the heap.
An object isn't safe to share between threads without a lock.  [`MERSENNE_TWISTER_DEFAULT_SEED`] (5489, the
reference implementation's) is defined and nothing uses it: Init() doesn't seed with it.

### [`CMersenneTwister::mauiState`]

The generator's 624 words of state.  Init(uiSeed) fills them from the seed and Twist replaces them all.

### [`CMersenneTwister::muiIndex`]

Which word of the state the next number comes from.  At 624 the words are used up and Next calls Twist first;
Init(uiSeed) leaves it there, so the first Next twists.

### [`CMersenneTwister::Twist`]

Makes the next 624 words of state from the present ones (MT19937's recurrence) and sets the index back to the
first.

### [`CMersenneTwister::Init`]

Seeds the generator.

Init(uiSeed) fills the state from the seed as the reference implementation does: the same seed gives the same
sequence, on every machine.

Init(auiKey, uiLength) fills the state from several words, as the reference implementation's init_by_array does, for a
seed that is longer than 32 bits.  Python's random module seeds the same generator this way.  A key of one word gives
another sequence than Init(uiSeed) does with that word.

- `auiKey`: the words; they are only read.
- `uiLength`: how many there are.  With none, every call gives the same sequence.

Init() makes a seed from the time of day, the processor time the program has used and the address of a variable
on the stack, and calls Init(uiSeed).

### [`CMersenneTwister::Kill`]

Does nothing: the generator owns nothing.

### [`CMersenneTwister::Next`]

Returns the next number.

Next() takes the next word of state, twisting first if they are used up, and tempers it: 32 bits, every value as
likely as any other.

Next(iMin, iMaxInclusive) returns a number from iMin to iMaxInclusive, both included, each as likely as any other.
It gets that by throwing away the few lowest 32 bit numbers that would make some results likelier and asking
again, so one call may use more than one number of the sequence.  The whole range of an [`int32`] is allowed.

- `iMin`: the least number wanted.
- `iMaxInclusive`: the greatest; if it isn't more than iMin, the answer is iMin and no number is used.

### [`CMersenneTwister::NextBits`]

Returns the highest uiBits bits of the next number, as a number from 0 up to 2 to the power of uiBits.  It uses one
number of the sequence.

- `uiBits`: how many bits, from 1 to 32; the shift isn't defined for 0.

### [`CMersenneTwister::NextUnit`]

Returns a [`float64`] from 0 up to 1, and never 1.  It makes it from 27 bits of one number of the sequence and 26 of the
next, so every one of a float64's 53 bits is random, as the reference implementation's genrand_res53 does.

### [`CMersenneTwister::Write`]

Writes the generator's whole state to a file: the 624 words and the index, 2,500 bytes.  The generator is left as it
was, so saving doesn't change the numbers it goes on to give.  Returns false if the file can't be written.

- `pcFileWriter`: the file, written from where it is.

### [`CMersenneTwister::Read`]

Reads a state that Write wrote.  The generator then gives the numbers that the one that was written would have given
next.  Returns false if the file ends too soon, or if what it holds isn't a state there can be: an index of more than
624, or words that are all 0, which would give nothing but 0.  The generator holds what was read all the same, and has
to be seeded again before it's used.

- `pcFileReader`: the file, read from where it is.

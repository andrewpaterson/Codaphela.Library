## [`CNumberControl`]

[`CNumber`]'s scratch pad for working numbers, and its pi and e.  There is one, [`gcNumberControl`], which
[`NumberInit`] initialises and [`NumberKill`] kills; a program calls NumberInit before it uses a [`CNumber`] for
anything but holding a value, and TestLib does so for a test program.

It gives a number's arithmetic two things:

- Somewhere to put working numbers.  A [`CNumber`]'s size depends on its precision, so a function that needs a
  temporary of the same precision as the number it is working on, or of a few more decimals, can't declare one.
  It takes one from the scratch pad with Add, a stack of memory in chunks ([`CMemoryStackExtended`]), and gives
  it back with Remove when it is done.  The numbers come back in the opposite order to the one they were taken
  in, so a function removes exactly as many as it added before it returns.
- Pi and e, read once from text at Init: at the default precision, and to 255 decimals, which the functions that take
  a precision cut to it.

[`gbNumberControl`] says whether NumberInit has been called.  The number printer checks it and logs an error
through [`FailNumberControlInitialised`] if not; [`CNumber`]'s own functions don't check.

The scratch pad is one stack for the whole program, with no lock: [`CNumber`] arithmetic that takes working
numbers isn't safe on two threads at once.

### [`CNumberControl::mcScratchPad`]

The stack the working numbers are allocated on.  Init initialises it with its chunk size, and Kill frees it.

### [`CNumberControl::mc_pi`]

Pi at the default precision (26 whole digits and 16 decimals).

### [`CNumberControl::mc_e`]

e at the default precision.

### [`CNumberControl::mc_pi_lots`]

Pi with 1 whole digit and 255 decimals, for a Pi that is given a precision.  It is a
[`UNumber`], a union that makes room for a number of that precision.

### [`CNumberControl::mc_e_lots`]

e with 1 whole digit and 255 decimals.

### [`CNumberControl::Init`]

Initialises the scratch pad, allocates its first chunk, and reads pi and e from their text, each at the two precisions.

The chunk is kept until Kill, so the arithmetic finds its working numbers in it and allocates nothing more until they
need more room than that at one time.  If there is no memory for the chunk that is logged, and Add tries again.

- `uiScratchPadSize`: the size of a chunk of the scratch pad in bytes.  [`NumberInit`] passes
  [`NUMBER_CONTROL_SCRATCH_PAD_SIZE`] by default: 1 MB, or 32 KB on the W65C816.

### [`CNumberControl::Kill`]

Frees the scratch pad.  Numbers still on it are gone with it.

### [`CNumberControl::Pi`]

Copies pi into pcDest, negated if bPositive is false.  pcDest has underflow set, unless it has 255 decimals or more:
decimals that weren't 0 were dropped.

Pi(pcDest, bPositive) copies the default precision's, and pcDest becomes a number of the default precision
([`CNumber::Copy`]): it must have room for one.

Pi(pcDest, iMaxWholeNumbers, iMaxDecimals, bPositive) initialises pcDest at the precision given and copies the 255
decimal pi into it, cut to fit.

### [`CNumberControl::E`]

Copies e into pcDest, negated if bPositive is false: at the default precision, or at the precision given from the
255 decimal e, as Pi does.

### [`CNumberControl::Add`]

Allocates a working number on the scratch pad: room for one of the default precision, or of the precision given.
The memory isn't initialised: the caller calls one of [`CNumber`]'s Init functions on it with the same precision.

- Returns: the number, valid until it is removed.  NULL if it needs a new chunk and there is no memory for one, which
  [`CNumber`]'s functions don't check for.

### [`CNumberControl::Remove`]

Gives back the last working number allocated, or the last iNumToRemove of them.  Their pointers must not be used
afterwards.

### [`CNumberControl::NumElements`]

How many working numbers are on the scratch pad now.  It is 0 between calculations; a test checks that to find a
function that forgot a Remove.

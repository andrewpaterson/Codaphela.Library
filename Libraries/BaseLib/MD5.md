## [`SMD5Context`]

An MD5 hash being worked out, for MD5Init, MD5Update and MD5Final.  The functions beside it in [`BaseLib/MD5.h`] are
RSA Data Security's reference MD5 (1991), taken over with its notice:

- [`MD5Init`] starts a hash: the bit count to zero and the four state words to MD5's starting constants.
- [`MD5Update`] adds bytes: it counts their bits, collects them into a 64-byte block, and folds each full block into
  the state ([`MD5Transform`]).
- [`MD5Final`] pads the message as MD5 does, adds its length in bits, folds the last block in, and writes the 16-byte
  digest into digest.
- [`MD5Dump`] prints the digest in hexadecimal.

[`CMD5HashFile`] keeps one for the file it hashes, and copies it whole (memcpy) when [`CChunkFile`] saves and restores
the hash of the chunk around a new one; each [`CChunkStackElement`] holds a saved one.  The struct holds no pointers,
so a copy of it goes on hashing exactly as the original would.  HCP65's MD5 test project (TestCppCompiler65Lib's
MD5Project) compiles these functions for the HCP65's processors and hashes with them.

MD5Update takes its length as a uint32, so one call hashes at most 4 GB.

### [`SMD5Context::i`]

How many bits have been hashed, as a 64-bit count in two halves, the low 32 bits first.  MD5Update adds to it and
MD5Final writes it into the last block.  The low half's bits 3 to 8 are also how many bytes of in are filled.

### [`SMD5Context::buf`]

The hash's four 32-bit state words (MD5's A, B, C and D).  MD5Init sets them to MD5's starting constants,
[`MD5Transform`] folds each 64-byte block into them, and MD5Final turns them into the digest.  Its comment in the
header, "scratch buffer", undersells it: it is the hash's state.

### [`SMD5Context::in`]

The block being collected: the bytes MD5Update has added since the last full 64-byte block was folded into buf.

### [`SMD5Context::digest`]

The 16-byte digest, written by MD5Final from buf, low byte of the first word first.  It is only meaningful after
MD5Final; MD5Init doesn't clear it.

# Peephole Passes

<!-- tests-planned
TestIR65BackendPeepholeBranchesToNext TestIR65BackendPeepholeCopies TestIR65BackendPeepholeJumps
TestIR65BackendPeepholeLoopBodyFirst TestIR65BackendPeepholeValues TestIR65BackendPeepholeWidths
TestIR816BackendPeephole TestIR816BackendPeepholeBranches TestIR816BackendPeepholeMasks
TestIR816BackendPeepholeRegisters TestIR816BackendPeepholeStores TestIR816BackendPeepholeTransfers
TestIR816BackendRemoveDeadStores TestIR816BackendRemoveFlowDeadStores TestIR816BackendRemoveUnreadStores
TestIR816BackendTidyExits
-->

Each back end turns a function's optimised [IR](ir.md) into its processor's assembly, one IR
instruction at a time.  Written that way, the code repeats itself where one instruction's result
meets the next one's operands: a value stored and loaded straight back, a register loaded with what
it already holds, a compare of flags already set, a branch round a branch.  The *peephole passes*
then go over the finished assembly of each function and take that out.

They run on the assembly as instructions the back end has decoded ([`CIRW65C816Code`],
[`CIR65Code`]), not on the IR, so they see exactly what the processor will run.  They never change
what the code does: only how many instructions it takes to do it.  Each pass is counted and timed
in the unit's statistics, as the [optimiser's](optimiser.md) are.

The examples below are in the listings' syntax: `[D + n]` is a word of the W65C816's direct page
frame, `[n + V]` a 65C64 frame slot and `[n]` a 65C64 pseudo register.

## What both back ends share

Two kinds of pass are written once, over an interface each back end's code provides, and run on
both processors.

### Branches

Over a [`CIRBranchCode`] (the function's lines, each one's kind of flow, where its branch goes, and
how to send a branch somewhere else):

| Pass | Does |
|---|---|
| [`IRThreadJumps`] | A branch or jump to a label whose first instruction is a jump goes straight to where that one goes (through up to 8 jumps). |
| [`IRInvertBranches`] | `Bcc X` / `bra Y` / `X:` is the opposite branch to Y: `B!cc Y` / `X:`. |
| [`IRRemoveBranchesToNext`] | A branch or jump to the label just after it goes. |
| [`IRRemoveUnreached`] | Code that no way reaches goes. |

```text
before:                     after:
	beq L2                      bne L7
	bra L7                  L2:
L2:                             ...
	...
```

### What registers hold

Over a [`CIRHeldCode`], [`IRFindHeldLoads`] works out what each register is known to hold at each
line, and finds the loads of a value a register holds already.  It goes forward over the function's
blocks until nothing changes, so it knows what a register holds across labels and round loops: a
block starts with what every way into it agrees on.  Each back end says what each of its
instructions does to its registers, and which loads may go.  The W65C816's register passes and the
65C64's last peephole both use it.

## W65C816

Eleven passes run in this order (`gasIR816Passes`).  The first rounds tidy straight-line code; the
dead store passes then take out what the earlier ones left unread; the last pass works across
labels.

| # | Pass | Removes or rewrites |
|---|---|---|
| 1 | [Peephole](#peephole) | Stores kept in A, loads of what A has, redundant `cmp 0` and more. |
| 2 | [PeepholeMasks](#peepholemasks) | An `and 0xFF` that a later one redoes. |
| 3 | [PeepholeStores](#peepholestores) | A store read straight back by a `dec`, `inc`, `ldx` or `ldy`. |
| 4 | [PeepholeTransfers](#peepholetransfers) | `tax` ... `txy` as `tay`. |
| 5 | [PeepholeBranches](#peepholebranches) | The shared branch passes and the W65C816's own branch rules. |
| 6 | [PeepholeRegisters](#peepholeregisters-and-peepholeflowregisters) | A load of what A, X or Y holds, in straight-line code. |
| 7 | [RemoveUnreadStores](#the-dead-store-passes) | Stores to a word nothing in the function reads. |
| 8 | [RemoveDeadStores](#the-dead-store-passes) | A store written over before it is read, a load loaded over. |
| 9 | [RemoveFlowDeadStores](#the-dead-store-passes) | A store no way on from it reads, across branches. |
| 10 | RemoveDeadStoresAfter | RemoveDeadStores again, only if pass 9 took anything out. |
| 11 | [PeepholeFlowRegisters](#peepholeregisters-and-peepholeflowregisters) | A load of what a register holds, across labels. |

Before these passes, the back end has already avoided much of what a peephole pass would remove:
an instruction whose result's one use is the next instruction passes its value through A without
storing it, a value used once later in its block stays in A, and some values live in X instead of
the frame.  The [W65C816 design page](design/w65c816.md#register-allocation) describes those.

### Peephole

[`CIRW65C816Backend::Peephole`] works on straight-line code: a label, a call or a width change
forgets what it knows.  It removes:

- a value's store and its one load, when A keeps the value between them;
- an `lda` of the direct page word A already holds (but not before a branch on its Z or N flags,
  unless they are already A's), and an `sta` of it back to that word;
- an `lda` of a direct page word or a constant that the next `lda` replaces before anything reads A;
- an `ldy` of the constant Y already holds;
- an `adc 0` after `clc` and an `lda` (the carry stays clear);
- a `cmp 0` after an instruction that set N and Z from A, when only a branch on Z or N follows (not
  one on the carry, which `cmp` sets); `cpx 0` and `cpy 0` after an instruction that set them from
  X or Y.

```text
before:                     after:
	lda [D + 4]                 lda [D + 4]
	sta [D + 8]                 sta [D + 8]
	lda [D + 8]                 and 0xFF
	and 0xFF                    beq L3
	cmp 0
	beq L3
```

A already holds `[D + 8]`, and the `and` set N and Z from A.  If nothing else reads `[D + 8]`, the
[dead store passes](#the-dead-store-passes) take its store out later.

### PeepholeMasks

[`CIRW65C816Backend::PeepholeMasks`]: an `and 0xFF` is for nothing when only A's low byte is used
before the next `and 0xFF` (or an `and` with a byte constant) masks it again, with only `clc`, `sec`,
`adc`, `sbc`, `ora`, `eor`, `and` and `asl A` between.  Those instructions' low bytes don't depend
on the high byte, so it doesn't matter what the high byte holds, provided nothing reads the carry
they leave.

```text
before:                     after:
	and 0xFF                    clc
	clc                         adc [D + 6]
	adc [D + 6]                 and 0xFF
	and 0xFF
```

### PeepholeStores

[`CIRW65C816Backend::PeepholeStores`]: a store of A to a direct page word that the next lines read
back:

```text
	sta w / dec w / lda w   →   dec A / sta w        (inc the same)
	sta w / ldy w           →   sta w / tay          (ldx: tax)
```

and the store goes too, when the word is written again before it is read.

### PeepholeTransfers

[`CIRW65C816Backend::PeepholeTransfers`]: `tax` ... `txy` is `tay` ..., when the instructions between
don't use X or Y and stay in straight-line code, X is written again before it is read after the
`txy`, and nothing reads the N and Z flags the `txy` set.  One transfer instead of two, and X is
left alone.

### PeepholeBranches

[`CIRW65C816Backend::PeepholeBranches`] runs the [shared branch passes](#branches) and the
W65C816's own branch rules, round after round until none changes anything:

- a label nothing names goes (it would keep the other rules apart);
- `bcc X` / `beq X` / `bra Y` / `X:` (in either order of the first two) is `beq X` / `bcs Y` / `X:`;
- `Bcc X` / `bra Y` round a loop is `B!cc Y` / `bra X`, so going round, the usual way, is one branch
  taken;
- an `lda` of a direct page word or a constant goes, when what runs next (falling through, or after
  a `bra`) sets A and N and Z before reading A or the flags;
- a `tax` goes when X is written before it is read;
- `txa` after `tax` (or `tax` after `txa`), with only `clc` or `sec` between, goes;
- a `txy` goes after a `txy` and an instruction that changes neither X nor Y.

### PeepholeRegisters and PeepholeFlowRegisters

Both take out an `lda`, `ldx` or `ldy` of what the register already holds, when nothing reads the
N and Z flags the load sets.  What a register holds is followed through the code with the
[shared pass](#what-registers-hold): up to two direct page words or constants for each of A, X and Y.
A load or a transfer gives a register a value; a store gives it a second one (A holds both what it
was loaded with and the word it was stored to); a write to a word forgets it in every register that
held it (a write through a pointer or an index forgets every frame word); calls, jumps out and width
changes forget everything.

- [`CIRW65C816Backend::PeepholeRegisters`] (pass 6) forgets everything at each label: straight-line
  code only.
- [`CIRW65C816Backend::PeepholeFlowRegisters`] (pass 11) works across labels: a block starts with
  what every block that goes to it ends with.

```text
before:                     after:
	lda [D + 10]                lda [D + 10]
	sta [D + 2]                 sta [D + 2]
L5:                         L5:
	...                         ...
	lda [D + 2]                 (gone: A holds [D + 2] on every way into L5
	                             and nothing between changes it)
```

### The dead store passes

The frame is shared: values that are never live at once share a word, and a value worked out in
steps is often stored after each one.  Three passes take out the stores that are left unread:

- [`CIRW65C816Backend::RemoveUnreadStores`]: stores to a direct page word whose bytes nothing in the
  function reads, wherever they are: the high words of values whose low words alone are used (a
  shift's count), and values worked out for nothing.
- [`CIRW65C816Backend::RemoveDeadStores`]: in straight-line code, a store to a word that the next
  store to it overwrites unread, and a load of a word or a constant that A is loaded again over
  before it is read, until none are left.
- [`CIRW65C816Backend::RemoveFlowDeadStores`]: stores that no way on from them reads before the
  word is written again or the function returns, across the function's branches and labels.  It
  works out the liveness of each byte of the frame, backwards over the blocks until nothing changes.
  The frame is dead after the function returns, and a shared word is often stored for a value that
  the code after a branch doesn't use.

Removing a store can leave the load that fed it unread, so RemoveDeadStores runs once more if the
flow pass took anything out.

A store to a word a debugger reads (a variable's slot) is always kept.

## 65C64

The 65C64's back end writes every instruction as simply as it can: A, B, X and Y 32 bits wide before
and after each one, and every compare written out.  Five passes then go over the code
(`gasIR65Passes`):

| # | Pass | Removes or rewrites |
|---|---|---|
| 1 | [Store loads](#store-loads) | A value stored and read straight back. |
| 2 | [Flags](#flags) | A compare whose result the flags already hold. |
| 3 | [Widths](#widths) | Width changes and masks that aren't needed. |
| 4 | [Last peephole](#last-peephole) | Copies of what a register holds, and the branch passes. |
| 5 | [Pseudo registers](#pseudo-registers) | Writes `[n + W]` as `[n]`. |

### Store loads

[`CIR65Backend::RunStoreLoads`]: a value stored to a pseudo register or the frame, then read straight
back at 32 bits, is copied from the register it was stored from instead, or not read at all into
the same register (the store set the same flags).

```text
before:                     after:
	cpy [4 + V], A              cpy [4 + V], A
	cpy X, [4 + V]              cpy X, A
```

### Flags

[`CIR65Flags`] follows the flags through the code, and across labels where the ways in agree, as
either the N and Z of a register's value (`cpy`, `and`, `or`, `xor`, `add`, `sub` and `neg` set
them from what they write) or everything a `cmp` left while its operands are unchanged.  A `cmp`
whose flags are already set goes, and so does a `cmp R, 0` after N and Z were set from R when the
branches after it only look at N and Z.

```text
before:                     after:
	sub A, 1                    sub A, 1
	cmp A, 0                    bras z, L4
	bras z, L4
```

### Widths

[`CIR65Widths`] works out which bits of each register are really read (as bands: bits 0 to 7, 8 to
15, 16 to 31, 32 to 63), working backwards from each use, then writes the code again:

- each register's width is set (`wth`) only before an instruction that needs it, and a loop's
  widths once, before the loop;
- an extension whose extended bits are never read is only a width change;
- `cpy R1, R2` / `and R1, 255` is a copy from R2 at 8 bits, and a sign extension written as
  `xor` and `sub` is a `wthx`;
- an add, subtract, logic operation, copy, negate or shift left reads its registers only as high
  as its result is read ([`CIR65Widths::ReadsWanted`]), so an `and R, 255` or `and R, 65535` whose
  cleared bits nothing reads goes ([`CIR65Widths::RemoveMasks`]);
- a copy to A only for a test is a `tst R, value`.

```text
before:                     after:
	add A, 3                    add A, 3
	and A, 65535                and A, 65532
	and A, 65532                sub A, 1
	sub A, 1                    wth A, 16
	and A, 65535                cpy X, A:s
	wth A, 16
	cpy X, A:s                  (only A's low 16 bits are read at the end,
	                             and an add or subtract doesn't carry the
	                             high bits down, so the masks between change
	                             nothing)
```

### Last peephole

[`CIR65Peephole`] follows what A, B, X and Y hold with the [shared pass](#what-registers-hold) (a
register, a constant or a word of the function's own memory each), and takes out:

- a `cpy` into a register of the value it already holds, or of a register that was copied from it
  and that it hasn't changed since, when nothing reads the N and Z it sets;
- a `cpy W, 0` where W is already 0 (one is written before every `mul` and `div`).

Then it runs the [shared branch passes](#branches), and its own: a `bra` to a label whose code is
a `ret` is a `ret`.

### Pseudo registers

[`IR65PseudoWithoutW`]: the pseudo registers are `$0000` to `$00FF` whatever W holds.  The passes
before tell a pseudo register from other memory by its `+ W`, so it is written that way until this
last pass writes each as `[n]`.

## More

- [Optimiser](optimiser.md): what is done to the IR before the back end.
- [W65C816 Code](w65c816.md) and [65C64 Code](65c64.md): what each back end writes.
- [W65C816 design](design/w65c816.md) and [65C64 design](design/65c64.md): how the back ends and
  their passes are built, and what was measured.

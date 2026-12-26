REPORT B: IR, optimiser, peephole passes, IR design

Pages (abbreviations used below):
- IR   = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/ir.md
- OPT  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/optimiser.md
- PEEP = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/peephole.md
- DES  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/design/ir.md
Code folders: CCL = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib, C65 = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib

Stopped early on the coordinator's instruction; section E says what was covered.

What checked out (no finding): every IR opcode in IR's instruction table against EIROpcode and gasIROpcodes (CCL/IROpcode.h:28-95, IROpcode.cpp:47-118), none missing or extra; the six written flags and the opcodes each is allowed on; the order of all 34 round passes and both after passes with their following passes against CIRPipeline::SetStandard (CCL/IRPipeline.cpp:96-142); all 36 rows of IR_PASSES are described on OPT; each target's pass choices (CCL/CPPTarget.cpp:549-561, C65/CPPTarget65C64.cpp:415-428); inline limits 24/48/96/32/4 and 64/128/192/64/4; the limits 16 rounds, 4 inline rounds, 8 (rotate), 48 and 4 (unswitch), 131,072, 16 bytes, 8 bonus, 4,096, 256, 3/3/4,000, 32 (import); the W65C816's eleven passes and the 65C64's six, names and order (C65/IRW65C816Backend.cpp:1284-1297, C65/IR65Backend.cpp:270-278); the four shared branch passes and their order; all links and anchors on the four pages.

A. FINDINGS

1. DES:435-439 | ERROR (stale status) | verified
   - "Of tail calls ([`TailCallPlan.txt`], still open): - DebugLib's stack walk hasn't been looked at after a tail call; the stack walkers above have."
   - The plan is finished: CCL/TailCallPlan.txt:1 "Status: finished 2026-12-22 — steps 0-4, 6 and 7 built ...; step 5 won't do".  Its step 6 (lines 77-83) says DebugLib never had a stack walk (it was one header, now HCP65's Kernal/HCP65DebugMessage.h) and the debugger's call stack is the IDE's, by the walkers.  So the first item is not an open item at all.
   - Replace 435-439 with: "Of tail calls: a call that pushes arguments is never a tail call, and won't be: the callee's arguments would have to be written over the function's own, and the calls made jumps so far saved the 65C64 at most 0.25% of its cycles."  Delete the DebugLib item.

2. IR:210-211 | ERROR | verified
   - "`thrown` and its branch are only written where the callee may throw and the caller has something to clean up."
   - The front end writes them after every call that may throw, whether or not there is anything to clean up: CCL/CPP65IRFrontEndExceptions.cpp:71-91 (TestThrown returns early only on `!CallMayThrow(pcFunction) || mbUnsupported`; with nothing to clean up the landing block is the function's way out).  A caller must still stop and pass the exception on.
   - "`thrown` and its branch are written after every call that may throw: in a program built with exceptions, a call of any function not declared `noexcept`, and any call through a pointer.  With nothing to clean up, the branch goes straight to the function's `throw`."

3. IR:103 | ERROR | verified
   - "`inbank` | `ptradd` | The result is in the pointer's 64KB bank: the W65C816 adds only the low 16 bits."
   - Nothing sets the flag (only the parser) and no back end reads it: grep of IRF_InBank / InBank over CCL and C65 finds only IROpcode.h:131, IROpcode.cpp:108,126 and two places that clear it (IROptimiserAddresses.cpp:379, IROptimiserRanges.cpp:613-615).  DES:47 says the same thing rightly: "Kept room for near and far W65C816 pointers.  Neither target uses more than the default space".
   - "The result is in the pointer's 64KB bank.  Kept for near and far W65C816 pointers: the front end doesn't write it and neither back end reads it."

4. IR:60 | ERROR | verified
   - "Conversions | `copy sext zext trunc`, written `op T v to T`"
   - `copy` is not written that way: its shape is IRSH_Operands (CCL/IROpcode.cpp:66), text `%s = copy i32 %r` (CommonLibraries/Tests/TestCppCompilerLib/TestCppCompilerLib/TestIR.cpp:215).  And the opcodes that are written `op S v to T` include the float conversions and `ptrtoi`, `itoptr`, `spacecast` (IROpcode.cpp:99-104, 109-111; TestIR.cpp:219, 234), which the Floats and Pointers rows don't say.
   - Row: "Conversions | `sext zext trunc`, written `op S v to T` (so are `sitof uitof ftosi ftoui fext ftrunc ptrtoi itoptr spacecast` below); `copy T v`".  IR:308 ("conversions are `op T v to T`") is then right as it stands if it is read as all of those; better "`op S v to T`", S the operand's type.

5. DES:216 | INCONSISTENCY (page against itself, against OPT and the code) | verified
   - "ConstantDivisions (W65C816) makes `x / c` a multiply by a reciprocal and a shift"
   - The 65C64 runs it too when preferring speed: DES:131 ("Preferring size, not ConstantDivisions"), DES:134 ("None: preferring speed, every exact reciprocal is made"), OPT:57-58, C65/CPPTarget65C64.cpp:423-427.
   - "ConstantDivisions makes ... ; on the W65C816 only where the target's [`CIRDivisionCosts`] say ..." (drop "(W65C816)").

6. DES:3-4 | INCONSISTENCY | verified
   - "[The IR](../ir.md) says what the IR is (types, instructions, text form, the passes in a line each)"
   - IR has no list of passes; they are on OPT, which the introduction never links.
   - "[The IR](../ir.md) says what the IR is (types, instructions, text form, verifier), [Optimiser](../optimiser.md) what each pass does and in what order, and ..."

7. OPT:449-455 and DES:290-296 | INCONSISTENCY | verified
   - Row "... where the profile says the call is hot | 96 | 192" (65C64 column 96).
   - The 65C64 never uses a profile: CCL/CPPTarget.cpp:445-448 (UsesProfile false; only C65/CPPTargetW65C816.cpp:762 overrides it), OPT:545 "On the W65C816, a build can use a profile", DES:135 "Profile | Yes | No", DES:403.  The 96 is set (C65/CPPTarget65C64.cpp:41) but never reached.
   - Put "(not used: the 65C64 takes no profile)" beside the 96, or a dash, on both pages.

8. IR:359 against DES:146-158 and OPT:42 | INCONSISTENCY | verified
   - IR "The passes ask a few analyses": CIRDominators, CIRLoops, CIRLiveness, CIRSSAUpdater, SIREdgeCondition.  DES "Analyses": CIRDominators, CIRDefinitions, CIRLoops, CIRRanges, CIRMostRules, CIRAddresses.  OPT: "the dominator tree, each temporary's definition and uses, the loops".
   - Three different lists under one name.  And CIRLiveness is not asked by any optimiser pass: it is used by the back ends (CCL/IRBackend.cpp, IRDebugPlaces.cpp, C65/IR65Places.cpp; no IROptimiser*.cpp names it).
   - IR:359: "The passes and the back ends ask ..."; mark CIRLiveness "(the back ends')"; add CIRDefinitions, CIRRanges and CIRAddresses to IR's list or say "the optimiser's own are on the design page".  DES's table could add CIRLiveness and CIRSSAUpdater, or say they are on the IR page.

9. IR:107 against DES:45 | INCONSISTENCY | verified
   - IR: "A pass that rewrites one so that it may overflow takes the flag off."  DES: "... or moves it to where it may not have run (hoisting), takes the flag off".  Code comment agrees with DES (CCL/IROpcode.h:144-146).
   - IR:107: "A pass that rewrites one so that it may overflow, or moves it to where it may not have run, takes the flag off."

10. DES:9-10, 161, 175-176, 226, 233, 266, 383, 431-432, 435 | RULE (plan files and internal shorthand on a website page) | verified
   - "[`IR.txt`] and [`OptimiserPlan.txt`]" (9); "the third list of them that finding 63 named" (161); "That consolidation was `OptimiserPlan.txt` (2026-11-21 and 22, SmellCheckFindings 60 to 74 and 97)" (175); "stage 11's switch" (226, 233); "The plan had a `tail` flag" (266); "OptimiserPlan's \"same code\" stages" (383); "`OptimiserFollowUpPlan.txt`'s ... the plan is kept as the record its stages are cited by" (431); "[`TailCallPlan.txt`]" (435).
   - A reader can't know finding 63, stage 11 or SmellCheckFindings.  Say what was done in words: 161 "so there is no third list of them"; 226 "came when UpperBound was moved to the shared rules"; 233 "It took back the bytes that move cost"; 383 "that is how changes meant to leave the code the same were proved"; delete 9-10 and the plan names in 175, 431, 435.

11. DES:429-433 | RULE (Not done names things that are done) | verified
   - "Nothing of the optimiser.  The last items were ... each built or closed (finished 2026-12-04 ...).  HoistInvariants marking what it moves with the loop's line was built 2026-12-10"
   - A Not done section that lists finished work and dates.  Keep "Nothing of the optimiser." and delete the rest (the hoisting line is already said at DES:372-374).

12. DES, dates of choices and removals | RULE (who chose what or when) | likely
   - 45 "([`IRF_NoSignedWrap`], 2026-12-04)"; 60 "were taken out on 2026-12-04"; 202 "Until 2026-12-04 it took any sign extended counter"; 206 "tried and taken out (2026-10-29)"; 226 "since 2026-11-22 the cost rule decides each one"; 277 "**The W65C816's are off** by default (...; 2026-12-05)"; 378 "Until 2026-11-25 they were taken out before the passes"; 14 "Until 2026-10-24".
   - These date decisions and changes, not measurements.  Drop the dates (keep the ones that date a measurement, e.g. 213, 229, 271, 298).  About 20 measurement dates remain; they are within the rule as I read it.

13. DES:141, 143, 204, 211 | RULE (code not named by a reference) | likely
   - "`IROptimiserInternal.h`" (141) should be [`IROptimiserInternal.h`]; "(`TestCPP816UnsignedCounterAsShort`)" (204) and "(TestIROptimiserZeroExtendedCounters in `TestCppCompilerLib/TestIR.cpp`)" (211) should be `#!case` citations as on OPT:408-412; 238 "(ExtendedCounter, BiasSignedIndices, MergeAddressPhis)" names a function, [`CIRCounterPasses::ExtendedCounter`], plain among two pass names.

14. OPT:70-82 | INCONSISTENCY (table against sections) | verified
   - Row "19 to 32 | ... SplitLoopAddresses ... | Loops, Counters, Idioms"
   - SplitLoopAddresses is described under Addresses (OPT:327), which the row's groups leave out.  Add "[Addresses](#addresses)" to that row.

15. DES:104-115 | INCONSISTENCY (table against the pass table in code) | verified
   - CIRBlockPasses row leaves out EliminateTailRecursion; CIRLoopPasses row leaves out LessLoopTests, SinkLoads and HoistCommon; CIRCounterPasses leaves out ReduceMultiplies and ReduceDivisions (both mcCounterPasses, CCL/IRPipeline.h:83-84, 111-112; OPT files ReduceDivisions under Divisions); CIRAddressPasses "Address shapes for the W65C816's index registers" also has SplitLoopAddresses, which both targets run.
   - Add them, or say "among others" once.

16. PEEP:57-76, 245-255 against DES:261-265 and the code | INCONSISTENCY (omission) | verified
   - PEEP gives the 65C64's tail calls a section (pass 6) but says nothing of the W65C816's, which DES:262-264 calls "its last pass over the code" ([`CIRW65C816Backend::TailCalls`]).  After the eleven passes the W65C816 back end runs DropFrame, TailCalls, IR816ClearExitCarries and then the exits' tidying (C65/IRW65C816Backend.cpp:576-591); PEEP:249-250 says only the exits come "after the last of them".
   - Add to PEEP's Exits section (or a short "After the passes"): "Before the exits are tidied a call in tail position becomes a jump ([W65C816 Code](w65c816.md); off by default)".

17. PEEP:170-171 | ERROR (small) | verified
   - "round after round until none changes anything"
   - At most 8 rounds: IR816_BRANCH_PASSES, C65/IRW65C816Branches.cpp:34, 702.  "... until none changes anything (at most 8 rounds)".

18. Terms, across the set | INCONSISTENCY | verified
   - The same test suites are "the Lib65 suites" (OPT:547), "the 65 suites" (PEEP:105), "the three `65` suites" (DES:271) and "the three *65 suites" / "every *65 program" / "the *65 suites" (DES:165, 176, 182, 386).  The lone `*` is literal today only because no paragraph has two.  Pick one (the project's own notes say "the Lib65 suites").
   - "FatBench" and "TestFatBench" (DES:407, 408) are one program under two names.
   - Column order: pipeline tables are "W65C816 | 65C64" (OPT:55, DES:129), inline limit tables "65C64 | W65C816" (OPT:449, DES:290).
   - OPT:256 "rounds toward zero", IR:246 "round towards zero".
   - OPT:236-237 "marked as staying in the object" is IR:104's `inarray` ("inside an array of under 64KB starting at the pointer"); OPT should name the flag.

19. DES:393 against DES:425 | INCONSISTENCY | likely
   - "The profile is for speed, on the W65C816 first" against "Not built ...: Profile-guided passes on the 65C64, which isn't a real processor."  "first" promises a second.  "on the W65C816 only".  "the FAT code is what it trains on" (393) is jargon nobody has defined.

20. DUPLICATED MATERIAL between OPT and DES (report only; facts agree except where a finding above says otherwise) | ORDER | verified
   - "A unit's way through": OPT:13-24 and DES:86-97.
   - Round and after passes: OPT:30-36, 84-85 and DES:119-124.
   - Each target's passes: OPT:50-66 and DES:126-135.
   - Inlining, table and bullets nearly word for word: OPT:445-487 and DES:286-320.
   - Across units: OPT:489-509 and DES:348-353.  Whole-unit passes: OPT:511-538 and DES:327-336.  Profile: OPT:540-560 and DES:388-416.
   - Pass descriptions: DES:190-243 restates OPT's slots, loads, loops, divisions, addresses and idioms before adding its measurements.
   - Tail recursion's conditions: OPT:132-138 and DES:250-260.
   - A design page that kept only the why and the measurements, and linked to OPT for the what, would be about a third shorter and couldn't drift (findings 5, 7, 8, 9 are drift).
   - Within OPT: the across-units bullet at 482-484 repeats the subsection at 489-500 just below it.

21. IR:269-288 | ORDER | likely
   - Heading "Globals", but from line 281 it is the symbol attributes of functions (`nowrites`, `nothrow`, `regcall`) and their text form.  Split off "### Symbol attributes".  IR:172 uses "`restrict` parameters" before anything has said a parameter can be `restrict` (written `ptr restrict %p`, CCL/IRParser.cpp:985); nothing on the page says so at all.

22. DES:182-184 | ORDER | likely
   - "A change to the optimiser may change the code if every *65 program still passes ..." is the rule for changing the optimiser, at the end of "Analyses".  Give it its own heading ("Changing the optimiser") or move it to the head of "Optimiser".

23. PEEP:104-106 | ORDER | likely
   - "Following the carry so far keeps 0.02% to 0.06% more of the W65C816's bytes in the 65 suites than looking only at the branches after the compare did, which dropped a compare whose carry was read later."  A measurement and a bug's history in a user page's list; unchecked (not in the code's comments).  Move to design/w65c816.md.

24. IR:249-250 | ERROR (citation too narrow) | likely
   - "where C++14 leaves them unsequenced ([expr.call] p8)" covers only the call (N4140 [expr.call] p8, n4140.txt:8563-8566: postfix expression and arguments).  `a[i]`, `a = b` and `a << b` are unsequenced by [intro.execution] p15, not checked by me in the text.  Cite both.

WRITING (worst first; all report only)

25. OPT:524-526 | WRITING | "Only a parameter worth it is: one that is, or that something worked out from is, a shift's count, a multiply's or divide's operand, or passed on to such a parameter" — can't be parsed.  "A parameter is specialised only when it pays: when it, or a value worked out from it, is a shift's count or a multiply's or divide's operand, or is passed on to such a parameter."
26. OPT:529-532 | WRITING | "nothing goes from a function with a parameter whose address is taken, one another unit can call, or one whose address is taken" — "whose address is taken" twice, of a parameter and then of a function.  "nothing goes from a function that another unit can call, whose own address is taken, or one of whose parameters has its address taken."
27. OPT:132-134 | WRITING | "The last thing a function does is a call whose result it returns as it is (or, ...), perhaps through a block that only returns it; with exceptions the call may also be tested, its exception going straight on." — a definition that reads as a statement.  "A call is the last thing a function does when ..."
28. DES:205-208 | WRITING | "A pass that replaced a loop counter tested only by a test of a pointer stepped with it was tried and taken out" — read three ways.  "A pass was tried that replaced the test of a loop counter by a test of the pointer stepped beside it, where nothing else read the counter; it was taken out: ..."
29. DES:196-208, 215-224, 225-230 | WRITING | bullets of 13, 10 and 6 lines each holding several passes, history and measurements; split one pass a bullet, measurements in a sentence of their own.
30. DES:223-224 | WRITING | "The quotient of a division by a constant stays `add q, 0`, not `copy`: a copy is a back end's place of its own, which no pass removes." — obscure; say what a copy costs in the back end.
31. DES:225-230 | WRITING | "without them the switch cost TestSupportLib65 on the W65C816 419 bytes for 2,253,142 fewer cycles, and with them 16 kinds of 32 bit reciprocal are calls again.  Measured ... against the W65C816 suites without the rule: without it every suite is bigger" — three "without"s with different referents.
32. PEEP:98-106 | WRITING | one bullet of nine lines, nested brackets ("(a signed compare's top word, an `eor` and a `bpl` to a `bcc`, and `rep m`)") inside a sentence that already has a colon list.  Split: what goes; when the compare stays; what counts as reading the carry.
33. PEEP:188-195 | WRITING | a list written as one eight-line sentence of semicolons (what gives a register a value, what forgets it).  Make it a list.
34. PEEP:59-61 | WRITING | "The first rounds tidy straight-line code; ... the last pass works across labels." — they are passes, not rounds ("round" means something else on OPT), and passes 5 and 9 work across labels too.  "The first six passes tidy straight-line code and branches; ... the last follows registers across labels."
35. IR:109-113 | WRITING | "`nsw` is allowed by the opcode rather than the table's flags" — the reader has just been told the table says "whether it may overflow as a signed number", so "the opcode rather than the table" contradicts.  "`nsw` is allowed on the opcodes the table marks as overflowing, not through its column of flags."
36. IR:280-288 | WRITING | nine-line paragraph, five ideas; line 285 is 127 columns (not reflowed by me).
37. DES:65-79 | WRITING | "the target shows through in a few places only:" introduces six bullets of which only the second and third are about the target.
38. DES:179-180 | WRITING | "These analyses are matchers asked of a phi, not kept lists" — "These" has no referent after the sentence about OptimiserPlan; it means MatchCounter and the helpers of 171-175.
39. DES:372-374 | WRITING | "Code moved out of a loop takes the loop's line: what a pass hoists out of a loop is marked with the loop's own source line" says one thing twice; "Debug builds keep the optimiser." is a stray sentence.
40. DES:21 | WRITING | "(TestMapStringIntAndPointer on the 65C64, steps): 2.33B" — "steps" as a unit is never explained (instructions run?).
41. DES:298-300 | WRITING | "against 14.7% for 8.2% at 16/32/64/24" — the four numbers' meaning (plain, loop, hot, calls) is left to guess.
42. DES:355-360 | WRITING | "(a hole nothrow had already)" — shorthand.
43. DES:121 | WRITING | "until a round changes nothing or after [`IR_OPTIMISE_ROUNDS`] (16)" — "or until 16 rounds have run".
44. DES:401, 408-411, 239 | WRITING | TestNumber on the W65C816 is 59G, 68G to 58.7G, 100.5G to 52.35G and 11.0G to 10.7G cycles in four places; only the last paragraph (413-415) hints why (CNumber became BCD).  Say once that the figures are from different dates and programs.
45. IR:361-362 | WRITING | "a block nothing reaches is in none" — in no tree?  "has no dominator".
46. PEEP:253-254 | WRITING | "is loaded straight into Y before (it can't be read ...)" — before what: "before S moves".
47. OPT:457-487 | WRITING | "It decides by size, with limits the target sets" leads a list of thirteen bullets of which the last five (source places, across units, indirect calls) aren't about the decision.
48. IR:129-131 | WRITING | odd line break mid-sentence ("and `thrown`" / "straight after a call"), harmless.

More of the same sort, not listed: about 10 on DES (bold lead-in bullets that run to several ideas; "see each back end's page" at 264 with no link), about 4 on OPT (long bullets at 266-280 and 405-412), 2 on PEEP.

B. PER PAGE

- IR: order mostly sound.  I would put Globals (with symbol attributes split off) straight after "Functions, blocks and phis", and "What the front end writes" after "Text form": as it is, the module's parts are spread over Types (spaces), Functions and a late Globals, with a list of C++ behaviours between.  Writing is good and concrete; its one habit is packing a rule, its exception and two case citations into a single sentence.
- OPT: sound, and the best of the four.  "Whole-unit passes" should come before "Inlining", as they run first and the page's own "A unit's way through" says so.  The pass bullets for ConstantDivisions and ReduceStrength are too long; two sentences in Whole-unit passes don't parse (25, 26).
- PEEP: order sound (shared, W65C816, 65C64).  Clear examples.  Hurt by lists written as one long sentence (32, 33) and by one measurement that belongs on a design page (23).
- DES: order acceptable (why, choices, front end, optimiser, tail calls, inlining, lines, profile, not done), but it is half a second copy of OPT and half a dated log: plan names, stage and finding numbers, "until <date>" history and a stale Not done.  That habit hurts it most; cutting the restated what and the history would fix most of findings 5-13.

C. EDITS MADE

None.

D. FACTS

- Round passes repeat until a round changes nothing or 16 rounds | OPT:32, DES:121
- 34 round passes, then NarrowMultiplies and BiasSignedIndices once | OPT:70-85
- A function is inlined into and optimised again up to 4 rounds | OPT:21, DES:93
- Inline limits 65C64 24 / 48 / 96 / 32 calls, W65C816 64 / 128 / 192 / 64; preferring size 4 | OPT:449-455, DES:290-296
- No function grows past 4,096 instructions by inlining | OPT:461, DES:307
- A callee with more than 256 bytes of slots isn't inlined into recursion | OPT:464, DES:310
- 8 more instructions for each constant argument compared | OPT:457, DES:304
- Functions exported to other units: up to 32 instructions | DES:348
- Constant arguments: 3 values, 3 rounds, functions up to 4,000 instructions | OPT:524, DES:331
- RotateLoops copies a test of up to 8 instructions; UnswitchLoops 48 instructions, 4 loops | OPT:348, 370
- ConstantDivisions checks up to 131,072 values | OPT:267
- Loop idioms: counts of 16 bytes or fewer stay loops | OPT:434, DES:242
- Pointers are 4 bytes on both processors, one space `default` | IR:41, DES:47
- `this` in X on the 65C64 (`thiscall`) | IR:105, DES:73
- Exception flag is the carry on both back ends | DES:48, IR:225
- W65C816 divide routines leave the remainder at D + 5; 65C64's `div` in B, unsigned only | DES:133, OPT:282
- Tail calls: `mbTailCalls` on by default, `mbW65C816TailCalls` off; never in code for a debugger | OPT:60-61, 138, DES:277-282
- Only the W65C816 uses a profile | OPT:545, DES:135, 403
- W65C816 has eleven peephole passes, 65C64 six (`gasIR816Passes`, `gasIR65Passes`) | PEEP:59, 260
- Zeroed array elements: together when more than 16 bytes, 4 bytes a store, a loop past four | IR:261-264

E. COVERAGE

Read in full, every line: IR (1-412), OPT (1-566), PEEP (1-376), DES (1-439).

Checked against code: the opcode and flag tables, pass list and order, target pipelines, limits, peephole pass tables and their order, links and anchors (all as listed at the top).  Not reached when stopped: the numbers in PEEP's Tail calls section (the `pul V` / `jmp _Callee__Fi.a` example), the IR interpreter's table (IR:399-406), the verifier's lists (IR:323-347), the measurements on DES (none can be checked from the code), most `#!case` citations against what their tests show (five spot-checked, all right), and the one edit I had intended (OPT:256 "toward" to "towards") was not made.

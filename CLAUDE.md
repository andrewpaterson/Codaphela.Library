# CommonLibraries

The Codaphela project's shared C++ libraries and their tests.  The project's repositories are checked out
side by side in one folder (CommonLibraries, HCP65, HCP65-IDE, LogiCim, HCP65-Sculpt); the others find this
one at `../CommonLibraries`, and builds go in a shared `../build`.

## Layout

- `Libraries/<Lib>`: one folder per library, each with a Visual Studio project (`<Lib>.vcxproj`).  BaseLib
  (collections, text, files, parsers) is the base; StandardLib adds objects and persistence (Codabase),
  SupportLib images, fonts, sound and geometry, WindowLib the windowing toolkit, SoundLib a game's sounds, CppCompilerLib the C++
  compiler for the HCP65's processors (its 65 back ends are HCP65's CppCompiler65Lib), AssemblerLib the
  toolchain's interfaces, MicroprocessorLib the processor simulators, EmulatorLib what a computer's emulator is made of
  (its thread, its screen, its game controllers).
- `Tests/Test<Lib>`: each library's test program, a `CMakeLists.txt` beside its `.sln`.  The tests that need HCP65's
  libraries are HCP65's (`../HCP65/Tests`): `TestBaseLib65`, `TestStandardLib65`, `TestSupportLib65` and
  `TestWindowLib65` run TestBaseLib's, TestStandardLib's, TestSupportLib's and TestWindowLib's tests compiled for the
  65C64 and W65C816 (a test TestWindowLib's `main` calls is a program there: see the comment in it), and
  TestEmulatorDebugLib tests EmulatorDebugLib.
- `Tools/`: small programs.  `repos.py`: status, pull and push across all the repositories
  (`python3 repos.py status`); its `commit` stages everything.

## Documentation

- A library's documentation pages are in its `Docs` folder, laid out as the website's paths and listed as items of
  its `.vcxproj`.  Design pages (how it is designed and why, its decisions and what isn't done): BaseLib's,
  StandardLib's and WindowLib's in `Libraries/<Lib>/Docs/libraries/<lib>`, the compiler's in
  `Libraries/CppCompilerLib/Docs/compiler/design`.  The compiler's user pages are
  `Libraries/CppCompilerLib/Docs/compiler`; its 65 back ends' pages, design and user, are HCP65's
  `../HCP65/Libraries/CppCompiler65Lib/Docs` (with `65c64/calling-convention.md`), the 65C64 simulators'
  `Libraries/MicroprocessorLib/Docs/65c64/emulator.md`.  The website (MkDocs, `../HCP65/Website`) gathers every
  repository's `Docs` folders through its `mkdocs.yml`'s `extra.sources`; `../HCP65/Website/DocsPlan.txt` is the
  plan for the documentation.  Read a library's design pages before changing it.
- A library's home page (`Docs/libraries/<lib>/index.md`) has its Pages section straight after the introduction: a
  table, `| Page | Covers |`, a row each page wrapping to three lines at most, the Classes page last once the library
  has one.  It has no Decisions section (the user: "it reads really strangely"); a decision goes on the design page
  it is about.
- A design page's main classes name it in their headers, one line above the class, `//Design page: Docs/...`
  (`DocsPlan.txt` G1); a new design page adds it to its own.
- A class's description, `Name.md` beside `Name.h` (a `##` section a class, a `###` section a member), is made into
  its class page on the website; `../HCP65/Website/DocsPlan.txt` J8 is their standard.  Every class and member of
  BaseLib is described, and the site build fails on one that isn't (`classes_finished` in
  `../HCP65/Website/mkdocs.yml`), so a new one is described with the code that adds it; elsewhere only the classes
  the user names as stable are.  Before writing or changing a member's description, read its body, then ask the index
  for the uses of what it touches, the fields it writes and the members it calls or is called by (`hcp65index -usages
  <members> <solution.sln>`; `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding what a member's
  description depends on"), and read those bodies too, as far as the effect the text will describe.  Each verb says
  what the member's own body does (sets, adds, returns, frees); an effect elsewhere is named as the code that has it
  ("CMaps::Blit draws it").  A claim the code doesn't settle is marked as unsettled, not written as fact.  Write each
  section as sentences a reader new to the class can follow: a function's starts with a verb saying what its body does
  ("Initialises the map and marks it active", never "The map, active"), though one that only answers a question may
  start with what it returns ("Whether ...", "How many ..."), and no section leaves its reader to work out what a word
  stands for from another section (J9).
- A design page is written as a class's description is (J9): plain sentences a reader new to its subject can follow,
  each verb saying what the code it names does, and a claim the code doesn't settle marked as unsettled.  Its
  paragraphs are short, one idea each and at most about eight lines; things alike (modifiers, checks, cases) go in a
  list, and a subject with several ideas gets a heading of its own.
  It has no Decisions section: a decision is said where its subject is, as what the code does and why (the user:
  "it reads really strangely", 2026-12-20).  Nor does it say who chose what or when ("I asked for", "my ruling",
  "the user's choice", "(decided 2026-12-04)"); something chosen but not yet confirmed is listed in Not done.
- Name code in a page with a reference: [`CTextArea`], [`CTextArea::ReplaceRanges`], [`CShape::Init(int)`] or
  [`BaseLib/Chars.h`].  The site build links it to its line on GitHub and fails on one that names nothing; a plain
  `CTextArea` naming a real class is a warning.  A span that isn't C++ but looks it is written `#!text abs`.  A macro
  is a reference by its name, [`MESH_UNWRAP_PAGE`], linking to its `#define`; one only the configuration or the
  compiler defines has no `#define`, so is written plain.
- A page names a file of its own folder, the one its `Docs` folder is in, by its path in that folder: on
  ProceduralLib's pages [`SolidFlat.h`] and `TexturePlan.txt`, never [`ProceduralLib/SolidFlat.h`].  The site build
  fails on a reference that names a file of the page's own folder with more than that, and a name that files in
  several folders end with is the page's own folder's.
- A ```` ```cpp ```` block in a page compiles (the site build checks it, `hcp65index -examples`, as the project the
  page is an item of compiles): a hidden comment under the page's title, `<!-- cpp`, then the `#include`s and the
  declarations its examples use without declaring, then `-->`, goes before each block; a block of statements is
  compiled in a function.  ```` ```{.cpp .no-check} ```` is for one that shows an edit, not an API.
- A finished plan becomes a design page and is deleted, the page naming its last commit (`DocsPlan.txt` decision 17);
  one that code or tests cite by step is kept as that record, with a note at its end, and isn't added to.
- Plans still being built from are text files beside their code; `python3 plans.py` lists them, from their status
  lines (below).  The larger ones:
  `Libraries/CppCompilerLib/Cpp14CompliancePlan.txt`, `Libraries/CppCompilerLib/W65C816.txt`,
  `Libraries/CppCompilerLib/CodeGenerationHandoff.txt` (rulings),
  `Libraries/BaseLib/CodabaseLayers.txt`, `Libraries/MicroprocessorLib/65C64Simulator.txt` (the 65C64 simulators'
  rulings), `Libraries/WindowLib/WindowThreads.txt` (the window thread, parked after step 0; its items
  A-E, a frame drag painted, input stamped at its message's time on Windows and X11, precise waits and dialogs posted
  rather than shown from ticks, built instead).

## Building and testing

- CMake reads each target's sources from its `.vcxproj` and g++'s options from the projects' property sheet,
  `Common.props` (`CMake/Codaphela.cmake`, which every `CMakeLists.txt` includes): a new file goes in the `.vcxproj`
  and its `.vcxproj.filters`, never only in CMake, and an option in the sheet's GCC-x64 groups.
- Every `CMakeLists.txt`, a program's or a test suite's, names its solution and its programs (`codaphela_solution`,
  `PROGRAMS` or `TESTS`): the libraries, which projects a configuration builds and what a program links come from
  the solution's GCC-x64 rows, as the HCP65 IDE's own GCC build reads them, and a project's own defines from its
  `.vcxproj`.  A library added to a program goes in its `.sln`'s rows (and the project's references), not in CMake.
  A test that is a project of its program's solution (HCP65-IDE's, TestHCP65Lib) says `REFERENCED`: only the
  libraries its project references are built.  `CMake/Tests/Solution` tests the module; `compare_builds.py` compares
  the two builds' commands.
- A solution's own platforms are `MSVC-x86` and `MSVC-x64` (and `GCC-x64`, and `HCP65C816` in HCP65's); its rows say
  which of a project's `Win32` and `x64` configurations each builds, and the projects keep those names.  MSBuild is
  given the solution's: `/p:Platform=MSVC-x64`.  `solution_platforms.py` renames a new solution's.
- A test suite, configured into the shared build folder:

  ```sh
  cmake -S Tests/TestBaseLib -B ../build/TestBaseLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
  cmake --build ../build/TestBaseLib64Release -j
  ctest --test-dir ../build/TestBaseLib64Release -V
  ```

  Options: `BASELIB_64` (otherwise 32-bit), `BASELIB_ASAN`, `BASELIB_TSAN` (64-bit, run under `setarch -R`),
  `BASELIB_SIZE16`, `BASELIB_MALLOC`.  Build folder names follow them: `TestBaseLib`, `TestBaseLib64`,
  `TestBaseLib64Release`, `TestBaseLib64Asan`.  The libraries build 32- and 64-bit, Debug and Release.
- CommonLibraries builds and tests with no HCP65 beside it: no code includes an HCP65 library, and no CMake file,
  project, solution or card names an HCP65 folder (TestBaseLib on the HCP65 is HCP65's `Tests/TestBaseLibHCP65`).
  `python3 Tests/CheckAlone.py` says what breaks that (the site build runs it); `-build <dir>` builds and runs every
  suite from a copy of CommonLibraries alone.
- A test runs in its project folder (`Tests/Test<Lib>/Test<Lib>`) and writes `Output/` there.
- HCP65's `65` suites are slow and built Release only.

## Rules for the code

- Before searching the text for where a C++ symbol is defined, what uses, calls or overrides it, a class's bases and
  derived classes, or the pages that name it, ask the running IDE's index with the `hcp65` tools (`find_symbol`,
  `find_definition`, `find_usages`, `find_pages`, `find_hierarchy`, `find_callers`;
  `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/claude-tab.md`, "Asking the index").  It has unsaved edits, and tells one
  class's `Init` from another's.  A search is still right for what isn't a name: comments, strings, build files,
  assembly, code an `#if` leaves out.  With no IDE open on the code, or no such tools in the session, run
  `hcp65index -usages` or search.
- Before declaring a class or struct that holds other things (a list, a pool, a cache, a buffer kept) or hands
  out memory, look for one that exists: read the facilities page
  (`Libraries/BaseLib/Docs/libraries/facilities.md`) and Collection Choice (`baselib/choosing.md`
  beside it), and run `hcp65index -classes <words> [-holds pointer,count,self] <solution.sln>` (HCP65-IDE's
  `hcp65index`; `../HCP65-IDE/HCP65IDE/HCP65IDE/Docs/ide/analysis.md`, "Finding a class that already exists").  If a
  new one is written all the same, its commit message says what was looked for and why what was found wouldn't do
  (CommonLibraries' `ExistingFacilitiesPlan.txt` step 3).
- Each commit starts the Analyse command's run over its lines in the background (a post-commit hook, put in with
  `python3 analysis_hook.py install`; `ExistingFacilitiesPlan.txt` step 5).  The next commit prints what each run
  finished since found; `analysis_hook.py status` lists the runs and `show [<commit>]` prints one.  Answer a run's
  findings before committing again: change the code, or keep a finding out with `//noinspection <Check>: <reason>` on
  the line above it.  `ANALYSIS_HOOK=0` skips the run (a rebase, a series of mechanical commits).  A run reads the
  solutions that have the changed files; "Changed files not analysed" or a "didn't parse" warning beside its count means
  no findings there says nothing.  `analysis_hook.py all` is a whole run, every finding over every solution, made by
  hand when the user asks (`show all` prints it).  On Windows both read the PC's solutions in MSVC's configuration.
- House style is BaseLib's and SupportLib's: heap objects with Init/Kill through `NewMalloc<T>()` and `SafeKill(p)`;
  arrays of pointers as `CArrayTemplatePtr<T>`; `StringCompare`, not `strcmp`; constant tables at file scope with a
  `g` prefix (`gaszNames`); declarations aligned in one tab column per block; tabs, no trailing white space.
  `CChars::WriteString` pairs with `CChars::ReadString`.  File readers parse headers through `CFileBasic` over a
  `CMemoryFile`.  Bit sizes come from `gcTypeNames.GetBitSize`.
- Member prefixes follow the field's type: `mc` for a class, `ms` for a struct.
- Objects (StandardLib): a class holding a `CObject`, a `Ptr` or a collection must itself be a `CObject` (made with
  `OPMalloc`, or `OTMalloc` if it isn't saved, and reachable from the root).  A `Ptr` is a field of a `CObject` declared in `Class()`, or a brief stack
  local; never inside a non-`CObject`.  `CObject`s live only briefly on the stack.  Root object graphs
  (`ORoot()->Add`) in code and tests: an unrooted graph walks itself on every `Ptr` change.  An object with no other
  holder (a dialog, an app) is added to the root, and removed from it to destroy it.
- Every allocation says its object's lifetime: `OPMalloc` (and `OPNMalloc`, `OPMallocHeld`, `OPMallocHeldIn`,
  `OPMallocHeldByRoot`, `OPMallocNoI`, `OPString`) makes a persistent object, one that may be saved; `OTMalloc` and its
  forms a transient one, which exists only while the program runs (the UI, caches, tools made again each run); `OLMalloc`
  and its forms take the lifetime as their first argument, and an object making its own passes `Lifetime()`.  A class
  whose objects are never saved calls `Transient()` in its `Class()` (every UI class does, through WindowLib's), and an
  object of it made with an OP allocator is a logged error.
- In `Class()`, a non-`CObject` field holding pointers (events, `SMemberCall`, structs with pointers) is
  `U_Unknown`; `U_Data` is for pointer-free data.
- `AllocateReplacingNamed` keeps the replaced object's index: the name is the identity.
- Layouts match MSVC: on 32-bit g++ `CObject` has a tail-padding filler (`LINUX_GNU && !BUILD_64`); if base class
  fields change, TestClass's check says whether the filler is still right (sizes in `TestBaseObject.h`, all branches).
- `ARGB32` (SupportLib) keeps red in the low byte: write colours with `Set32BitColour`, not `0xFFRRGGBB` literals.
- StandardLib object code doesn't include `BaseLib/SetString.h` (its `SSetIterator` clashes with StandardLib's): use
  `CMapStringInt`.
- Text drawing uses SupportLib's fonts (`CFontFamily`, `CFont`): extend them rather than writing another.
- MicroprocessorLib's processors each have a cycle level and a fast simulator that must agree: a change to an
  instruction goes in both (`65C64.cpp` and `Fast65C64.cpp`; the W65C816's `W65CCore` and `FastW65C816.cpp`), then
  run TestMicroprocessorLib.  Where the 65C64's documents don't say what an instruction does, ask the user.
- MicroprocessorLib depends on BaseLib and StandardLib only.  WorldLib has rotted: leave it out of surveys and builds.
  DirectXLib is dead code kept as a reference: don't delete it or port it.
- Optimised g++ builds contract `a * b + c` into FMA, so Release and Debug floats differ in the last bits: compare
  floats within a tolerance across configurations.

## Testing recipes

- After a StandardLib change run TestStandardLib, TestWindowLib and TestSupportLib.
- TestCppCompilerLib is the compiler's front end and IR, and runs in seconds; its tests that compile and run 65 code
  are HCP65's TestCppCompiler65Lib (`../HCP65/CLAUDE.md`).  A suite whose main runs its files through TestLib's
  `TestFiles.h` runs them as processes side by side with `python3 Tests/RunParallel.py <suite folder> -jobs 12`
  (`-exe` names the binary; the totals are added up into one `Log.txt`), the long files in parts.
- A new test of the compiler (a test function TestCppCompilerLib's, TestCppCompiler65Lib's or TestLibc65's files run,
  or a conformance case) needs a home on a page before the site builds: its name in the `<!-- tests ... -->` comment
  of the section that writes it up, with a sentence and `` `#!case Name` `` there.  Check before committing with
  `cd ../HCP65/Website && .venv/bin/python tools/check_test_coverage.py` (a fraction of a second; `-left` lists them).
- "All tests, all configurations": every native suite 32- and 64-bit, Debug and Release, plus 64-bit ASan and the
  Size16 builds; HCP65's TestCppCompiler65Lib Release x64 only; the `65` suites Release on the 65C64 and the W65C816
  (argument `W65C816`); TestLibc65 also on the W65C816; the apps built Release x64, not run.  Show the matrix and wait
  for the go-ahead.  Run suites with `BASELIB_BREAK=0` in the environment: unset, a failed assert breaks (SIGTRAP ends a
  run that has no debugger); with it the failure is counted and the run goes on to its totals.  gdb is for a crash.
  A sweep's builds take about 9 GB each: check free space first (`df -h`) and delete them after.
- Leaks: a `BASELIB_ASAN` build, run from the test's folder with
  `ASAN_OPTIONS=detect_leaks=1:replace_intrin=0:detect_stack_use_after_return=0`; a 32-bit one (Size16) adds
  `:quarantine_size_mb=16`, else the default quarantine fills its address space (TestStandardLib's reached 2.1 GB).
- W65C816 size bugs: try the mechanical catchers before bisecting on the simulator: the `BASELIB_SIZE16` host build
  (`-Wconversion`; `(size)a * b` casts and explicit `(size)` hide from it, so grep for them), the W65C816 warnings a
  `65` suite prints as it compiles (`sort -u` of its "Warning" lines), the front end's widening and loop-counter
  warnings, the linker's missing names.  No catcher sees a wrap within one width.
- Windows code compiles here with MinGW (compile only): `i686-w64-mingw32-g++` and `x86_64-w64-mingw32-g++ -std=c++17
  -c -DWIN_GNU_32 -D_DEBUG -I.` over the files each `.vcxproj` lists, from `Libraries`.  Windows SDK headers in lower
  case; no `##` pasting of string literals.
- Warning work leaves CppCompilerLib out.
- Threads: run a TSan build under `setarch -R` (or gdb), and a race TSan saw once in many runs again many times;
  TestThreadLib wants the arguments `--test param1 --param:2`; a crashed run leaves `/dev/shm` names with
  backslashes (delete them with `find -name`).  A sweep's script marks most runs "FAIL rc=1": read each log's totals.
  Never wait on `pgrep -f` in a loop (it matches its own shell); don't edit sources a running `65` suite compiles.
- A `65` suite runs its programs in copies of its folder, `Output/<target>/<project>[.n]` (one a processor and a
  worker): both processors can run at once, but don't start a one-test run (`TEST_PROJECT65_ONLY`) while a whole run
  of the same suite on the same processor is going.  The `65` suites and TestLibc65 take `W65C816` (or `816`) as
  their only argument, else run on the 65C64; TestLibc65's W65C816 run is the 64-bit Release binary.  Their switches
  are on the site's `compiler/testing.md`, their design on `compiler/design/test-suites.md`.
- A sweep: build from `git archive HEAD` snapshots in private folders, and copy the run folder back from the snapshot
  before each configuration.  Classify a run by its last `Total Failed: N`, and one under gdb by
  `[Inferior 1 ... exited normally|with code NN]`; a crash is `received signal` (also `Thread N ... received signal`).
  No LSan pass unless asked.  TestHCP65Lib's ASan run goes in parts, `RunParallel.py` with `-jobs 4`: as one process its
  kernal tests take more than 3 hours.  Its parts' output, ASan's reports among it, is in `Output/<part>Out.txt` and the
  totals in `Log.txt`, all of which the run is classified from.

## Working in these repositories

<!-- This section is the same in every Codaphela repository's CLAUDE.md: change them together. -->

- Several Claude sessions work in these checkouts at once, on the main branch (no private branches or worktrees).
  Run `git status` before touching a file and leave other sessions' uncommitted work alone.  Stage and commit only
  your own files, by path: `git add <paths>` and `git commit -m "..." -- <paths>`; never `git add -u`/`-A` or
  `commit -a`, and not `repos.py commit` (it stages everything).  Check `git show --stat HEAD` after.
- Commit messages have no Co-Authored-By line.  Make commits logical: one change each, its tests with it.
- Bring work from a copy into the main checkout with a 3-way merge (`git merge-file`, or `diff -u base mine |
  patch`), never by copying files over it: another session may have changed the target since.
- Before building a step of a shared plan, `git fetch` and read `git log HEAD..origin/<branch>` for the plan's
  files: a session on another machine may have done it.
- Every plan starts with its status lines, before its title: `Status: <state> <date> — <what is done, or why>`, the
  state one of in progress, not started, parked, finished, won't do or reference (a record or rulings), then
  `Next:` and `Waiting on the user:` lines when there are any.  A new plan is written with them, and the commit that
  builds a step of a plan, or parks or ends it, updates them (a finished plan kept as a record has the Status line
  only).  `python3 plans.py` lists every repository's plans from them (the plan of plans; `-all` adds the finished
  ones).
- The shared build folders (`../build/*`) can hold binaries linked from another session's half-finished edits.  A
  failure seen only there: build the same sources in a private build folder; if that passes, rebuild the shared one
  clean.  Tests rewrite `Output/` in their project folder: run from a copy of that folder when another session may
  be running the same suite.
- Build, run and measure in Release x64 by default; Debug for full test sweeps or chasing a problem.  Say which build
  a number came from.  A speed claim that feeds a decision needs a like-for-like A/B (same commit but the change, in
  the whole test program) judged by instruction counts (callgrind) with the clock beside them.
- Never add or change a `.inspections` file, which turns the Analyse command's checks off, or sets their severity, for
  a folder, unless told to.  Keep one finding out with a `//noinspection <Check>: <reason>` comment, and say if a check
  looks wrong for the code.
- A decision the user states while planning settles that question only: plan with them, and wait to be told to
  build.
- Put decisions to the user one at a time, each explained plainly (what changes, what it costs), with the
  recommended option first, especially outside their speciality.
- Show images as full `file://` paths to the real files; don't make enlarged copies.
- Every tracked file says what it is (`HCP65/Website/tools/check_files.py`, in the website's build): an item of its
  project (plans and notes too), test data, or a row of the `README.md` of a folder above it, whose table
  (`| Files | Are | From |`) says source, generated (with the command and its inputs) or third-party (with where from
  and which version).
- Code files are LF.  `.sln`, `.vcxproj` and `.filters` keep their own line endings and BOM: most are CRLF with a BOM,
  but some are LF (WindowLib's, the IDE's, LogiCim's, many of HCP65's) and some `.sln` have no BOM.  Edit them as
  bytes, matching the file (`git ls-files --eol` says which), and check `git diff --stat` shows only your lines.
  Test `Input` files are kept byte for byte.
- A thread object (a `CWorkerThreadJobs` or `CNativeThread` field or global) is marked for the Analyse command's
  ThreadRole check (`BaseLib/ThreadRole.h`; CommonLibraries' `ThreadSafetyPlan.txt` step 26): `THREAD_NAME(Name);`
  beside it declares its thread and `THREAD_ROLE(Name);` goes on the line above it; a function handing a job on to it
  through a function pointer has `THREAD_RUNS(Name);` above its declaration, and one waiting for a thread by other
  means (a condition variable) `THREAD_WAITS(Name);`.  A mark goes before a declaration, never in a function's body.

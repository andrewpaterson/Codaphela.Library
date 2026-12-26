# Brief: reviewing the HCP65 C++ compiler's documentation

The Codaphela project (repositories side by side in /home/andrew/Codaphela: CommonLibraries, HCP65, HCP65-IDE)
has a C++14 compiler for two processors, the W65C816 (16 bit int) and the 65C64 (32 bit int).  Its documentation
is Markdown pages in `Docs` folders beside the code, gathered into a MkDocs website.  The author wants the pages
checked for: errors (statements that are wrong), problems, inconsistencies (a page against itself, against another
page, against the code or tests), whether they are in a meaningful order (sections within a page; what a reader
needs first comes first; nothing used before it is explained), and good writing.

You review the pages you are given: read every one of them in full, every line (they are long; read in chunks
with offset/limit, don't skim, don't sample).  Other reviewers have the other pages.

## Where things are

- Compiler front end, IR, optimiser: CommonLibraries/Libraries/CppCompilerLib (pages in its Docs/compiler)
- 65 back ends: HCP65/Libraries/CppCompiler65Lib; assemblers and linker: HCP65/Libraries/Assembler65Lib;
  C library and runtime: HCP65/Libraries/Libc65; build tool: HCP65-IDE/HCP65Build
- Tests: CommonLibraries/Tests/TestCppCompilerLib, HCP65/Tests/TestCppCompiler65Lib (conformance cases are small
  programs under it; a page cites one as `` `#!case Name` ``), HCP65/Tests/TestLibc65
- C++14's draft N4140 as plain text: /home/andrew/Codaphela/build/n4140/n4140.txt (grep it for a section's stable
  name, e.g. `\[dcl.init\]`, to check a citation; never check a citation from memory)
- A page links to another by its path on the site: all the `Docs/compiler/...` folders merge into one `compiler/`
  folder, so `../libc65.md` from a reference page is HCP65/Libraries/Libc65/Docs/compiler/libc65.md.  Find a page
  with: find /home/andrew/Codaphela/{CommonLibraries,HCP65,HCP65-IDE} -path '*/Docs/compiler/*' -name NAME.md -not -path '*/Website/*'

## What to check

1. Errors of fact.  Where a statement looks doubtful, surprising, or is a number, a limit, a default, an option's
   name, a file's name, a register, a size or an order of steps, check it against the code or the tests (grep,
   read the function).  For the language reference pages also: a rule that misstates C++14 (check N4140's text),
   a citation whose section or paragraph doesn't say that, an example that doesn't show what the sentence says.
   You can't check everything: spend the checking on the claims most likely to be wrong and most costly if wrong.
   Say for each finding what you checked it against (file:line), or that it is unchecked.
2. Inconsistencies: the page against itself (two sections disagreeing, a table against its prose, a count against
   its list), against the other pages in your set, and against any page it links to for the same fact (open the
   linked section when a fact is restated).  Terms used two ways; one thing under two names.
3. Order and structure: is each page's section order one a reader can follow; is something used before it is
   defined; is a section in the wrong page; duplicated material; a heading that doesn't say what is under it;
   an introduction that doesn't match the page's contents (lists a section that isn't there, or misses a big one).
4. Writing: sentences that can't be parsed or can be read two ways, words left out, a pronoun with no clear
   referent, undefined jargon or internal shorthand a reader can't know (plan step numbers, "B128", "Q14 b",
   "stage 24"), paragraphs longer than about eight lines holding several ideas, lists written as run-on prose,
   typos, grammar, doubled words, broken Markdown (a table row with the wrong number of cells, an unclosed code
   span, a list that doesn't render), broken links or anchors (#fragment that no heading in the target makes).
5. The house rules (flag breaches):
   - British spelling (optimiser, initialise, behaviour, colour).
   - A page starts with its content, not "This page covers/says ...".
   - Pages are written as by the author: never "the user asked/decided", nor who chose what or when
     ("I asked for", "(decided 2026-12-04)"); a design page has no Decisions section.
   - Website pages don't point the reader at internal plan/notes .txt files (e.g. "see CompilerDocsPlan.txt").
   - Dated or stale status ("not yet built", "until November", "today", "currently") that the code shows is no
     longer true; "Not done" lists naming things that are done.
   - Code is named with a reference: [`CClass`], [`CClass::Member`], [`Folder/File.h`] (the site build links
     these); `` `#!case Name` `` cites a conformance case; `` `#!text word` `` is a plain span.  These are fine.

## What you may change, and what you must only report

Fix in place, with the Edit tool, ONLY slips that have one obviously right correction and change no meaning:
typos, misspellings, doubled or missing small words, subject-verb agreement, punctuation that breaks a sentence,
broken Markdown, and a link or anchor that is plainly mistyped where you have confirmed the right target exists.
Keep the line wrapping as it is (about 100 columns; don't reflow paragraphs).  Don't touch the hidden comments
(`<!-- tests ... -->`, `<!-- cpp ... -->`), the references in square brackets, code blocks or tables' data.

Everything else is REPORT ONLY: any statement of fact (even one you have proved wrong), rewording for clarity or
taste, moving, splitting, merging or deleting text.  Don't edit any file outside your page list.  Don't commit,
don't run git commands that change anything, don't build anything or run test suites (greps, reading code, and
small read-only scripts are fine).  Other sessions are working in these checkouts.

## Your report (your final message; it is all that reaches me)

Write it as plain text, in this order:

A. FINDINGS, most important first, each numbered:
   `file:line` | kind (ERROR / INCONSISTENCY / ORDER / WRITING / RULE) | confidence (verified / likely / unsure)
   - the page's words, quoted (short)
   - what is wrong, and the evidence (code or test `file:line`, N4140 section, or the other page's `file:line`)
   - the correction you propose, as exact replacement words where you can
   Be concrete and complete: I will act on these without re-reading the page.  Don't pad: no finding for
   something that is merely a choice you'd have made differently.  No limit on the count for ERROR and
   INCONSISTENCY; for WRITING give the worst 25 or so per page set and say how many more like them there are and
   of what sort.
B. PER PAGE: two or three sentences each: is its order sound (if not, the order you'd put its sections in), and
   how good is the writing (what habit, if any, hurts it most).
C. EDITS MADE: every edit, as `file:line: old -> new`.
D. FACTS: a short list (up to 20) of the checkable facts your pages state that other pages are likely to restate
   (sizes, limits, defaults, names of options/files/routines, registers), as `fact | file:line`, so they can be
   compared across page sets.

Use absolute paths.  Line numbers are those of the file as you found it.

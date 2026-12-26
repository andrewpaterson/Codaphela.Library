REPORT M: classes.md, derived.md, access.md, special.md (C++14 clauses 9 to 12)

Pages (all in /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/):
classes.md, derived.md, access.md, special.md.  N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt.
Cases = /home/andrew/Codaphela/HCP65/Tests/TestCppCompiler65Lib/Conformance/Clauses/*.txt and
TestCppCompiler65Lib/TestCPPConformanceCases.h.

Stopped early on the coordinator's instruction.  What was done: all four pages read in full; N4140 clauses
9 to 12 read in full (lines 18814-24950) and every citation into them compared as I went, plus about 40
citations into other clauses printed and compared (well over 100 citations in all); every link and anchor
in the four pages resolved by script (none broken); every `#!case` name checked to exist (all do) and
REFUSED/accepted checked against the case names; about 35 cases read against the sentences citing them;
data.md 123-475 and objects.md 77-246 read against the layout the pages restate.  Not done: the "(tried)"
claims were not checked (no case, nothing run); the last check I started (finding 9's example) did not run.

A. FINDINGS

1. access.md:383 | INCONSISTENCY | verified
   - "`&B::F` of a protected member function is taken in `D` (the pointer to a field is checked)."
   - Contradicts access.md:120-122 ("`&B::Q` is refused `#!case AccAddressOfProtectedThroughBaseRefused`").
     The case is REFUSED (Clause11.txt:390-400, `int (B::*q)() = &B::Q;` in `D`), and
     CPPAccess.cpp:814-839 (CheckProtectedObject) checks "named for a pointer to member" for any non-static
     protected member.  Line 383 is stale.  It is also absent from the page's own "Where the compiler
     differs" list, which the lead-in at 381 points to.
   - Delete the bullet at 383 and change 381 to "The compiler differs in one place ([where the compiler
     differs](#where-the-compiler-differs)):".

2. special.md:335 and :339 | ERROR | verified
   - "copies or moves the temporary's `K3` part to `o` ([dcl.init] 17.6.3)" and "take `K4`'s copy or move
     constructor ... with what `operator K4()` returns ([dcl.init] 17.6.2)".
   - N4140 [dcl.init] p17 has only 17.6.1 and 17.6.2 (n4140.txt:17789-17822); 17.6.3 is C++17's numbering.
     The copy-initialisation through a conversion function to a derived class is 17.6.2; the direct
     initialisation / casts are 17.6.1.
   - Replace "([dcl.init] 17.6.3)" with "([dcl.init] p17, 17.6.2)" and "([dcl.init] 17.6.2)" with
     "([dcl.init] p17, 17.6.1)".  (The "[dcl.init.ref] 5.2.1.2" at 336 is right; write it
     "[dcl.init.ref] p5, 5.2.1.2" to match the pages' citation form.)

3. derived.md:553-556 | INCONSISTENCY | verified
   - "A function with a deleted definition overriding one without, or the other way round
     ([class.virtual] p16)."
   - Listed only in "Where the compiler differs"; no section of the body says it (the list's rule is that
     each entry is said in its section).  objects.md:97-99 has the vtable half.
   - Add to "Overriding" (after 334): "C++14 refuses a deleted function overriding one that isn't, and the
     other way round ([class.virtual] p16); the compiler takes both, and the deleted function's vtable
     entry then fails to link ([Objects at Run Time](objects.md#function-entries))."

4. derived.md:567-569 | INCONSISTENCY + ERROR in the example | verified (list against body), likely (example)
   - "A base named where a variable or function of the same name hides the class:
     `int B = 1; struct D : B { };` is refused".
   - Only in the list; "Base classes" (19-59) never says it.  And as written the example declares no class
     `B`, so C++14 refuses it too.
   - Example: "`struct B { }; int B = 1; struct D : B { };`".  Add a sentence to "Base classes" after 37:
     "C++14 ignores what isn't a type when it looks up a base's name ([class.derived] p2); the compiler
     doesn't, so `struct B { }; int B = 1; struct D : B { };` is refused."

5. derived.md:556 with :311 | INCONSISTENCY | verified
   - List: "A `static` member function declared `virtual` ([class.virtual] p10)."  Body 311: "A virtual
     function is a non-static member function ([class.virtual] p10)." with no word that the compiler
     doesn't hold a program to it (classes.md:413-414 says it).
   - Add at 311: "; the compiler takes `static virtual` all the same ([Classes](classes.md#static-member-functions))".

6. access.md:509-513 with :262, :280-281 | INCONSISTENCY | verified
   - The list has four accepted things: a class defined in a friend declaration (p2), a friend function
     defined with a qualified name or in a local class (p6), a storage class in a friend declaration (p8),
     a friend function in a local class with no earlier declaration (p11).
   - The body states the p2 rule (262) and the p6 rule (280-281) as if kept, and never mentions p8 or p11.
   - At 262 add "; the compiler takes `friend class B { };`".  At 281 add "The compiler also takes one with
     a qualified name, `friend int M::Get() { ... }`, and one in a local class."  Add a short paragraph in
     "Friends" for p8 and p11.

7. access.md:496-497 with :308 | INCONSISTENCY / ORDER | verified
   - "A class template's instances are one class for access: `Box<int>` names `Box<char>`'s private
     members".  The body has this only as an aside, "A class template's instances are one class here
     (below)" (308): the fact is stated nowhere in a section, and "(below)" points at the list.
   - Give it a sentence in "public, protected and private" (after 58) or "Where access is checked", and
     make 308 link to it.

8. special.md:872-875 with :896-913 | INCONSISTENCY | likely
   - "A class inherits from one base only: with `using B1::B1; using B2::B2;` the second replaces the
     first".
   - So B1's constructors are lost even when B1's and B2's have different parameters, which C++14 takes
     ([class.inhctor] p1, p7 refuses only equal signatures).  The list has only the accepting half ("two
     using-declarations inheriting constructors with the same parameters"); neither "It refuses what C++14
     takes" nor "Not supported" has the refusing half.
   - Add under "It refuses what C++14 takes" (or Not supported): "the first base's constructors when two
     using-declarations inherit from two bases ([inheriting constructors](#inheriting-constructors))".
     Unchecked against the code.

9. special.md:799 | INCONSISTENCY | verified
   - "(`#!case TestCPPSpecialCopyElision` counts the copies and moves of each row)".
   - The test (TestCPPDeclarationsAndAccess.cpp:397-445) counts rows 1 to 8; the last row (a cast's result,
     `T x((T)t)`, `T x(static_cast<T>(t))`, `F(static_cast<T>(t))`) isn't in it.  Rows 1-8 agree with the
     test exactly.
   - "counts the copies and moves of each row but the last".

10. special.md:320 | ERROR (citation) | likely
   - "A qualified name's type is looked for in the class first, then where the name is written
     ([basic.lookup.unqual] p8, [class.qual] p1)."
   - [class.qual] p1 (1.2) sends a conversion-type-id to [basic.lookup.classref] p7, which is the
     paragraph that says "first looked up in the class ... Otherwise ... in the context".
     [basic.lookup.unqual] p8 is about names used after the declarator-id.  The sentence is also unclear.
   - "The type in a conversion function's qualified name, `A::operator I`, is looked for in the class
     first, then where the name is written ([class.qual] p1, [basic.lookup.classref] p7)."

11. special.md:779 | ERROR (citation) | verified
   - "names the compiler's, which hides any of its bases' ([class.copy] p18)".
   - p18 says the operator is implicitly declared; that it hides a base's is p24 (n4140.txt:24520-24535).
   - "([class.copy] p18, p24)".

12. classes.md:53 | ERROR | verified
   - "a class with no data members is 1 byte".
   - A class with a virtual function or a virtual base and no data members has a vtable pointer;
     data.md:355-357 defines empty as no non-static data members, no vtable pointer, no virtual bases and
     only empty bases.
   - "an empty class, one with no data members, vtable pointer or virtual bases, and only empty bases, is
     1 byte".

13. classes.md:681-682 | ERROR (rule) | verified
   - "A union, or a class with an anonymous union as a member, is *union-like*, and the anonymous union's
     members are the class's *variant members*".
   - [class.union] p8: a union's own non-static data members are its variant members too.
   - "...is *union-like*; its *variant members* are a union's own non-static data members and the members
     of an anonymous union in it".

14. classes.md:83 | WRITING (misstates on one reading) | likely
   - "Has no copy or move constructor, copy or move assignment, or destructor of its own that does
     anything".
   - Reads as if a program's own empty copy constructor kept the class trivially copyable; [class] p6
     with [class.copy] p12 needs each not to be user-provided.
   - "Has no copy or move constructor, copy or move assignment, or destructor that the program wrote: each
     is the compiler's, and the compiler's does only what copying or destroying the bytes would."

15. classes.md:101-102 | ERROR (small) | verified
   - "layout compatible when their non-static data members, in order, are of layout compatible types".
   - [class.mem] p16 also asks for the same number of them.  Add "they have as many non-static data
     members as each other and".

16. derived.md:99-100 | citation | unsure
   - "as a virtual base and as a base that isn't virtual too ([class.mi] p4)": the sentence saying so is
     p7 (n4140.txt:20426-20443).  "([class.mi] p4, p7)".

17. derived.md:383-386, 398-399, 413 | WRITING | verified
   - "the override's class being the overridden's class or derived from it"; "The override's class must be
     complete where it is declared, or be the class itself".
   - "The override's class" means the class in the override's return type, but reads as the class the
     override is a member of; at 398 it collides with "the class itself", which is that class.
   - 385: "the class the override returns being the class the overridden function returns or derived from
     it, with no more `const` or `volatile`".  398: "The class the override returns must be complete where
     the override is declared, or be the override's own class".

18. classes.md:201-207 and 209 | WRITING | verified
   - "A class template's instance's is made only where a constructor uses it"; "is the IDE's check's; a
     build's constructor writes it"; "In one the class is whose member it is, wherever the object is made".
   - Possessives with the noun left out, three deep; 209 can't be parsed.
   - 201: "A default member initialiser of a class template's instance is made only where a constructor
     uses it".  209: "Inside a default member initialiser the class in scope is the member's own class,
     wherever the object is made".

19. classes.md:482-485 | WRITING | verified
   - "...so `k` needs no definition for it ([basic.def.odr] p3), and an array's size `#!case ...`, a
     `case` label or a template argument `#!case ...`."  The second half has no verb.
   - "..., and it may be an array's size ..., a `case` label or a template argument ...".

20. classes.md:615-617 | WRITING | verified
   - "A member's copy constructor or destructor doesn't delete the union's ([class.copy] p11,
     [class.dtor] p5), and C++14 refuses both of these, which the compiler takes:".
   - The citation sits on what the compiler does, though the paragraphs say the opposite.
   - "The compiler follows this only for the default constructor: a member's copy constructor or
     destructor doesn't delete the union's, as [class.copy] p11 and [class.dtor] p5 ask.  So it takes both
     of these, which C++14 refuses:".

21. special.md:399-402 | WRITING | verified
   - "It is deleted when a part's destructor is deleted or can't be reached ...; the compiler deletes it
     only for `= delete` on the class's own".
   - "it" is the compiler's destructor in one half and the program's in the other.
   - "C++14 deletes it when ... ([class.dtor] p5); the compiler never does: only a destructor the program
     declares `= delete` is deleted".

22. special.md:340 | WRITING | verified
   - "the copy C++14 lets go left out (finding 22)".  Garbled.  "the copy being one C++14 lets a compiler
     leave out".

23. special.md:266-270 | WRITING | verified
   - "and `Z::operator int()` hides `X`'s": `Z` is never introduced.  "and a `Z : X` with its own
     `operator int()` hides `X`'s".

24. access.md:404-405 | WRITING | verified
   - "`W::f()` in a member of such a `C` is taken too": the paragraph's classes are `V`, `A`, `B`, `C`
     (as `#!case AccessMostAccessiblePath`); `W` is N4140's name.  "`V::f()`".

25. access.md:412-415 | WRITING | verified
   - "`p->x` of an `E*` and a private `E::B` member": `E`, `B`, `x` are N4140's example's names, not
     introduced.  Say "of an enclosing class `E`".

26. special.md:105-107 and 13 more | WRITING / RULE | verified
   - "(tried)" 14 times in special.md (51 across the reference).  reference/index.md "How to read it" never
     says what it means (tried by hand, no case).  Define it once in index.md, or drop it.

27. special.md:687-706 | WRITING | verified
   - A 20-line paragraph: the deletion rule, two functions, eight refused cases, and three places a copy
     is made.  Split: the rule and the functions; a table "Part | Case" of what deletes it; a paragraph
     for where the copy is refused.  Same habit at special.md:113-125, 182-196, 717-729 and
     classes.md:187-199, 237-251, 553-570.

28. special.md:198-217 | WRITING | verified
   - The lead sentence ends "Each object has its own `#!case StaticObjectTemporaryOwnStorage`:" and the
     list under it doesn't follow from it (items are fragments: "An aggregate in another ..., each element
     of an array ...").  Lead with "The temporary may be:" or make the items sentences.

29. special.md:231-240 | ORDER / WRITING | verified
   - "An exception thrown meanwhile destroys those made and not yet destroyed: with an aggregate's next
     value ... in the constructor's body ... and with an element ..." sits in the paragraph on arrays'
     default arguments but is about all three kinds of kept temporary above.  Make it its own paragraph,
     opening "An exception thrown while any of these temporaries is kept destroys it:".

30. derived.md:437-443 | WRITING | verified
   - "So where `final` says which function a virtual call runs, the call doesn't read the vtable: ... the
     object moved to the overrider's class, through a second base or a virtual one; each may then be
     inlined as any direct call."  "So" follows from nothing; one sentence holds four ideas.  Split in
     three: a `final` function; a `final` class; inlining.

31. derived.md:142-149 | WRITING | verified
   - "each base with virtual bases by its base version given its entries in the copied class's VTT".
     "base version" and "VTT" are objects.md's terms (objects.md:161-167), not explained or linked here.
     Link [Objects at Run Time](objects.md#virtual-bases) at the words.

32. derived.md:244-248 | WRITING | verified
   - "So is calling a member function that isn't static found through two subobjects, where `this` would
     have to be converted to the base twice".  It overlaps the bullet before, and "converted to the base
     twice" should be "converted to a base that is there twice".  "N4140's `f()`" names an example the
     page doesn't show.

33. classes.md:336-339 | WRITING | verified
   - "one that matches nothing is taken, which C++14 refuses.  So is a member function template's that
     matches none of the class's": "So is" reads as "so is refused"; it means taken.  "The compiler also
     takes a member function template's definition that matches none of the class's".

34. classes.md:441 | WRITING | verified
   - "A field can't be one": "one" could be a static member or an array without a bound.  "A non-static
     data member can't be an array without a bound".

35. classes.md:468 | WRITING | verified
   - "A `static constexpr` member that is a pointer is its value as well".  "...is read as its value too,
     needing no definition".

36. classes.md:266-268 | WRITING | verified
   - "A member function has no body yet there either."  "A `constexpr` member function can't be called
     there either, as its body isn't read until the class is complete".

37. classes.md:42 | WRITING | verified
   - "calls the function `stat` on the class `stat`".  "declares `s` of the class `stat` and passes its
     address to the function `stat`".

38. special.md:566-568 | WRITING | unsure
   - "the object is made, so its destructor runs, once the first target returns".  In a chain this reads
     as the first target named; [except.ctor] p2 means the constructor that doesn't delegate.  "once the
     constructor that doesn't delegate returns".

39. special.md:728-729 | WRITING (Markdown) | verified
   - The quoted g++ message is broken after "non-", so it renders "non- static const member".  Move "non-"
     to the start of line 729.  (Not edited: I was stopped first.)

40. special.md:815 | RULE | verified
   - "`ReturnedObjects` returns an object both into ..." names a case as a plain code span and cites it
     again in the same sentence.  "One case returns an object both into a declaration and into an
     assignment, which needs a temporary (`#!case ReturnedObjects`)."

41. access.md:492 | WRITING / RULE | verified
   - "A friend known by its name has a case giving what C++14 asks, which the compiler doesn't pass yet."
     True (TestCPPConformance.cpp:100-102 lists AccessFriendByNameOnlyRefused as accepted), but it floats
     above the list.  Move into the bullet at 498-500: "...; the case gives C++14's answer, which the
     compiler doesn't give".

42. access.md:43-51 and 161-166 | WRITING | verified
   - 43-51: one sentence naming seven kinds of member with 11 case names between the words; make it a
     table "Member | Case".  161-166: the four conditions of [class.access.base] p5 as one sentence with
     semicolons; make it a list.

43. access.md:203-209 | WRITING | verified
   - "The same holds for:" follows a sentence with both a refusal and an acceptance, and the fourth item
     ("a protected base outside the classes derived from it") is a place, not a kind of conversion as the
     other three are.  "These are refused in the same way:" and move the fourth out.

44. access.md:475-480 | WRITING | verified
   - "is taken where `return X::a;` is refused (the IDE's checker refuses the template argument); in a
     class template's instance too, but for a static constant's own initialiser".  Three exceptions in one
     sentence; split.

45. derived.md:504-505 | WRITING (Markdown) | verified
   - The table's header row is empty (`| | |`); the page's other tables have headers.  "| Refused | Case |".

46. special.md:742-751 | ORDER | verified
   - "A constructor whose only parameter is `X` itself, `S(S s)`, is refused by C++14 ([class.copy] p6);
     the compiler accepts it" ends a paragraph about `const X&` and `X&`.  It belongs with the copy
     constructor's definition at 609-614, which cites the same paragraph.

47. derived.md:469-477 with special.md:583-598 | ORDER (duplicate) | verified
   - Both pages give [class.cdtor] p4 to p6 with different cases.  They agree.  Keep special.md's and cut
     derived.md's to two sentences and the link, or the reverse.

More WRITING of the same sorts, not listed: about 20.  Mostly a pronoun or "one" far from its noun
(classes.md:175-181, 217, 448; special.md:224-229 "a number's is as any other"), and paragraphs of 10 to 15
lines that are lists of cases (classes.md:815-823, 825-833; access.md:168-180; derived.md:364-374).
No spelling slips, no American spellings, no broken links or anchors, no page framing, no "the user"
wording, no plan-file references found.

B. PER PAGE

classes.md: order follows clause 9 and is sound, but for one thing: "Trivial and standard layout classes"
(third) uses unions and the common initial sequence before "Unions"; it would sit better after "Bit-fields",
or keep it and link forward.  The introduction lists the kinds of class last and leaves out `final` and
"Complete and incomplete classes".  Accurate (two small errors).  The writing is the hardest of the four:
the default member initialiser and static data member sections lean on "one", "it" and bare possessives
until sentences stop parsing.

derived.md: order sound.  The clearest of the four; the lookup steps and the dominance section are good.
Its weak point is the end lists: three entries appear only there.  The covariant section's "the override's
class" misleads.

access.md: order sound.  One stale bullet contradicts the page (finding 1), and the friend rules are stated
as kept where the list says they aren't.  The habit that hurts: N4140's example names (`W`, `E`, `D2`) used
without the example.

special.md: order sound and matches its introduction.  Accurate where checked (the copy and move table, the
deleted and trivial rules, the elision table against its test are all right).  The habit that hurts: very
long paragraphs that are lists of cases, and "(tried)" unexplained.

C. EDITS MADE

None.

D. FACTS

- `int` is 2 bytes on the W65C816, 4 on the 65C64 | derived.md:16-17
- In `struct C : B, A { int c; }` (an `int` in each) `A` is at 4 on the 65C64, 2 on the W65C816 | derived.md:58-59
- Layout order: non-virtual bases as written, the vtable pointer and fields, then virtual bases | derived.md:539 (agrees with data.md:295-306)
- Members are laid out in declaration order whatever their access; `char`s at offsets 0 to 3 on both | classes.md:150-153, access.md:17-18
- A class with no data members is 1 byte | classes.md:53 (data.md:355-357 is stricter: finding 12)
- Bit-fields are placed as MSVC places them | classes.md:731, 881
- A bit-field wider than its type is allowed in C++, refused in a C source | classes.md:716-717 (data.md:413-422 agrees)
- `int b : 3` holding 4 reads -4 | classes.md:721-722
- An anonymous union's `c[0]` holds a `long`'s lowest byte on both processors | classes.md:657-658
- A pure virtual call stops in `R_Pure`, after `std::terminate` when built with exceptions | derived.md:520-525, 541; special.md:598 (objects.md:94-96 agrees)
- A virtual base is assigned once by the compiler's copy assignment; g++ assigns twice | derived.md:150-153, special.md:769-771, 888
- Overriding compares name and parameters only ([`CCPPFunction::Overrides`]) | derived.md:336-340 (CPPFunction.cpp:278-289 agrees)
- No named return value optimisation; `T x(T(args))` and braced temporaries are moved | special.md:796-811
- Arguments are worked out last first | special.md:160 (calling.md:144-145 says pushed last first)
- A constructor zeroes a member array of scalars it doesn't initialise; scalars are left | special.md:129-135 (CPP65IRFrontEndObjects.cpp:469, 950-954 agrees)
- A `constexpr` static data member needs no definition (as C++17); its data is COMDAT | classes.md:556-559
- Access errors' words: "The member is private", "The member is protected", "The member is in a base class that can't be reached from here", "The base class is private or protected: it can't be reached from here" | access.md:19-21 (CPPAccess.cpp:162, 164, 273 agree)
- Access declarations give "This type is not supported by the compiler yet" | access.md:236-237 (the string is at CPPDeclarators.cpp:833, 1056, 1123; which one fires is unchecked)
- A friend function is known by its name alone ([`CCPPAccess::IsFriendFunction`]) | access.md:297-300
- `__is_trivially_copyable` is true for a class with a `volatile` member | special.md:756-757, 917

E. COVERAGE

Read in full, every line: classes.md (1-916), derived.md (1-574), access.md (1-523), special.md (1-925).
Nothing unreached.  Checking was cut short as said at the top: the "(tried)" claims, finding 8 and
finding 4's example are not checked against the code.

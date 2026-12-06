//What the semantic pass (CCPPSemanticPass, the IDE's check of a file as it is written) is known to get wrong of the
//conformance cases (TestCPPConformance.cpp, TestCPPConformanceChecked): for each group, a case's name and (M) the
//pass missed what is wrong with a program that must be refused, or (F) it found something wrong with a program that
//is right.  Take a case off its list as the pass does it; Conformance/lists.py -write writes the lists as they are.
//A group with no line here is expected to have nothing on its list.
struct SConformanceChecked
{
	const char*	szGroup;
	const char*	szNotDone;
};


static const SConformanceChecked gasConformanceChecked[] =
{
	{ "Works",
		"" },
	{ "Stage1",
		"" },
	{ "Stage2",
		"" },
	{ "Stage3",
		"" },
	{ "Stage4",
		"" },
	{ "Stage5",
		"" },
	{ "Stage6",
		"" },
	{ "Stage7",
		"" },
	{ "Stage8",
		"" },
	{ "Stage9",
		"" },
	{ "Stage10",
		"" },
	{ "Exceptions",
		"" },
	{ "Clause2",
		"" },
	{ "Clause3",
		"" },
	{ "Clause4",
		"" },
	{ "Clause5",
		"" },
	{ "Clause6",
		"" },
	{ "Clause7",
		"" },
	{ "Clause8",
		"" },
	{ "Clause9",
		"" },
	{ "Clause10",
		"" },
	{ "Clause11",
		"AccessPrivateTypeInMemberDefinitions(F) AccessFriendByNameOnlyRefused(M) AccessPrivateBaseMembersRefused(M) AccessMemberPointerPrivateRefused(M) " },
	{ "Clause12",
		"" },
	{ "Clause13",
		"" },
	{ "Clause14",
		"" },
	{ "Clause16",
		"" },
	{ "Clause20",
		"MetaPolymorphicIncompleteRefused(M) MetaBaseOfIncompleteDerivedRefused(M) " },
};

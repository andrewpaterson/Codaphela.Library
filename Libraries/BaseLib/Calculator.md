## [`CCalculator`]

A calculator: builds expression trees, keeps variables and evaluates them.  It works on text such as "5 * (3 + 4) / 3"
or "x = 3 * 2", in [`CNumber`] decimals of the default precision (26 whole digits and 16 decimals).

How it is driven:

1. A [`CCalculatorSymbols`] is initialised with the operators' symbols and precedences.  The calculator is given it
   by Init and doesn't own it: many calculators can share one.
2. A [`CCalculatorParser`] initialised on the calculator parses the text.  It reads operators and operands into a flat
   list and gives the list to BuildExpression, which folds it into a tree an operator at a time, the operator with
   the lowest precedence number first.  CleanExpression then takes the parentheses nodes out of the tree.
3. The parser returns a [`CCalcExpression`], or a [`CCalcVariableDefinition`] for text that starts with a name and
   the assignment symbol.  Its caller kills and frees it, or gives it to the calculator with Add, which then owns it.
   A variable in an expression is looked up among the definitions added, each time the expression is evaluated.
4. Eval(pcExpression) evaluates one expression, and Eval() the last expression added.

An error is text appended to mcErrors.  While it is set the parser returns nothing and Eval returns not a number:
ClearError empties it before the next text.

GerberLib is its user outside the tests: each expression of an aperture macro (GerberLib's CGerberExpression) has a
calculator, parses with it, and walks the tree itself to evaluate it with the macro's variables.

What isn't done, or goes wrong, in the calculator's own code:

- Two prefix operators of the same precedence in a row don't build: "!!1", "~~3" and "- - 3" are errors (see
  BuildExpression).
- The power operator has a symbol and a precedence but nothing works it out: "2 ^^ 3" is an error.  The modulus
  operator returns its left operand, because [`CNumber::Modulus`] has no body.
- Both sides of a logical and or or are always evaluated, and the increment and decrement operators return a value
  one more or less without changing a variable.
- A variable whose definition uses itself ("x = x + 1") recurses until the stack overflows when it is evaluated.
- The not a number that Eval returns is made on a number never initialised.

[`CCalculatorParser`]'s section says what the parsing gets wrong.

### [`CCalculator::mpcSymbols`]

The operators' symbols and precedences.  Init sets it and Kill sets it to NULL; the calculator doesn't own it.
GerberLib's CGerberExpression::Parse sets it directly before it parses.

### [`CCalculator::mcVariables`]

The expressions and variable definitions given to Add, in the order they were added, which the calculator owns.  A
variable finds its definition here by name.

### [`CCalculator::mcErrors`]

The error text.  Every object the parser makes is given a pointer to it (GetErrors), though only
[`CCalcVariable::Evaluate`] sets an error through that pointer.

### [`CCalculator::mbSkipWhitespace`]

Whether the parser skips white space before each operator, number and name.  Init sets it;
[`CCalculatorParser::Init`] copies it, and BuildExpression passes it to each binary expression as whether to print
spaces round its operator.  With it false, "1 + 2" parses as "1" and stops at the space.

### [`CCalculator::Init`]

Initialises the calculator with no variables and no error.  Init(pcSymbols) skips white space and gives errors to the
user error; Init(pcSymbols, bUseUserError) skips white space; Init(pcSymbols, bSkipWhitespace, bUseUserError) sets
both.

- `pcSymbols`: the operators, which must outlive the calculator.
- `bSkipWhitespace`: whether the parser skips white space before each operator, number and name.
- `bUseUserError`: whether each error is also given to [`gcUserError`] ([`CUserError::Set`]), which logs it as a
  fatal error and breaks into the debugger on the first one.

### [`CCalculator::Kill`]

Kills the variables, which kills and frees every expression and definition added, kills the error text, and sets
mpcSymbols to NULL.  It doesn't kill the symbols.

### [`CCalculator::Eval`]

Evaluates an expression.  Eval(pcExpression) validates the symbols ([`CCalculatorSymbols::ValidateSymbols`], whose
result it ignores), calls [`CCalcExpression::Evaluate`] and cleans the answer ([`CNumber::Clean`]).  Eval() evaluates
the last expression added, not counting variable definitions.

It returns not a number, without evaluating, when an error is set, when pcExpression is NULL, or when Eval() has no
expression.  An error set while it evaluates doesn't change the answer: "1 == x" with no x returns 0 and sets the
error, so the caller checks HasError after it.

This is a bug: the not a number is made by [`CNumber::NotANumber`] on a number that was never initialised.  That sets
the flag and nothing else, so the number's digit counts and other flags are whatever was on the stack.
[`CCalcVariable::Evaluate`] returns the same for a variable with no definition, and when that variable is the whole
expression Eval cleans it: valgrind reports the uninitialised reads, and one run ended with the stack overwritten.

- Returns: the answer, or a number flagged not a number.

### [`CCalculator::BuildExpression`]

Folds a flat list of operators and operands, in the order they were read, into one expression tree.
[`CCalculatorParser::Expression`] calls it with each list it reads.

It first marks the unary plus and minus operators (ConvertToUnaryOperators) and keeps the list's text for error
messages.  Then, while the list has more than one element, it picks an operator with GetMinPrecedence:

- A unary operator takes the element after it as its operand.  A new [`CCalcUnaryExpression`] holding both goes in
  the operator's place and the operand's element is removed.
- A binary operator takes the elements before and after it.  A new [`CCalcBinaryExpression`] holding the three goes
  in the operator's place and the two operands' elements are removed.

The new node owns what it holds.  At the end the list holds one pointer, the tree, which the caller removes without
killing.  On an error the list still holds everything not folded and the nodes made so far, so killing the list
frees them all.

GetMinPrecedence picks the leftmost operator of the lowest precedence number, so binary operators of one precedence
group from the left: "8 - 3 - 2" is "((8 - 3) - 2)".  For unary operators that is the wrong end.  This is a bug: of
two prefix operators with the same precedence the left one is picked first, its operand is still an operator, and
the build fails with "Unary operator only works on expressions".  "!!1", "~~3", "- - 3" and "-!3" all fail; "!-3"
builds, because the unary minus has a lower precedence number than the not.  A comment in the code says right to
left is assumed for the time being.

The other errors:

- An operand missing beside an operator: "1 +" is "Binary operator needs right hand operand".
- Two operands with no operator between them: "1 2" and "2x" are "Confused trying to find order of precedence".
- An operator that is neither unary nor binary by [`CCalcOperator::IsUnary`] and [`CCalcOperator::IsBinary`], which
  the power operator is: "2 ^^ 3" is "Don't know what style of operator this is".

Given an empty list it sets "No elements remain in expression", reading the kept text after killing it and killing
it again; the parser never gives it one.  The "INCREASED" and "Too many elements remain" errors can't happen.

- `pcArray`: the list, changed in place.
- Returns: the tree, or NULL with the error set.

### [`CCalculator::CleanExpression`]

Takes every [`CCalcParentheses`] node out of the tree under pcExpression, pcExpression itself too if it is one, by
calling RecurseCleanExpression and then StripParentheses.  [`CCalculatorParser::Parse`] calls it on each expression
it parses.  The parentheses are only needed while the tree is built: a binary or unary expression prints parentheses
round itself, so the printed text still groups as the tree does.

- Returns: the top of the cleaned tree: pcExpression, or the expression inside its parentheses.

### [`CCalculator::RecurseCleanExpression`]

Takes the parentheses nodes out from under pcExpression.  For a parentheses, binary or unary node it strips each
child's parentheses (StripParentheses) and then cleans the child (CleanExpression).  A number or a variable has no
children and is left alone.  It doesn't remove pcExpression itself.

### [`CCalculator::StripParentheses`]

Replaces the expression that ppcExpression points to with the one inside its parentheses, for as long as it is a
[`CCalcParentheses`].  Each parentheses node is freed but not killed, since killing it would kill what is inside.

### [`CCalculator::ConvertToUnaryOperators`]

Marks the plus and minus operators that are signs.  An add or subtract operator that is first in the list, or comes
straight after another operator, has its operator changed to [`CO_UnaryAdd`] or [`CO_UnarySubtract`]
([`CCalcOperator::SetOperator`]).  The parser can't do it: the unary operators have the same symbols as add and
subtract, and [`CCalculatorParser::Operator`] matches only the operators up to [`CO_NumExplicitOperators`].

### [`CCalculator::GetMinPrecedence`]

Finds the operator to fold next: the leftmost operator in the list whose precedence number
([`CCalculatorOperator::GetPrecedence`]) is the lowest.

It looks for a precedence below the symbols' highest plus one, and the highest is worked out only once
([`CCalculatorSymbols::ValidateSymbols`]).  So an operator given a higher precedence with
[`CCalculatorSymbols::SetOperator`] after the first parse is never found: after parsing once, setting add's
precedence to 20 makes "1 + 2" fail with "Confused trying to find order of precedence".  With a highest precedence of
65535 the plus one wraps to 0 and no operator is found.

- Returns: the operator's index in the list, or [`ARRAY_ELEMENT_NOT_FOUND`] if it found none.

### [`CCalculator::SetError`]

Appends an error to the error text.  SetError(szError) appends szError ([`CCalculatorError::SetError`]).  The five
argument form is BuildExpression's: it appends szLeft, the list's text when the build started, szMiddle, the list's
text now and szRight, and kills pszFirst.

- `pszFirst`: the list's text when the build started, which this kills.
- `papcExpressions`: the list as it is now.
- Returns: the five argument form always returns false.

### [`CCalculator::Print`]

Appends text to psz.  Print(psz, papcExpressions) appends each object of a list with nothing between them,
Print(psz, pcExpression) one object, and Print(psz) everything added to the calculator, each followed by a new line
([`CCalculatorVariables::Print`]).

### [`CCalculator::HasError`]

Whether any error has been set since Init or the last ClearError.

### [`CCalculator::GetError`]

Returns the error text: every error set since Init or the last ClearError, run together with nothing between them.
A failed parse usually leaves two, as "Binary operator needs right hand operand for inital [1+] with current
[1+].Cannot evaluate expression [1 +]" and a new line.

### [`CCalculator::ClearError`]

Empties the error text, by killing it and initialising it again with the same choice about the user error.  It
doesn't clear [`gcUserError`].

### [`CCalculator::GetOperators`]

Returns the symbols' array of operators ([`CCalculatorSymbols::GetOperators`]), which
[`CCalculatorParser::Operator`] tries in order.

### [`CCalculator::GetAssignment`]

Returns the symbols' assignment operator ([`CCalculatorSymbols::GetAssignment`]), whose symbol
[`CCalculatorParser::Parse`] looks for after a name.

### [`CCalculator::GetVariables`]

Returns mcVariables.  The parser gives it to each [`CCalcVariable`] it makes, to look its definition up in.

### [`CCalculator::GetErrors`]

Returns mcErrors.  The parser and BuildExpression give it to each object they initialise.

### [`CCalculator::GetSymbols`]

Returns the operators' symbols and precedences the calculator was given.

### [`CCalculator::IsSkipWhitespace`]

Whether the parser skips white space, as Init was told.

### [`CCalculator::Add`]

Gives an expression or a variable definition to the calculator, which owns it from then on
([`CCalculatorVariables::Add`]).  Add(pcObject) adds whichever of the two pcObject is, and does nothing with NULL or
an operator, so what the parser returns can be passed straight in.

### [`CCalculator::Dump`]

Writes a list's or an object's text to the debug output ([`CChars::Dump`]).  Nothing calls it: it is for debugging.

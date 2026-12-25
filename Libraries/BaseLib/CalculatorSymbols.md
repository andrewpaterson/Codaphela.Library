## [`CCalculatorSymbols`]

A calculator's syntax: each operator's symbol and precedence.  It holds a [`CCalculatorOperator`] for every value of
[`ECalcOperator`], found by using the value as an index.  A [`CCalculator`] is given one by its Init and doesn't own
it, so many calculators can share one: GerberLib's parser has one for the expressions it parses.

It is filled in one of two ways:

- Init(false) gives the default operators, which look like C's.
- Init(true), which is also Init with no argument, leaves every operator unused, and SetOperator then sets the ones
  wanted.  GerberLib sets add, subtract, multiply as "x", divide, the two signs and "=" this way.

The defaults, by precedence number, where the lowest is folded first and so binds tightest:

- 0: the signs, unary + and -
- 1: ^^ (power)
- 2: ++ -- ! ~
- 3: / %
- 4: *
- 5: + -
- 6: << >>
- 7: < > <= >=
- 8: == !=
- 9: &
- 10: ^
- 11: |
- 12: &&
- 13: ||
- 14: =

This is not C's order: divide and modulus bind tighter than multiply, so "12 * 8 / 5" is "(12 * (8 / 5))" and
"2 * 3 % 2" is "(2 * (3 % 2))".  The power operator's symbol is read, but an expression with it doesn't build
([`CCalculator::BuildExpression`]).

[`CCalculatorParser::Operator`] tries the operators in the enum's order and takes the first whose symbol matches the
text, which is why the enum has the two character operators before the one character ones.  It matches characters
only: with "x" as multiply, an "x" straight after an operand is the operator, so "2 x3" is 2 times 3.  Where an
operand is next, a symbol that starts with a letter is read as a name ([`CCalculatorParser::IsNameNotOperator`]): "2 x
x1" is 2 times x1.

An assignment symbol needn't be set.  Without one no text is a variable's definition
([`CCalculatorParser::Assignment`]).

### [`CCalculatorSymbols::macOperators`]

The operators: element 0 for [`CO_Invalid`], never used, and then one for each value up to [`CO_Assignment`], 27 in
all.  Init adds them all, used or unused, and SetOperator initialises one.

### [`CCalculatorSymbols::mpcAssignment`]

The assignment operator, which is the element for [`CO_Assignment`].  Init sets it, and GetAssignment returns it.

### [`CCalculatorSymbols::mbValidated`]

Whether ValidateSymbols has checked the operators and worked out the highest precedence.  Init and SetOperator clear
it and ValidateSymbols sets it.

### [`CCalculatorSymbols::muiMaxPrecedence`]

The highest precedence number among the operators in use.  ValidateSymbols sets it; until the first validation it is
0, as Init leaves it.

### [`CCalculatorSymbols::Init`]

Initialises the operators, sets muiMaxPrecedence to 0 and marks the operators not validated.

- `bEmpty`: true, the default, leaves every operator unused for SetOperator to fill in; false gives the default
  symbols and precedences in the class's table.

### [`CCalculatorSymbols::Kill`]

Kills the operators, which frees their symbols.

### [`CCalculatorSymbols::ValidateSymbols`]

Checks the operators and works out the highest precedence, the first time it is called and the first time after a
SetOperator; otherwise it does nothing.  [`CCalculatorParser::Parse`] and [`CCalculator::Eval`] call it each time, and
both ignore what it returns.

The check is that each operator in use holds its own index as its operator.  SetOperator always sets that, so it can
only fail for an array changed through GetOperators.  When it fails it logs an error and leaves the highest
precedence unset.

- Returns: false if an operator's value isn't its index.

### [`CCalculatorSymbols::GetOperator`]

Returns the operator for eOp, in use or not.  [`CCalculator::GetMinPrecedence`] reads its precedence and
[`CCalcOperator::Print`] its symbol.

### [`CCalculatorSymbols::SetOperator`]

Sets an operator's symbol and precedence and marks it in use, by killing its element and initialising it again
([`CCalculatorOperator::Init`]).  It clears mbValidated, so the next parse or evaluation checks the operators again
and works out the highest precedence.

- `szSymbol`: the text to match, which is copied.
- `uiPrecedence`: lower binds tighter.
- Returns: false if eOp isn't an operator's value.

### [`CCalculatorSymbols::GetOperators`]

Returns the array of operators, which [`CCalculatorParser::Operator`] walks.

### [`CCalculatorSymbols::GetAssignment`]

Returns the assignment operator, whose symbol [`CCalculatorParser::Parse`] looks for after a name.

### [`CCalculatorSymbols::GetMaxPrecedence`]

Returns the highest precedence number among the operators in use, as ValidateSymbols last worked it out.

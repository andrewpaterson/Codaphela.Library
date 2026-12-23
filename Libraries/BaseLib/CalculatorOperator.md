## [`CCalculatorOperator`]

One operator of a calculator's syntax: its symbol and its precedence.  A [`CCalculatorSymbols`] has one for each value
of [`ECalcOperator`], in an array indexed by that value ([`CArrayCalculatorOperators`]).  An operator the syntax
doesn't have is left unused: its operator is [`CO_Invalid`] and its symbol is empty, and
[`CCalculatorParser::Operator`] passes over it.

It is not the operator in an expression: that is a [`CCalcOperator`], which holds only the [`ECalcOperator`] and
looks its symbol and precedence up here.

### [`CCalculatorOperator::mszSymbol`]

The text the parser matches for the operator, such as "+" or "<=", and that [`CCalcOperator::Print`] prints.  It is
empty for an unused operator.

### [`CCalculatorOperator::meOperator`]

Which operator this is, or [`CO_Invalid`] for an unused one.  [`CCalculatorSymbols::ValidateSymbols`] checks that it
is the element's own index in the array.

### [`CCalculatorOperator::muiPrecedence`]

When the operator is folded into the expression tree: [`CCalculator::BuildExpression`] folds the operator with the
lowest number first, so a lower number binds tighter.  An unused operator has 65535.

### [`CCalculatorOperator::Init`]

Initialises the operator.  Init(szSymbol, eOperator, uiPrecedence) copies the symbol and sets the other two; Init()
makes an unused operator, with an empty symbol, [`CO_Invalid`] and the precedence 65535.

- `uiPrecedence`: lower binds tighter.

### [`CCalculatorOperator::Kill`]

Frees the symbol and sets the operator to [`CO_Invalid`].

### [`CCalculatorOperator::GetSymbol`]

Returns the symbol's text.

### [`CCalculatorOperator::GetOperator`]

Returns which operator this is, [`CO_Invalid`] for an unused one.

### [`CCalculatorOperator::GetPrecedence`]

Returns the precedence number; lower binds tighter.

## [`CArrayCalculatorOperators`]

The operators of a calculator's syntax, one for each operator there is.  It is an array of [`CCalculatorOperator`]
([`CArrayTemplate`]) with a Kill that kills its elements and two functions that add an initialised one.
[`CCalculatorSymbols`] has one, and adds an element for [`CO_Invalid`] and then one for every other value of
[`ECalcOperator`] in the enum's order, so an operator is found by using its value as the index.  Its Init is the
array's.

### [`CArrayCalculatorOperators::Kill`]

Kills each operator, which frees its symbol, and then frees the array.

### [`CArrayCalculatorOperators::Add`]

Adds an operator at the end of the array.  Add(szSymbol, eOperator, uiPrecedence) initialises it with those; Add()
makes it an unused one ([`CCalculatorOperator::Init`]).  Neither checks that the operator's value is the index it
lands on: the caller adds them in the enum's order.

- Returns: Add(szSymbol, eOperator, uiPrecedence) returns the new operator.

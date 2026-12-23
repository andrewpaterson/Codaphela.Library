## [`CCalcExpression`]

A node of a calculator's expression tree, which evaluates to a number.  The classes derived from it are the kinds of
node:

- [`CCalcConstExpression`], a number;
- [`CCalcVariable`], a variable's name;
- [`CCalcUnaryExpression`], an operator and one operand;
- [`CCalcBinaryExpression`], an operator and two operands;
- [`CCalcParentheses`], an expression in parentheses, which [`CCalculator::CleanExpression`] takes out of a tree once
  it is built.

[`CCalculatorParser::Parse`] returns a tree's top node, and [`CCalculator::Eval`] evaluates it by calling Evaluate.
The five Is functions here say which kind a node is, one for each derived class, which overrides its own to return
true; code that walks a tree (CleanExpression, GerberLib's own evaluation) asks them and casts.

### [`CCalcExpression::Evaluate`]

Works out the node's value, evaluating the nodes under it.  It evaluates afresh at every call: nothing is cached, so
a variable's definition added or changed between calls is seen.

- Returns: the value, which may be flagged not a number or division by zero ([`CNumber::IsNAN`],
  [`CNumber::IsDivisionByZero`]).

### [`CCalcExpression::IsExpression`]

Returns true: every node of a tree is an expression.

### [`CCalcExpression::IsOperator`]

Returns false.

### [`CCalcExpression::IsVariableDefinition`]

Returns false.

### [`CCalcExpression::IsParentheses`]

Whether the node is a [`CCalcParentheses`]: false here.

### [`CCalcExpression::IsBinaryExpression`]

Whether the node is a [`CCalcBinaryExpression`]: false here.

### [`CCalcExpression::IsUnaryExpression`]

Whether the node is a [`CCalcUnaryExpression`]: false here.

### [`CCalcExpression::IsConstExpression`]

Whether the node is a [`CCalcConstExpression`]: false here.  Nothing in BaseLib asks it; GerberLib does, to read a
parameter that is a plain number.

### [`CCalcExpression::IsVariable`]

Whether the node is a [`CCalcVariable`]: false here.  Nothing in BaseLib asks it; GerberLib does, to look a macro's
variable up itself.

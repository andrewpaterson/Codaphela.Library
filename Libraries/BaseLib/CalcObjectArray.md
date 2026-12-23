## [`CCalcObjectArray`]

An array of pointers to calculator objects, which killing it kills and frees.  It is a [`CArrayTemplatePtr`] of
[`CCalcObject`] whose Kill treats the objects as its own, which the array it derives from doesn't.  It has two
users:

- [`CCalculatorParser::Expression`] reads operators and operands into one, in the order of the text, and
  [`CCalculator::BuildExpression`] folds it into a tree.  If the parse fails, killing the array frees everything read.
- [`CCalculatorVariables`] keeps what a calculator has been given in one.

To keep the objects, take them out before Kill: when a parse succeeds the parser calls RemoveAll first, so the tree
it returns isn't killed.

### [`CCalcObjectArray::Kill`]

Kills and frees every object the array points to ([`SafeKill`]) and then frees the array.

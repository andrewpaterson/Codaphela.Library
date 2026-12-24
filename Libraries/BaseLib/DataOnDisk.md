## [`SDataOnDisk`]

Says how a struct of plain data, T, is written in a file that every build reads.  Its two constants are read where the
struct is saved: StandardLib's [`U_Data`] gives them to the field it declares.  FileSize is the bytes of one in the file
on every build, and NumSizes is how many sizes it is made of, or 0 if it isn't made of sizes.

For a type nothing has been said of, both are 0.  Such a struct hasn't been checked, and could be another size or laid
out differently in another build, so StandardLib refuses to save it.  Two macros say it of a type, each put after the
type's declaration in the same header, so that whoever sees the type sees it too:

- [`DATA_OF_FIXED_WIDTH`] is for a struct whose members all have a fixed width ([`int32`], [`float32`], [`uint8`]) and
  whose padding, if it has any, is a named member that is set.  Its bytes in memory are written as they are.  The
  number of bytes given is checked when it compiles, so a build where the struct is another size doesn't compile.
- [`DATA_OF_SIZES`] is for a struct of nothing but [`size`]s, such as [`SSizeVec2`].  Each is 8 bytes in the file.  The
  number of sizes given is checked when it compiles.

The size alone is checked, not the members: a `#!text long` or a pointer that is the right size in the build at hand is
found only by a build where it isn't.

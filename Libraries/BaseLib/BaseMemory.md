## [`CBaseMemory`]

The empty base class of the general memory and the data memory.  [`CGeneralMemory`] and [`CDataMemory`] derive from
it, and it declares nothing: no fields and no functions, virtual or otherwise.  So the two memories share no
interface through it, though their members have the same names, and nothing in BaseLib takes or holds a
CBaseMemory.

# Where the names of the functions come from

The executable contains no list of its functions. `names.csv` says for each of the 4,677 functions where the name in this source comes from:

| `source` | Functions | Meaning |
|---|---|---|
| `Android` | 3,908 | The Android version of Liberty City Stories still has the names of its functions with class and parameters, and one of them has this class and name. For 3,420 of them a comparison of the code of both versions also gives this function. `by name only`: no such proof, because the function is too short, or the versions differ too much |
| `Android, other class` | 10 | The same, but there the function belongs to another class (`note`) |
| `reVC` | 106 | From re3/reVC |
| `library` | 27 | STLport, from its public source |
| `compiler` | 36 | Made or named by the compiler |
| `ours` | 552 | Named by us after what the function does. The original name is not known |
| `none` | 38 | No name yet, only the address |

`address` is that in the American version (SLUS-21423), `function` the name as GCC 2.95 writes it. `class` says the same for the name of the class; constructors and destructors are named after it. "other parameters there" marks where the parameters are not those of the Android version. Names of variables and members are not listed.

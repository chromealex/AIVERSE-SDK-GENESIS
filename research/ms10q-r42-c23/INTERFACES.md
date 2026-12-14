C12 verify(primitives,owners,record) returns True on exact replay of
the classifier dict, raises ValueError on tampering. C7 adds owners to
diagnose records after verification. Use tangent per 7c3a6032. C23
records all 109 edges before any generation, compares against R4.1
using the same plans in a separate Python process. No input identifiers
in shared reports. C17 use assemble.py then PYTHONPATH=$BUILD_ROOT/r42:$BUILD_ROOT/r42/tests.
The sibling r41 directory is the exact control. Both use the same parent
modules, trial.cases and Q1 validators. No live branch read in replay.

// The dialect is still empty — it has no types and no operations yet — so
// there is no IR we can write that uses it. What we *can* check is that the
// dialect exists and tutorial-opt knows about it.
//
// --show-dialects prints every registered dialect and exits. It ignores the
// input file, which is why %s is not passed here.
//
// RUN: tutorial-opt --show-dialects | FileCheck %s

// CHECK:      Available Dialects:
// CHECK-SAME: poly10x

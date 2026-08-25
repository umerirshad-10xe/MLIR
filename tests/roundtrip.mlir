// A smoke test: no passes yet, we only check that tutorial-opt can read MLIR
// and print it back out unchanged.
//
// RUN: tutorial-opt %s > %t
// RUN: FileCheck %s < %t

// CHECK-LABEL: func.func @add_two_numbers
func.func @add_two_numbers(%a: i32, %b: i32) -> i32 {
  // CHECK: arith.addi
  %sum = arith.addi %a, %b : i32
  return %sum : i32
}

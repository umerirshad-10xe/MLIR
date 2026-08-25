// RUN: tutorial-opt %s --mul-to-add > %t
// RUN: FileCheck %s < %t

// 8 is a power of two, so PowerOfTwoExpand halves it three times:
//   x*8 -> (x*4)+(x*4) -> ... -> ((x+x)+(x+x))+((x+x)+(x+x))
// shared subexpressions leave just three additions.

// CHECK-LABEL: func.func @power_of_two(
// CHECK-SAME:    %[[ARG:.*]]: i32
// CHECK-SAME:  ) -> i32 {
// CHECK-NOT:     arith.muli
// CHECK:         %[[SUM_0:.*]] = arith.addi %[[ARG]], %[[ARG]]
// CHECK:         %[[SUM_1:.*]] = arith.addi %[[SUM_0]], %[[SUM_0]]
// CHECK:         %[[SUM_2:.*]] = arith.addi %[[SUM_1]], %[[SUM_1]]
// CHECK:         return %[[SUM_2]] : i32
func.func @power_of_two(%arg: i32) -> i32 {
  %0 = arith.constant 8 : i32
  %1 = arith.muli %arg, %0 : i32
  func.return %1 : i32
}

// 9 is not a power of two, so PeelFromMul peels one copy off first:
//   x*9 -> (x*8)+x
// and PowerOfTwoExpand takes over on the x*8.

// CHECK-LABEL: func.func @power_of_two_plus_one(
// CHECK-SAME:    %[[ARG:.*]]: i32
// CHECK-SAME:  ) -> i32 {
// CHECK-NOT:     arith.muli
// CHECK:         %[[SUM_0:.*]] = arith.addi %[[ARG]], %[[ARG]]
// CHECK:         %[[SUM_1:.*]] = arith.addi %[[SUM_0]], %[[SUM_0]]
// CHECK:         %[[SUM_2:.*]] = arith.addi %[[SUM_1]], %[[SUM_1]]
// CHECK:         %[[SUM_3:.*]] = arith.addi %[[SUM_2]], %[[ARG]]
// CHECK:         return %[[SUM_3]] : i32
func.func @power_of_two_plus_one(%arg: i32) -> i32 {
  %0 = arith.constant 9 : i32
  %1 = arith.muli %arg, %0 : i32
  func.return %1 : i32
}

// Neither operand is a constant, so neither rule applies and the
// multiplication is left exactly as it was.

// CHECK-LABEL: func.func @two_variables(
// CHECK:         arith.muli
func.func @two_variables(%a: i32, %b: i32) -> i32 {
  %0 = arith.muli %a, %b : i32
  func.return %0 : i32
}

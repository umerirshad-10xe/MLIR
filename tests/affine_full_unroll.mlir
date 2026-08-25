// RUN: tutorial-opt %s --affine-full-unroll > %t
// RUN: FileCheck %s < %t

// A loop that adds up four numbers from a buffer. After unrolling there should
// be no loop left, just four loads and four additions.

// CHECK-LABEL: func.func @test_single_nested_loop
func.func @test_single_nested_loop(%buffer: memref<4xi32>) -> (i32) {
  %sum_0 = arith.constant 0 : i32
  // CHECK-NOT: affine.for
  %sum = affine.for %i = 0 to 4 iter_args(%sum_iter = %sum_0) -> i32 {
    %t = affine.load %buffer[%i] : memref<4xi32>
    %sum_next = arith.addi %sum_iter, %t : i32
    affine.yield %sum_next : i32
  }
  return %sum : i32
}

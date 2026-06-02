/*
 * Copyright: 2026 Keith Packard <keithp@keithp.com>
 *
 * SPDX-License-Identifier: Default-1
 */

__attribute__((__optimize__("-fno-tree-loop-distribute-patterns"))) static int
foo(int x)
{
    return x + 1;
}
volatile int aa = 42;
int
main(void)
{
    return foo(aa);
}

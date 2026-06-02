/*
 * Copyright: 2026 Keith Packard <keithp@keithp.com>
 *
 * SPDX-License-Identifier: Default-1
 */

struct test {
    int part : 24;
} __attribute__((packed));
static unsigned int
foo(const struct test *p)
{
    return p->part;
}
int
main()
{
    struct test x = { 12 };
    return foo(&x);
}

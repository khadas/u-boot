/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_vsnprintf.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdarg.h>
#include <stddef.h>
#include <ctype.h>
#include "aml_strnlen.h"
#include "uint64_divmod.h"

#if CONFIG_LIBC_AML_FLOAT_PRINT
#define HAS_FLOAT 1
#else
#define HAS_FLOAT 0
#endif

#define ZEROPAD (1 << 0) /* Pad with zero */
#define SIGN (1 << 1) /* Unsigned/signed long */
#define PLUS (1 << 2) /* Show plus */
#define SPACE (1 << 3) /* Spacer */
#define LEFT (1 << 4) /* Left justified */
#define HEX_PREP (1 << 5) /* 0x */
#define UPPERCASE (1 << 6) /* 'ABCDEF' */

#define OUTCHAR(str, end, ch)	\
	do {		\
		if ((str) < (end))		\
			*(str) = (ch);		\
		(str)++;		\
	} while (0)


static char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
static char *upper_digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static int skip_atoi(const char **s)
{
	int i = 0;

	while (isdigit((int)(**s)))
		i = i * 10 + *((*s)++) - '0';

	return i;
}

#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
static int divide(unsigned long long *n, int base)
#else
static int divide(unsigned long *n, int base)
#endif
{
	int res;

	/* optimized for processor which does not support divide instructions. */
#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
	res = uint64_divmod(n, base);
#else
	res = (int)((*n) % base);
	*n = (long)((*n) / base);
#endif

	return res;
}

static char *number(char *str, char *end,
#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
	unsigned long long num,
#else
	unsigned long num,
#endif
	int base, int qualifier, int width, int precision, int type)
{
	int i;
	char *dig = digits;
	char c, sign;
#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
	char tmp[64];
#else
	char tmp[32];
#endif

	if (type & UPPERCASE)
		dig = upper_digits;
	if (type & LEFT)
		type &= ~ZEROPAD;
	if (base < 2 || base > 36)
		return NULL;

	c = (type & ZEROPAD) ? '0' : ' ';
	sign = 0;

	if (type & SIGN) {
		switch (qualifier) {
		case 'L':
		case 'l':
			if ((long)num < 0) {
				sign = '-';
				num = (unsigned long)-num;
			}
			break;
#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
		case 'j':
			if ((long long)num < 0) {
				sign = '-';
				num = (unsigned long long)-num;
			}
			break;
#endif
		case 0:
		default:
			if ((int)num < 0) {
				sign = '-';
				num = (unsigned int)-num;
			}
			break;
		}

		if (sign == '-') {
			width--;
		} else if (type & PLUS) {
			sign = '+';
			width--;
		} else if (type & SPACE) {
			sign = ' ';
			width--;
		}
	}

	if (type & HEX_PREP) {
		if (base == 16)
			width -= 2;
		else if (base == 8)
			width--;
	}

	i = 0;

	if (num == 0)
		tmp[i++] = '0';
	else {
		while (num != 0)
			tmp[i++] = dig[divide(&num, base)];
	}

	if (i > precision)
		precision = i;
	width -= precision;

	if (!(type & (ZEROPAD | LEFT)))
		while (width-- > 0)
			OUTCHAR(str, end, ' ');

	if (sign)
		OUTCHAR(str, end, sign);

	if (type & HEX_PREP) {
		if (base == 8)
			OUTCHAR(str, end, '0');
		else if (base == 16) {
			OUTCHAR(str, end, '0');
			OUTCHAR(str, end, digits[33]);
		}
	}

	if (!(type & LEFT))
		while (width-- > 0)
			OUTCHAR(str, end, c);

	while (i < precision--)
		OUTCHAR(str, end, '0');

	while (i-- > 0)
		OUTCHAR(str, end, tmp[i]);

	while (width-- > 0)
		OUTCHAR(str, end, ' ');

	return str;
}

static char *eaddr(char *str, char *end, unsigned char *addr, int width, int type)
{
	char tmp[24];
	char *dig = digits;
	int i, len;

	if (type & UPPERCASE)
		dig = upper_digits;
	len = 0;
	for (i = 0; i < 6; i++) {
		if (i != 0)
			tmp[len++] = ':';
		tmp[len++] = dig[addr[i] >> 4];
		tmp[len++] = dig[addr[i] & 0x0F];
	}

	if (!(type & LEFT))
		while (len < width--)
			OUTCHAR(str, end, ' ');
	for (i = 0; i < len; ++i)
		OUTCHAR(str, end, tmp[i]);
	while (len < width--)
		OUTCHAR(str, end, ' ');

	return str;
}

static char *iaddr(char *str, char *end, unsigned char *addr, int width, int type)
{
	char tmp[24];
	int i, n, len;

	len = 0;
	for (i = 0; i < 4; i++) {
		if (i != 0)
			tmp[len++] = '.';
		n = addr[i];

		if (n == 0)
			tmp[len++] = digits[0];
		else {
			if (n >= 100) {
				tmp[len++] = digits[n / 100];
				n = n % 100;
				tmp[len++] = digits[n / 10];
				n = n % 10;
			} else if (n >= 10) {
				tmp[len++] = digits[n / 10];
				n = n % 10;
			}

			tmp[len++] = digits[n];
		}
	}

	if (!(type & LEFT))
		while (len < width--)
			OUTCHAR(str, end, ' ');
	for (i = 0; i < len; ++i)
		OUTCHAR(str, end, tmp[i]);
	while (len < width--)
		OUTCHAR(str, end, ' ');

	return str;
}

char *ecvtbuf(double arg, int ndigits, int *decpt, int *sign, char *buf);
char *fcvtbuf(double arg, int ndigits, int *decpt, int *sign, char *buf);

#if HAS_FLOAT
static void ee_bufcpy(char *pd, char *ps, int count)
{
	char *pe = ps + count;

	while (ps != pe)
		*pd++ = *ps++;
}

static void decimal_point(char *buffer)
{
	while (*buffer) {
		if (*buffer == '.')
			return;
		if (*buffer == 'e' || *buffer == 'E')
			break;
		buffer++;
	}

	if (*buffer) {
		int n = strnlen(buffer, 256);

		while (n > 0) {
			buffer[n + 1] = buffer[n];
			n--;
		}

		*buffer = '.';
	} else {
		*buffer++ = '.';
		*buffer = '\0';
	}
}

static void cropzeros(char *buffer)
{
	char *stop;

	while (*buffer && *buffer != '.')
		buffer++;
	if (*buffer++) {
		while (*buffer && *buffer != 'e' && *buffer != 'E')
			buffer++;
		stop = buffer--;
		while (*buffer == '0')
			buffer--;
		if (*buffer == '.')
			buffer--;
		while (buffer != stop)
			*++buffer = 0;
	}
}

static void parse_float(double value, char *buffer, char fmt, int precision)
{
	int decpt, sign, exp, pos;
	char *dig = NULL;
	char cvtbuf[80];
	int capexp = 0;
	int magnitude;

	if (fmt == 'G' || fmt == 'E') {
		capexp = 1;
		fmt += 'a' - 'A';
	}

	if (fmt == 'g') {
		dig = ecvtbuf(value, precision, &decpt, &sign, cvtbuf);
		magnitude = decpt - 1;
		if (magnitude < -4 || magnitude > precision - 1) {
			fmt = 'e';
			precision -= 1;
		} else {
			fmt = 'f';
			precision -= decpt;
		}
	}

	if (fmt == 'e') {
		dig = ecvtbuf(value, precision + 1, &decpt, &sign, cvtbuf);

		if (sign)
			*buffer++ = '-';
		*buffer++ = *dig;
		if (precision > 0)
			*buffer++ = '.';
		ee_bufcpy(buffer, dig + 1, precision);
		buffer += precision;
		*buffer++ = capexp ? 'E' : 'e';

		if (decpt == 0) {
			if (value == 0.0)
				exp = 0;
			else
				exp = -1;
		} else
			exp = decpt - 1;

		if (exp < 0) {
			*buffer++ = '-';
			exp = -exp;
		} else
			*buffer++ = '+';

		buffer[2] = (exp % 10) + '0';
		exp = exp / 10;
		buffer[1] = (exp % 10) + '0';
		exp = exp / 10;
		buffer[0] = (exp % 10) + '0';
		buffer += 3;
	} else if (fmt == 'f') {
		dig = fcvtbuf(value, precision, &decpt, &sign, cvtbuf);
		if (sign)
			*buffer++ = '-';
		if (*dig) {
			if (decpt <= 0) {
				*buffer++ = '0';
				*buffer++ = '.';
				for (pos = 0; pos < -decpt; pos++)
					*buffer++ = '0';
				while (*dig)
					*buffer++ = *dig++;
			} else {
				pos = 0;
				while (*dig) {
					if (pos++ == decpt)
						*buffer++ = '.';
					*buffer++ = *dig++;
				}
			}
		} else {
			*buffer++ = '0';
			if (precision > 0) {
				*buffer++ = '.';
				for (pos = 0; pos < precision; pos++)
					*buffer++ = '0';
			}
		}
	}

	*buffer = '\0';
}

static char *flt(char *str, char *end, double num, int width, int precision, char fmt, int flags)
{
	char tmp[80];
	char c, sign;
	int n, i;

	// Left align means no zero padding
	if (flags & LEFT)
		flags &= ~ZEROPAD;

	// Determine padding and sign char
	c = (flags & ZEROPAD) ? '0' : ' ';
	sign = 0;
	if (flags & SIGN) {
		if (num < 0.0) {
			sign = '-';
			num = -num;
			width--;
		} else if (flags & PLUS) {
			sign = '+';
			width--;
		} else if (flags & SPACE) {
			sign = ' ';
			width--;
		}
	}

	// Compute the precision value
	if (precision < 0)
		precision = 6; // Default precision: 6

	// Convert floating point number to text
	parse_float(num, tmp, fmt, precision);

	if ((flags & HEX_PREP) && precision == 0)
		decimal_point(tmp);
	if (fmt == 'g' && !(flags & HEX_PREP))
		cropzeros(tmp);

	n = strnlen(tmp, sizeof(tmp));

	// Output number with alignment and padding
	width -= n;
	if (!(flags & (ZEROPAD | LEFT)))
		while (width-- > 0)
			OUTCHAR(str, end, ' ');
	if (sign)
		OUTCHAR(str, end, sign);
	if (!(flags & LEFT))
		while (width-- > 0)
			OUTCHAR(str, end, c);
	for (i = 0; i < n; i++)
		OUTCHAR(str, end, tmp[i]);
	while (width-- > 0)
		OUTCHAR(str, end, ' ');

	return str;
}
#endif

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args)
{
	int i, sl, base;
	int ret = -1;
#ifdef CONFIG_LIBC_AML_LONG_LONG_PRINT
	unsigned long long num;
#else
	unsigned long num;
#endif
	char *s;
	char *end;
	char *str;
	char ch;

	int flags; // Flags to number()

	int field_width; // Width of output field
	int precision; // Min. # of digits for integers; max number of chars for from string
	int qualifier; // 'h', 'l', or 'L' for integer fields

	str = buf;
	end = buf + (size - 1);

	for (; *fmt; fmt++) {
		if (*fmt != '%') {
			OUTCHAR(str, end, *fmt);
			continue;
		}

		// Process flags
		flags = 0;
repeat:
		fmt++; // This also skips first '%'
		switch (*fmt) {
		case '-':
			flags |= LEFT;
			goto repeat;
		case '+':
			flags |= PLUS;
			goto repeat;
		case ' ':
			flags |= SPACE;
			goto repeat;
		case '#':
			flags |= HEX_PREP;
			goto repeat;
		case '0':
			flags |= ZEROPAD;
			goto repeat;
		}

		// Get field width
		field_width = -1;
		if (isdigit((int)(*fmt)))
			field_width = skip_atoi(&fmt);
		else if (*fmt == '*') {
			fmt++;
			field_width = va_arg(args, int);
			if (field_width < 0) {
				field_width = -field_width;
				flags |= LEFT;
			}
		}

		// Get the precision
		precision = -1;
		if (*fmt == '.') {
			++fmt;
			if (isdigit((int)(*fmt)))
				precision = skip_atoi(&fmt);
			else if (*fmt == '*') {
				++fmt;
				precision = va_arg(args, int);
			}
			if (precision < 0)
				precision = 0;
		}

		// Get the conversion qualifier
		qualifier = -1;
		if (*fmt == 'l' || *fmt == 'L') {
			qualifier = *fmt;
			fmt++;
		}
#if CONFIG_LIBC_AML_LONG_LONG_PRINT
		if (((*(fmt-1) == 'l') && (*fmt == 'l'))
			|| ((*(fmt - 1) == 'L') && (*fmt == 'L'))) {
			qualifier = 'j';
			fmt++;
		}
#endif

		// Default base
		base = 10;

		switch (*fmt) {
		case 'c':
			if (!(flags & LEFT))
				while (--field_width > 0)
					OUTCHAR(str, end, ' ');
			ch = (unsigned char)va_arg(args, int);
			OUTCHAR(str, end, ch);
			while (--field_width > 0)
				OUTCHAR(str, end, ' ');
			continue;

		case 's':
			s = va_arg(args, char *);
			if (!s)
				s = "<NULL>";
			sl = strnlen(s, size);
			if (!(flags & LEFT))
				while (sl < field_width--)
					OUTCHAR(str, end, ' ');
			for (i = 0; i < sl; ++i)
				OUTCHAR(str, end, *s++);
			while (sl < field_width--)
				OUTCHAR(str, end, ' ');
			continue;

		case 'p':
			if (field_width == -1) {
				field_width = 2 * sizeof(void *);
				flags |= ZEROPAD;
			}

			/*
			 * number() returns NULL only when base is outside [2, 36].
			 * At this call site, base is restricted to 8, 10, or 16 by the
			 * conversion switch above, so the NULL return path is unreachable.
			 */
			/* coverity[returned_null] */
			str = number(str, end,
				(unsigned long)va_arg(args, void *), 16, qualifier, field_width,
				precision, flags);
			continue;

		case 'A':
			flags |= UPPERCASE;
		case 'a':
			if (qualifier == 'l')
				str = eaddr(str, end,
					va_arg(args, unsigned char *), field_width, flags);
			else
				str = iaddr(str, end,
					va_arg(args, unsigned char *), field_width, flags);
			continue;

		// Integer number formats - set up the flags and "break"
		case 'o':
			base = 8;
			break;

		case 'X':
			flags |= UPPERCASE;
		case 'x':
			base = 16;
			break;

		case 'd':
		case 'i':
			flags |= SIGN;

		case 'u':
			break;

#if HAS_FLOAT
		case 'f':
			str = flt(str, end, va_arg(args, double), field_width, precision, *fmt,
				flags | SIGN);
			continue;

#endif

		default:
			if (*fmt != '%')
				OUTCHAR(str, end, '%');
			if (*fmt)
				OUTCHAR(str, end, *fmt);
			else
				--fmt;
			continue;
		}

		if (qualifier == 'l')
			if (flags & SIGN)
				num = va_arg(args, signed long);
			else
				num = va_arg(args, unsigned long);
#if CONFIG_LIBC_AML_LONG_LONG_PRINT
		else if (qualifier == 'j')
			if (flags & SIGN)
				num = va_arg(args, signed long long);
			else
				num = va_arg(args, unsigned long long);
#endif
		else if (flags & SIGN)
			num = va_arg(args, int);
		else
			num = va_arg(args, unsigned int);

		str = number(str, end, num, base, qualifier, field_width, precision, flags);
	}

	if (str < end) {
		*str = '\0';
		if (str == buf)
			ret = -1;
		else
			ret = (int)(str - buf);
	} else {
		*end = '\0';
		ret = size;
	}
	return ret;
}

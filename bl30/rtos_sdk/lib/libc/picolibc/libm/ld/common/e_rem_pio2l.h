/*
 * Copyright: 1993 Sun Microsystems, Inc.
 * 2008 Steven G. Kargl, David Schultz, Bruce D. Evans.
 *
 * SPDX-License-Identifier: Other-27
 */

#if LDBL_MANT_DIG == 64
#include "../ld80/e_rem_pio2l.h"
#elif LDBL_MANT_DIG == 113
#include "../ld128/e_rem_pio2l.h"
#else
#error "Unsupported long double format"
#endif

/*
 * Copyright (C) 2019-2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#ifndef LEXBOR_DTOA_H
#define LEXBOR_DTOA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lexbor/core/base.h"


/* The most digits of the shortest decimal of a double. */
#define LEXBOR_DTOA_DIGITS_MAX 17

/*
 * The longest string of lexbor_dtoa(): "-0.0000012345678901234567";
 * "-1.2345678901234567e-308" is one shorter.
 */
#define LEXBOR_DTOA_LENGTH_MAX 25


/*
 * Number::toString(value) with the radix 10, without a zero byte:
 * "NaN", "0" for 0 and -0, "Infinity", "-Infinity", else the digits of
 * lexbor_dtoa_shortest() with a sign, a point and an exponent as the
 * specification puts them.
 *
 * https://tc39.es/ecma262/#sec-numeric-types-number-tostring
 *
 * @param[in] The number.
 * @param[out] Buffer; LEXBOR_DTOA_LENGTH_MAX bytes always take the string.
 * @param[in] Size of the buffer: a longer string is cut to its first len
 * bytes.
 *
 * @return the number of bytes written, at most len.
 */
LXB_API size_t
lexbor_dtoa(double value, lxb_char_t *begin, size_t len);

/*
 * The shortest decimal of a positive finite double: the fewest digits
 * d1 d2 ... dk that read back as the double (rounded to the nearest, half
 * way to the even one); of those the nearest to the double, and of two as
 * near the even one, as note 2 of Number::toString recommends.  The double
 * is about 0.d1d2...dk * 10^n: k, n and the digits of s of the
 * specification.  No trailing zero, k is 1 to LEXBOR_DTOA_DIGITS_MAX.
 *
 * https://tc39.es/ecma262/#sec-numeric-types-number-tostring
 *
 * @param[in] The number.
 * @param[out] At least LEXBOR_DTOA_DIGITS_MAX bytes; ASCII digits, no zero
 * byte.
 * @param[out] n.
 *
 * @return k, the number of the digits; 0, with nothing written, if the
 * number is not positive or not finite.
 */
LXB_API size_t
lexbor_dtoa_shortest(double value, lxb_char_t *digits, int *exp);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LEXBOR_DTOA_H */

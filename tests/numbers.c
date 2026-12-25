/*
 * Host checks for the integer number primitives: luai_numpow (constant
 * folding and OP_POW), luaA_strtol (lexer numerals and tonumber),
 * luaA_strtofixed (numerals with a point) and lua_number2str (tostring).
 *
 *   cc -I src -o numbers tests/numbers.c && ./numbers
 */

#define lobject_c
#include "luaconf.h"
#include "llibc.c"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void pow_case(long a, long b, long expected) {
  long got = luai_numpowimpl(a, b);
  if (got != expected) {
    printf("FAIL %ld^%ld = %ld, expected %ld\n", a, b, got, expected);
    failures++;
  }
}

static void strtol_case(const char *s, int base, long expected, int consumed) {
  char *end = (char *)0x1; /* anything but s, so an unset endptr shows */
  long got = luaA_strtol(s, &end, base);
  if ((got != expected) || (end != s + consumed)) {
    printf("FAIL strtol(\"%s\", %d) = %ld, end +%ld, expected %ld, end +%d\n",
           s, base, got, (long)(end - s), expected, consumed);
    failures++;
  }
}

static void tofixed_case(const char *s, int expected) {
  int got = -1;
  if (!luaA_strtofixed(s, &got)) got = -1;
  if (got != expected) {
    printf("FAIL strtofixed(\"%s\") = %d, expected %d\n", s, got, expected);
    failures++;
  }
}

/* against exact arithmetic: every fraction of up to 5 digits */
static void tofixed_all(void) {
  long scale = 1, i;
  int digits;
  for (digits = 1; digits <= 5; digits++) {
    scale *= 10;
    for (i = 0; i < scale; i++) {
      char s[32];
      sprintf(s, "7.%0*ld", digits, i);
      tofixed_case(s, (int)(7 * 4096 + (i * 8192 + scale) / (2 * scale)));
    }
  }
}

static void number2str_case(long n) {
  char got[64], want[64];
  long len = lua_number2str(got, n);
  sprintf(want, "%ld", n);
  if (strcmp(got, want) != 0 || len != (long)strlen(want)) {
    printf("lua_number2str(%ld) = \"%s\", %ld\n", n, got, len);
    failures++;
  }
}

int main(void) {
  pow_case(2, 10, 1024);
  pow_case(3, 0, 1);
  pow_case(0, 0, 1);
  pow_case(-3, 3, -27);
  pow_case(10, 9, 1000000000);
  pow_case(2, -1, 0);
  pow_case(1, -5, 1);
  pow_case(-1, -3, -1);
  pow_case(-1, -4, 1);
  pow_case(0, -1, 0);

  strtol_case("10", 10, 10, 2);
  strtol_case("010", 10, 10, 3);
  strtol_case("00", 10, 0, 2);
  strtol_case("0", 10, 0, 1);
  strtol_case("0.5", 10, 0, 1);
  strtol_case("-010", 10, -10, 4);
  strtol_case("  42 ", 10, 42, 4);
  strtol_case("", 10, 0, 0);
  strtol_case("   ", 10, 0, 0);
  strtol_case("-", 10, 0, 0);
  strtol_case("abc", 10, 0, 0);
  strtol_case("0x1F", 16, 31, 4);
  strtol_case("-0x10", 16, -16, 5);
  strtol_case("0x", 16, 0, 1);
  strtol_case("0x1F", 10, 0, 1);
  strtol_case("017", 0, 15, 3);
  strtol_case("0x1f", 0, 31, 4);
  strtol_case("17", 0, 17, 2);
  strtol_case("z", 36, 35, 1);
  strtol_case("1", 1, 0, 0);

  tofixed_all();
  tofixed_case("1.1", 4506);
  tofixed_case("1.0", 4096);
  tofixed_case("1.", 4096);
  tofixed_case(".5", 2048);
  tofixed_case("0.0", 0);
  tofixed_case("007.25", 29696);
  tofixed_case("0.0001220703125", 1); /* half a bit */
  tofixed_case("0.00012207031249999999999", 0);
  tofixed_case("0.99987792968749999999999", 4095);
  tofixed_case("0.9998779296875", 4096);
  tofixed_case("524287.999", 2147483644);
  tofixed_case("524287.9998", 2147483647);
  tofixed_case("524287.9999", -1); /* rounds to 524288 */
  tofixed_case("524288.0", -1);
  tofixed_case("99999999999999999999.0", -1);
  tofixed_case("", -1);
  tofixed_case(".", -1);
  tofixed_case("1", -1);
  tofixed_case("1.2.3", -1);
  tofixed_case("1..2", -1);
  tofixed_case("1.5e3", -1);
  tofixed_case("0x1.8", -1);
  tofixed_case("-1.5", -1);

  number2str_case(0);
  number2str_case(7);
  number2str_case(-10);
  number2str_case(LONG_MAX);
  number2str_case(LONG_MIN);

  if (failures) {
    printf("%d failure(s)\n", failures);
    return 1;
  }
  printf("numbers: all checks passed\n");
  return 0;
}

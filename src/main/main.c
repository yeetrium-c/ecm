#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#include "elliptic_curve.h"
#include "mr.h"

void usage(FILE* stream, char* pname)
{
  fprintf(stream, "[USAGE] %s N\n Where N is the number to be factored\n", pname);

  return;
}

void print_factors(uint64_t n);

int main(int argc, char** argv)
{
  char* pname = *argv;
  // shift out program name;
  --argc; ++argv;
  if (argc < 1)
  {
    usage(stderr, pname);
    return 1;
  }

  srand(time(NULL));

  uint64_t n = atoll(*argv);

  print_factors(n);

  return 0;
}

point random_finite_point(uint64_t n);
elliptic_curve random_curve(point P, uint64_t n);
uint64_t find_one_factor_ecm(uint64_t n);

point random_finite_point(uint64_t n)
{
  return (point){rand() % n, rand() % n, .is_finite = true};
}

elliptic_curve random_curve(point P, uint64_t n)
{
  elliptic_curve E;
  uint64_t delta;
  do {
    E = (elliptic_curve){.a = 1 + rand() % (n - 1), .n = n};
    uint64_t x_cb = mulmod(mulmod(P.x, P.x, E.n), P.x, E.n);
    E.b = submod(mulmod(P.y, P.y, E.n), addmod(x_cb, mulmod(E.a, P.x, E.n), E.n), E.n);
    // \Delta = 4a^3 - 27b^2
    delta = submod(mulmod(4, mulmod(E.a, mulmod(E.a, E.a, n), n), n), mulmod(27, mulmod(E.b, E.b, n), n), n);
  } while (delta == 0);

  return E;
}

uint64_t find_one_factor_ecm(uint64_t n)
{
  uint64_t d = 0;
  uint64_t B = 1ULL<<11;

  point P = random_finite_point(n);
  for (elliptic_curve E = random_curve(P, n);
      !d;
      P = random_finite_point(n), E = random_curve(P, n))
  {
    for (uint64_t r = 2; r <= B && !d; ++r)
      P = mul_point(&d, E, P, r);
  }

  return d;
}

void print_factors(uint64_t n)
{
  for (;n % 2 == 0; n /= 2)
    printf("d = 2\n");

  for (;n % 3 == 0; n /= 3)
    printf("d = 3\n");

  if (n == 1)
    return;

  while (!is_prime(n))
  {
    uint64_t d = find_one_factor_ecm(n);
    printf("d = %lu\n", d);
    n /= d;
  }

  printf("d = %lu\n", n);

  return;
}

#include <gmp.h>

#include "elliptic_curve.h"

uint64_t addmod(uint64_t a, uint64_t b, uint64_t n)
{
  a %= n;
  b %= n;

  if (a >= n - b)
    return a - (n - b);

  return a + b;
}

/*
 * a - b = a + (n - b) (mod n)
 */
uint64_t submod(uint64_t a, uint64_t b, uint64_t n)
{
  a %= n;
  b %= n;

  b = n - b;

  if (a >= n - b)
    return a - (n - b);

  return a + b;
}

uint64_t mulmod(uint64_t a, uint64_t b, uint64_t n)
{
  uint64_t ret = 0;

  a %= n;
  b %= n;

  for (; b > 0; b >>= 1)
  {
    if (b & 0x1)
    {
      // ret = (ret + a) % n
      if (ret >= n - a)
        ret -= n - a;
      else
        ret += a;
    }

    // a = (2 * a) % n
    if (a >= n - a)
      a -= n - a;
    else
      a += a;
  }

  return ret;
}

/*
 * returns a ^ n
 * if a ^ n == 1 then set *inv to a^-1 in (Z/nZ)^*
 * else inv is 0
 */
uint64_t gcd_and_modinv(uint64_t* inv, uint64_t a, uint64_t n)
{
  mpz_t d_, inv_, a_, n_, v_;
  mpz_init_set_ui(a_, a);
  mpz_init_set_ui(n_, n);
  mpz_inits(d_, inv_, v_, (mpz_ptr) NULL);

  // we allways have 0 <= d < n < UINT64_MAX ie d fits in uint64_t
  mpz_gcdext(d_, inv_, v_, a_, n_);
  uint64_t d = mpz_get_ui(d_);

  *inv = 0;
  if (d != 1)
    return d;

  mpz_fdiv_r_ui(inv_, inv_, n);
  // now 0 <= inv_ < n < UINT64_MAX fits in uint64_t
  *inv = mpz_get_ui(inv_);

  mpz_clears(d_, inv_, v_, a_, n_, (mpz_ptr)NULL);
  return d;
}

/*
 * if d == 0, then the addition was successful and returns P + Q
 * if d > 0 then d is a non trivial divisor of n and the returned point is undefined
 */
point add_point(uint64_t* d, elliptic_curve E, point P, point Q)
{
  if (!P.is_finite)
    return Q;
  if (!Q.is_finite)
    return P;

  P.x %= E.n;
  P.y %= E.n;
  Q.x %= E.n;
  Q.y %= E.n;

  // both points are now for sure finite

  if (P.x == Q.x && P.y == Q.y && P.y == 0)
    return (point){.is_finite = false};

  uint64_t dx = submod(Q.x, P.x, E.n);
  uint64_t dy = submod(Q.x, P.x, E.n);

  point R = {0, 0, true};
  uint64_t inv;
  *d = gcd_and_modinv(&inv, dx, E.n);

  if (*d != 1 && *d != E.n)
    return R;

  uint64_t lambda;

  // line through P and Q
  if (*d == 1)
  {
    *d = 0;
    lambda = mulmod(dy, inv, E.n);
  }

  // tangent to E
  if (*d == E.n)
  {
    *d = gcd_and_modinv(&inv, addmod(P.y, Q.y, E.n), E.n);

    if (*d == E.n)
    {
      *d = 0;
      return (point){.is_finite = false};
    }
    if (*d != 1)
      return R;

    *d = 0;
    lambda = mulmod( addmod( mulmod( 3, mulmod(P.x, P.x, E.n), E.n), E.a, E.n),
                              inv, E.n);
  }

  R.x = submod( mulmod(lambda, lambda, E.n), addmod(P.x, Q.x, E.n), E.n);
  R.y = submod(mulmod(lambda, submod(P.x, R.x, E.n), E.n), P.y, E.n);

  return R;
}

/*
 * if d == 0, then the additions were successful and returns kP
 * if d > 0 then d is a non trivial divisor of n and the returned point is undefined
 */
point mul_point(uint64_t* d, elliptic_curve E, point P, uint64_t k)
{
  point R = IDENTITY;

  for (; k > 0 && *d == 0; k >>= 1)
  {
    if (k & 0x1)
    {
      R = add_point(d, E, R, P);
      if (*d > 0)
        return R;
    }

    P = add_point(d, E, P, P);
  }

  return R;
}


#ifndef __ELLIPTIC_CURVE__
#define __ELLIPTIC_CURVE__

#include <stdbool.h>
#include <inttypes.h>

/* for a curve
 * y^2 = x^3 + ax + b
 * over the ring Z/nZ
 */
typedef struct
{
  uint64_t a, b;
  uint64_t n;
} elliptic_curve;

typedef struct
{
  uint64_t x, y;
  bool is_finite;
} point;

#define IDENTITY ((point){.is_finite = false})

uint64_t addmod(uint64_t a, uint64_t b, uint64_t n);
uint64_t submod(uint64_t a, uint64_t b, uint64_t n);
uint64_t mulmod(uint64_t a, uint64_t b, uint64_t n);

point mul_point(uint64_t* d, elliptic_curve E, point P, uint64_t k);

#endif // __ELLIPTIC_CURVE__

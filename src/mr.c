#include <stdint.h>

/*
 * Source:
 *   https://rosettacode.org/wiki/Miller-Rabin_primality_test#C
 */

uint64_t mul_mod(uint64_t a, uint64_t b, const uint64_t mod) {
	uint64_t res = 0, c; // return (a * b) % mod, avoiding overflow errors while doing modular multiplication.
	for (b %= mod; a; a & 1 ? b >= mod - res ? res -= mod : 0, res += b : 0, a >>= 1, (c = b) >= mod - b ? c -= mod : 0, b += c);
	return res % mod;
}

uint64_t pow_mod(uint64_t n, uint64_t exp, const uint64_t mod) {
	uint64_t res = 1; // return (n ^ exp) % mod
	for (n %= mod; exp; exp & 1 ? res = mul_mod(res, n, mod) : 0, n = mul_mod(n, n, mod), exp >>= 1);
	return res;
}

int is_prime(uint64_t N) {
	// Perform a Miller-Rabin test, it should be a deterministic version.
	const uint64_t n_primes = 9, primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23};
	for (uint64_t i = 0; i < n_primes; ++i)
		if (N % primes[i] == 0) return N == primes[i];
	if (N < primes[n_primes - 1]) return 0;
	int res = 1, s = 0;
	uint64_t t;
	for (t = N - 1; ~t & 1; t >>= 1, ++s);
	for (uint64_t i = 0; i < n_primes && res; ++i) {
		uint64_t B = pow_mod(primes[i], t, N);
		if (B != 1) {
			for (int b = s; b-- && (res = B + 1 != N);)
				B = mul_mod(B, B, N);
			res = !res;
		}
	}
	return res;
}

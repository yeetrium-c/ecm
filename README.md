# ECM

Simple C implementation of [Lenkstra's Elliptic Curve Method (ECM)](https://en.wikipedia.org/wiki/Lenstra_elliptic-curve_factorization) for factoring numbers.

## Quick start

Only the first time: bootstrap the [nob](https://github.com/tsoding/nob.h) build system:
```shell
gcc nob.c -o nob
```

Every other time just run:
```shell
./nob [OPTIONS]
```

Where OPTIONS are from:
- -debug: build with `-db` suffix and using debug compile options (`-ggdb`)

All build can be found in the `bin` directory

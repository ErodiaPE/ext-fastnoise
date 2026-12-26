PHP_ARG_ENABLE(fastnoise, whether to enable fastnoise support,
[  --enable-fastnoise          Enable fastnoise support])

if test "$PHP_FASTNOISE" != "no"; then
  PHP_REQUIRE_CXX()
  PHP_SUBST(FASTNOISE_SHARED_LIBADD)
  AC_DEFINE(HAVE_FASTNOISE, 1, [Have fastnoise support])
  PHP_NEW_EXTENSION(fastnoise, fastnoise.cpp, $ext_shared,, -std=c++17 -fno-strict-aliasing -ffp-contract=off -fno-fast-math, yes)
fi

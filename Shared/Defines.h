#pragma once

#ifdef _MSC_VER
#define NOINLINE __declspec(noinline)
#define FORCEINLINE __forceinline
#define NOALIAS __declspec(noalias)
#else
#define NOINLINE __attribute__((noinline))
#define FORCEINLINE __attribute__((always_inline))
#endif

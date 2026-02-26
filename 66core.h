/*
 * 66core.h
 * Deeply personal utility header.
 *
 * This file is part of 66.
 *
 * Author: Jaime Castro Enrique
 */

#pragma once
#ifndef _66LIB_H
#define _66LIB_H
#ifndef __GNUC__
#error "Not a GNUC compiler"
#endif

#include <assert.h>
#include <immintrin.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <syscall.h>
#include <unistd.h>

#define STR(x)	#x
#define XSTR(x) STR (x)

#ifndef _Pragma
#define _66_PRAGMA(x)
#else
#define _66_PRAGMA(x) _Pragma (x)
#endif

void _66_deferred_free (void *ptr);

#ifdef __clang__
#define _66_IGNORE_RESULT(stm) ((void)(stm))
#else
#define _66_IGNORE_RESULT(stm)                                                \
  ({                                                                          \
	_66_PRAGMA ("GCC diagnostic push");                                       \
	_66_PRAGMA ("GCC diagnostic ignored \"-Wunused-result\"");                \
	stm;                                                                      \
	_66_PRAGMA ("GCC diagnostic pop");                                        \
  })
#endif

#define _66_SC_WRITE(fd, buf, size)	   syscall (SYS_write, fd, buf, size)
#define _66_SC_OPEN(fpath, open_flags) syscall (SYS_open, fpath, open_flags, 0)
#define _66_SC_READ(fd, buf, bufsize)  syscall (SYS_read, fd, buf, bufsize)
#define _66_SC_CLOSE(fd)			   syscall (SYS_close, fd)
#define _66_SC_ACCESS(fpath, mode)	   syscall (SYS_access, fpath, mode)

#define _66_DEFER					   __attribute__ ((cleanup (_66_deferred_free)))
#define _66_TYPES_CMP(x, y)			   __builtin_types_compatible_p (x, y)
#define _66_FDEFER(fn)				   __attribute__ ((cleanup (fn)))
#define _66_WARN_UNUSED				   __attribute__ ((warn_unused_result))
#define _66_DESTRUCTOR(fn)			   __attribute__ ((destructor))
#define _66_PUREF					   __attribute__ ((pure))
#define _66_CONSTF					   __attribute__ ((const))
#define _66_HOTF					   __attribute__ ((hot))
#define _66_ALLOC_PRAGMA			   __attribute__ ((malloc))
#define _66_REALLOC_PRAGMA			   __attribute__ ((malloc (free, 1)))
#define _66_VTARGET(x)				   __attribute__ ((__target__ (x)))
#define _66_PACKED					   __attribute__ ((packed))
#define _66_NONNULL(...)			   __attribute__ ((nonnull (__VA_ARGS__)))
#define _66_ALIGN(x)				   __attribute__ ((__aligned__ (x)))
#define _66_ASSUME_ALIGNED(x, y)	   __builtin_assume_aligned (x, y)
#define _66_VECTOR_EXT(n)			   __attribute__ ((ext_vector_type (n)))
#define _66_MAY_ALIAS				   __attribute__ ((__may_alias__))
#define _66_COLDF					   __attribute__ ((cold))
#define _66_NORET					   __attribute__ ((noreturn))
#define _66_NONNULL_RET				   __attribute__ ((returns_nonnull))
#define _66_UNUSED					   __attribute__ ((__unused__))
#define _66_ALWAYS_INLINE			   __attribute__ ((__always_inline__))
#define _66_IS_CONSTANT(expr)		   __builtin_constant_p (expr)
#define _66_WRITEMSG(msg)                                                     \
  _66_IGNORE_RESULT (_66_SC_WRITE (STDERR_FILENO, msg "\n", sizeof (msg)))

#define _66_EXIT_ERR _exit (EXIT_FAILURE)

/* Vector instruction set detection. Selects the best SIMD target supported. */
#ifndef _66_VECTOR
#if defined(__ARM_FEATURE_SVE)
#define _66_VECTOR		_66_SVE
#define _66_TARGET_ATTR _66_VTARGET ("sve")
#elif defined(__AVX512VNNI__) && defined(__AVX512VPOPCNTDQ__)                 \
	&& defined(__AVX512VBMI2__) && defined(__AVX512BW__)                      \
	&& defined(__AVX512VL__)
#define _66_VECTOR _66_AVX512_SAPPHIRERAPIDS
#define _66_TARGET_ATTR                                                       \
  _66_VTARGET ("avx512vnni,avx512vpopcntdq,avx512vbmi2,avx512bw,avx512vl")
#elif defined(__AVX512VBMI2__)
#define _66_VECTOR		_66_AVX512VBMI2
#define _66_TARGET_ATTR _66_VTARGET ("avx512vbmi2")
#elif defined(__AVX512VNNI__)
#define _66_VECTOR		_66_AVX512VNNI
#define _66_TARGET_ATTR _66_VTARGET ("avx512vnni")
#elif defined(__AVX512VPOPCNTDQ__)
#define _66_VECTOR		_66_AVX512VPOPCNTDQ
#define _66_TARGET_ATTR _66_VTARGET ("avx512vpopcntdq")
#elif defined(__AVX512VBMI__)
#define _66_VECTOR		_66_AVX512VBMI
#define _66_TARGET_ATTR _66_VTARGET ("avx512vbmi")
#elif defined(__AVX512IFMA__)
#define _66_VECTOR		_66_AVX512IFMA
#define _66_TARGET_ATTR _66_VTARGET ("avx512ifma")
#elif defined(__AVX512BW__)
#define _66_VECTOR		_66_AVX512BW
#define _66_TARGET_ATTR _66_VTARGET ("avx512bw")
#elif defined(__AVX512DQ__)
#define _66_VECTOR		_66_AVX512DQ
#define _66_TARGET_ATTR _66_VTARGET ("avx512dq")
#elif defined(__AVX512CD__)
#define _66_VECTOR		_66_AVX512CD
#define _66_TARGET_ATTR _66_VTARGET ("avx512cd")
#elif defined(__AVX512VL__)
#define _66_VECTOR		_66_AVX512VL
#define _66_TARGET_ATTR _66_VTARGET ("avx512vl")
#elif defined(__AVX512VP2INTERSECT__)
#define _66_VECTOR		_66_AVX512VP2INTERSECT
#define _66_TARGET_ATTR _66_VTARGET ("avx512vp2intersect")
#elif defined(__EVEX512__)
#define _66_VECTOR		_66_EVEX512
#define _66_TARGET_ATTR _66_VTARGET ("evex512")
#elif defined(__AVX512F__)
#define _66_VECTOR		_66_AVX512F
#define _66_TARGET_ATTR _66_VTARGET ("avx512f")
#elif defined(__AVX2__)
#define _66_VECTOR		_66_AVX2
#define _66_TARGET_ATTR _66_VTARGET ("avx2")
#elif defined(__SSE2__)
#define _66_VECTOR		_66_SSE2
#define _66_TARGET_ATTR _66_VTARGET ("sse2")
#else
#define _66_VECTOR		native
#define _66_TARGET_ATTR /* nothing */
#endif
#endif

#if defined(__GNUC__) && !defined(__clang__)
#define _66_OPT(x)		 __attribute__ ((optimize (x)))
#define _66_SIMDF		 __attribute__ ((simd)) _66_TARGET_ATTR
#define _66_NOOPTLOOP	 _66_PRAGMA ("GCC novector")
#define _66_IVDEP		 _66_PRAGMA ("GCC ivdep")
#define _66_ACCESS(x, y) __attribute__ ((access (x, y)))
#define _66_UNROLL(n)	 _66_IVDEP _Pragma (XSTR (GCC unroll (n)))
#define _66_UNROLL_FULL	 _66_IVDEP
#define _66_COUNTED_BY(n)
#elif defined(__GNUC__) && defined(__clang__)
#define _66_COUNTED_BY(n) __attribute__ ((counted_by (n)))
#define _66_ACCESS(x, y)
#define _66_OPT(x)
#define _66_SIMDF _66_TARGET_ATTR
#define _66_NOOPTLOOP                                                         \
  _66_PRAGMA ("clang loop unroll(disable) vectorize(disable)")
#define _66_UNROLL_ENABLE	 _66_PRAGMA ("clang loop unroll(enable)")
#define _66_VECTORIZE_ENABLE _66_PRAGMA ("clang loop vectorize(enable)")
#define _66_IVDEP			 _66_UNROLL_ENABLE _66_VECTORIZE_ENABLE
#define _66_UNROLL(n)                                                         \
  _66_VECTORIZE_ENABLE _66_PRAGMA (XSTR (clang loop unroll_count (n)))
#define _66_UNROLL_FULL                                                       \
  _66_VECTORIZE_ENABLE _66_PRAGMA ("clang loop unroll (full)")
#endif

#ifdef __has_builtin
#define _66_HAS_BUILTIN(x) __has_builtin (x)
#else
#define _66_HAS_BUILTIN(x) 0
#endif

#if _66_HAS_BUILTIN(__builtin_prefetch)
#define _66_PREFETCH(addr, rw, locality)                                      \
  __builtin_prefetch (addr, rw, locality)
#else
#define _66_PREFETCH(addr, rw, locality)                                      \
  ((void)(addr), (void)(rw), (void)(locality))
#endif

/* Branch prediction macros for likely and unlikely paths. */
/* Improve CPU prediction in performance critical code. */

#define _66_LIKELY(x)			__builtin_expect (x, 1)
#define _66_UNLIKELY(x)			__builtin_expect (x, 0)
#define _66_COMPILER_GUARD(var) __asm__ ("" : "+r"(var))

#if _66_HAS_BUILTIN(__builtin_assume)
#define _66_ASSUME(x) __builtin_assume (x)
#elif defined(__GNUC__)
#define _66_ASSUME(x) __attribute__ ((assume (x)))
#else
#define _66_ASSUME(x)
#endif

#define _66_PANIC_NASSUME(expr, msg)                                          \
  (expr) ? (expr) : ({                                                        \
	_66_WRITEMSG (XSTR (expr) " " msg);                                       \
	_66_EXIT_ERR;                                                             \
  })

#ifdef __clang__
#define _66_PANIC(expr, msg)                                                  \
  (expr) ? _66_ASSUME (expr) : ({                                             \
	_66_WRITEMSG (XSTR (expr) " " msg);                                       \
	_66_EXIT_ERR;                                                             \
  })
#else
#define _66_PANIC(expr, msg)                                                  \
  if (!(expr))                                                                \
	{                                                                         \
	  _66_WRITEMSG (XSTR (expr) " " msg);                                     \
	  _66_EXIT_ERR;                                                           \
	};                                                                        \
  _66_ASSUME (expr);
#endif

#define _66_LOCATION_STR                                                      \
  __FILE__                                                                    \
  ":" XSTR (__LINE__)

#define _66_ASSERT(expr)			 assert ((expr))
#define _66_STATIC_ASSERT(expr, msg) static_assert ((expr), (msg))

#if defined(NDEBUG) || defined(_66LIB_UNSAFE)
#undef _66_ASSERT
#define _66_ASSERT(x) _66_ASSUME (x)
#endif

/* Restrict keyword fallback for ascii compilers. */

#if !defined(__STDC_VERSION__)
#define _66_RESTRICT __restrict__
#define _66_INLINE	 __inline__
#else
#define _66_RESTRICT restrict
#define _66_INLINE	 inline
#endif

/* Forced inlining of static inline functions to remove call overhead. */

#define _66_INLINE_PRAGMA static _66_INLINE _66_ALWAYS_INLINE _66_UNUSED

/* Numeric helper presets: */
/* _66_NHELPERC  constant returning numeric helpers. */
/* _66_NHELPERP  pure helpers without side effects. */

#define _66_NHELPERC                                                          \
  _66_OPT (3)                                                                 \
  _66_SIMDF                                                                   \
  _66_CONSTF                                                                  \
  _66_TARGET_ATTR                                                             \
  _66_INLINE_PRAGMA
#define _66_NHELPERP                                                          \
  _66_OPT (3)                                                                 \
  _66_SIMDF                                                                   \
  _66_PUREF                                                                   \
  _66_TARGET_ATTR                                                             \
  _66_INLINE_PRAGMA

/* Safe pointer casting for C and C++. Prevents aliasing violations. */

#ifdef __cplusplus
#define _66_PTR_CAST(type, expr) static_cast<type> (expr)
#else
#define _66_PTR_CAST(type, expr) ((type)(expr))
#endif

/* Explicit fallthrough marker for switch statements. */

#define _66_FALLTHROUGH __attribute__ ((fallthrough))

/* Aliasing safe, byte aligned integer typedefs for direct memory operations.
 */

typedef uint8_t _66_MAY_ALIAS	_66_u8;
typedef uint16_t _66_MAY_ALIAS	_66_u16;
typedef uint32_t _66_MAY_ALIAS	_66_u32;
typedef uint64_t _66_MAY_ALIAS	_66_u64;
typedef uintptr_t _66_MAY_ALIAS _66_uptr;

/* Result type for standardized success and failure codes. */

typedef enum _66_RESULT_s
{
  _66_OK_ = 1,
  _66_KO_ = 0
} _66_RESULT;

_66_OPT (3)
_66_NONNULL (1)
_66_INLINE void
_66_deferred_free (void *ptr)
{
  void **pptr = _66_PTR_CAST (void **, ptr);
  if (!*pptr)
	return;
  free (*pptr);
}

/* Raw memory pointer aliases with explicit aliasing control. */

typedef const _66_u8 *const _66_RESTRICT _66_RAWMEMR;
typedef _66_u8 *_66_RESTRICT			 _66_RAWMEMW;
typedef const void *const _66_RESTRICT	 _66_RAWPTRR;
typedef void *_66_RESTRICT				 _66_RAWPTRW;

/* Byte extension macros to replicate small integers into 64 bit words. */

#define _66_mem8to64(x)                                                       \
  (_66_u64) x << 56 | (_66_u64)x << 48 | (_66_u64)x << 32 | (_66_u64)x << 16  \
	  | (_66_u64)x << 8 | (_66_u64)x

#define _66_mem16to64(x) (_66_u64) x << 48 | (_66_u64)x << 16 | (_66_u64)x

#define _66_mem32to64(x) (_66_u64) x << 32 | (_66_u64)x

#ifdef __has_attribute
#define _66_HAS_ATTRIBUTE(x) __has_attribute (x)
#else
#define _66_HAS_ATTRIBUTE(x) 0
#endif
#if _66_HAS_BUILTIN(__builtin_bswap64)
#define _66_swap64 __builtin_bswap64
#else
#define _66_swap64(x)                                                         \
  (((x << 56) & 0xff00000000000000ULL) | ((x << 40) & 0x00ff000000000000ULL)  \
   | ((x << 24) & 0x0000ff0000000000ULL) | ((x << 8) & 0x000000ff00000000ULL) \
   | ((x >> 8) & 0x00000000ff000000ULL) | ((x >> 24) & 0x0000000000ff0000ULL) \
   | ((x >> 40) & 0x000000000000ff00ULL)                                      \
   | ((x >> 56) & 0x00000000000000ffULL))
#endif

#if _66_HAS_BUILTIN(__builtin_bswap32)
#define _66_swap32 __builtin_bswap32
#else
#define _66_swap32(x)                                                         \
  (((x << 24) & 0xff000000) | ((x << 8) & 0x00ff0000)                         \
   | ((x >> 8) & 0x0000ff00) | ((x >> 24) & 0x000000ff))
#endif

#if _66_HAS_BUILTIN(__builtin_bswap16)
#define _66_swap16 __builtin_bswap16
#else
#define _66_swap16(x) ((x << 8) & 0xff00) | ((x >> 8) & 0x00ff)
#endif

/* XOR shift helper for fast reversible bit scrambling. */

#define _66_xorshift64(x, y) ((x) ^ ((x) >> (y)))

/* Rotate left implementation. Uses builtins when available, otherwise
 * shifts.*/

#if _66_HAS_BUILTIN(__builtin_rotateleft64)
#define _66_rotl64 __builtin_rotateleft64
#elif _66_HAS_BUILTIN(__builtin_stdc_rotate_left)
#define _66_rotl64 __builtin_stdc_rotate_left
#else
#define _66_rotl64(x, r) (((x) << (r)) | ((x) >> (64 - (r))))
#endif

/* Count trailing zeros fallback using binary search on bit ranges. */

#if _66_HAS_BUILTIN(__builtin_ctzll)
#define _66_ctz(x) __builtin_ctzll (x)
#else
#define _66_ctz(x)                                                            \
  ({                                                                          \
	_66_u64 r, t;                                                             \
	_66_u64 x2 = x;                                                           \
	r = t = 0;                                                                \
	t	  = ((x2 & 0x00000000FFFFFFFFULL) == 0) << 5;                         \
	x2 >>= t;                                                                 \
	r = t;                                                                    \
	t = ((x2 & 0x000000000000FFFFULL) == 0) << 4;                             \
	x2 >>= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0x00000000000000FFULL) == 0) << 3;                             \
	x2 >>= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0x000000000000000FULL) == 0) << 2;                             \
	x2 >>= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0x0000000000000003ULL) == 0) << 1;                             \
	x2 >>= t;                                                                 \
	x2 &= 3;                                                                  \
	r += t;                                                                   \
	r + ((2 - (x2 >> 1)) & -((x2 & 1) == 0));                                 \
  })
#endif

/* Count leading zeros fallback scanning from most significant bit downward. */

#if _66_HAS_BUILTIN(__builtin_clzll)
#define _66_ltz(x) __builtin_clzll (x)
#else
#define _66_ltz(x)                                                            \
  ({                                                                          \
	_66_u64 r, t;                                                             \
	_66_u64 x2 = (x);                                                         \
	r = t = 0;                                                                \
	t	  = ((x2 & 0xFFFFFFFF00000000ULL) == 0) << 5;                         \
	x2 <<= t;                                                                 \
	r = t;                                                                    \
	t = ((x2 & 0xFFFF000000000000ULL) == 0) << 4;                             \
	x2 <<= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0xFF00000000000000ULL) == 0) << 3;                             \
	x2 <<= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0xF000000000000000ULL) == 0) << 2;                             \
	x2 <<= t;                                                                 \
	r += t;                                                                   \
	t = ((x2 & 0xC000000000000000ULL) == 0) << 1;                             \
	x2 <<= t;                                                                 \
	x2 >>= 62;                                                                \
	r += t;                                                                   \
	r + ((2 - (x2 >> 1)) & -((x2 & 1) == 0));                                 \
  })
#endif

typedef struct _66_u128_d64_s
{
  _66_u64 hi;
  _66_u64 lo;
} _66_ALIGN (8) _66_u128_d64;

/* 64 bit multiplication producing a 128 bit result split into hi and lo
 * parts.*/

_66_NHELPERC _66_u128_d64
_66_mul64to128 (_66_u64 rhs, _66_u64 lhs)
{
  __uint128_t const x = (__uint128_t)rhs * (__uint128_t)lhs;
  return ((_66_u128_d64){ .hi = (_66_u64)(x), .lo = (_66_u64)(x >> 64) });
}

_66_NHELPERC _66_u64
_66_mul128_fold64 (_66_u64 rhs, _66_u64 lhs)
{
  _66_u128_d64 x = _66_mul64to128 (rhs, lhs);
  return (x.hi ^ x.lo);
}

/* Unaligned memory load helpers for safe reads on unaligned addresses. */

typedef uint8_t _66_nal_u8 _66_MAY_ALIAS   _66_ALIGN (1);
typedef uint16_t _66_nal_u16 _66_MAY_ALIAS _66_ALIGN (1);
typedef uint32_t _66_nal_u32 _66_MAY_ALIAS _66_ALIGN (1);
typedef uint64_t _66_nal_u64 _66_MAY_ALIAS _66_ALIGN (1);

#define _66_loadutoff(p, t, off) (((const t *const _66_RESTRICT) (p))[off])
#define _66_loadut(p, t)		 (*((const t *const _66_RESTRICT) (p)))
#define _66_loadu64(p)			 (*((const _66_nal_u64 *const _66_RESTRICT) (p)))
#define _66_loadu32(p)			 (*((const _66_nal_u32 *const _66_RESTRICT) (p)))
#define _66_loadu16(p)			 (*((const _66_nal_u16 *const _66_RESTRICT) (p)))

/* Aligned memory load helpers for properly aligned access. 4 alignment
 * minimum, 8 for wordsize */

#define _66_loadt(p, t) (*((const t *const _66_RESTRICT) (p)))
#define _66_load64(p)	(*((const _66_u64 *const _66_RESTRICT) (p)))
#define _66_load32(p)	(*((const _66_u32 *const _66_RESTRICT) (p)))
#define _66_load16(p)	(*((const _66_u16 *const _66_RESTRICT) (p)))

/* Endianness aware read helpers that apply byte swapping when required. */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define _66_BE2NATIVE(x, size)		  _66_swap##size (x)
#define _66_LE2NATIVE(x, size)		  (x)
#define _66_readtyped(p, t)			  _66_loadut (p, t)
#define _66_readtypedoffst(p, t, off) _66_loadutoff (p, t, off)
#define _66_readtypedLE(p, t)		  _66_loadut (p, t)
#define _66_readtypedLEa(p, t)		  _66_loadt (p, t)
#define _66_readtypedBE(p, t)		  _66_swap64 (_66_loadut (p, t))
#define _66_readtypedBEa(p, t)		  _66_swap64 (_66_loadt (p, t))
#define _66_readLE64(p)				  _66_loadu64 (p)
#define _66_readBE64(p)				  _66_swap64 (_66_loadu64 (p))
#define _66_readLE64a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 8);                                                  \
  _66_load64 (p)
#define _66_readBE64a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 8);                                                  \
  _66_swap64 (_66_load64 (p))
#define _66_readLE32(p) _66_loadu32 (p)
#define _66_readBE32(p) _66_swap32 (_66_loadu32 (p))
#define _66_readLE32a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_load32 (p)
#define _66_readBE32a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_swap32 (_66_load32 (p))
#define _66_readLE16(p) _66_loadu16 (p)
#define _66_readBE16(p) _66_swap16 (_66_loadu16 (p))
#define _66_readLE16a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_load16 (p)
#define _66_readBE16a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_swap16 (_66_load16 (p))
#else
#define _66_BE2NATIVE(x, size)		  (x)
#define _66_LE2NATIVE(x, size)		  _66_swap##size (x)
#define _66_readtyped(p, t)			  _66_loadut (p, t)
#define _66_readtypedoffst(p, t, off) _66_loadutoff (p, t, off)
#define _66_readtypedBE(p, t)		  _66_loadut (p, t)
#define _66_readtypedBEa(p, t)		  _66_loadt (p, t)
#define _66_readtypedLE(p, t)		  _66_swap64 (loadut (p, t))
#define _66_readtypedLEa(p, t)		  _66_swap64 (loadt (p, t))
#define _66_readLE64(p)				  _66_swap64 (_66_loadu64 (p))
#define _66_readBE64(p)				  _66_loadu64 (p)
#define _66_readLE64a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 8);                                                  \
  _66_swap64 (_66_load64 (p))
#define _66_readBE64a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 8);                                                  \
  _66_load64 (p)
#define _66_readLE32(p) _66_swap32 (_66_loadu32 (p))
#define _66_readBE32(p) _66_loadu32 (p)
#define _66_readLE32a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_swap32 (_66_load32 (p))
#define _66_readBE32a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_load32 (p)
#define _66_readLE16(p) _66_swap16 (_66_loadu16 (p))
#define _66_readBE16(p) _66_loadu16 (p)
#define _66_readLE16a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_swap16 (_66_load16 (p))
#define _66_readBE16a(p)                                                      \
  _66_ASSUME_ALIGNED (p, 4);                                                  \
  _66_load16 (p)
#endif

/* Byte mask constants used for detecting zero bytes in 64 bit words. */

#define _66_HASZ_ONES 0x0101010101010101ULL
#define _66_HASZ_HIGH 0x8080808080808080ULL

/* Checks for zero bytes within a 64 bit word. Returns nonzero if found. */

#define _66_HASZ64(w) ((w) - _66_HASZ_ONES & ~(w) & _66_HASZ_HIGH)
/* lowers to tzcntq so no 0 check */
#define _66_CTZB(w) _66_ctz (w) >> 3

/* Finds first occurrence of a specific byte in a 64 bit word. */

#define _66_L4B64(w, b)                                                       \
  ({                                                                          \
	_66_u64 _diff = _66_HASZ64 ((w) ^ _66_mem8to64 (b));                      \
	_66_CTZB (_diff);                                                         \
  })

#define _66_MUL_OVERFLOWS(x, y, p) __builtin_umull_overflow ((x), (y), (p))

/*
 * IEEE floating point bitfield extraction helpers.
 * Allow reinterpretation between float or double and integer
 * representation.
 */

typedef union _66_f2u_u
{
  float	  f;
  _66_u32 u;
} _66_f2u_t;

typedef union _66_f2d_u
{
  double  d;
  _66_u64 u;
} _66_f2d_t;

/* Clears sign bit of integer or float representations. */
/* Equivalent to absolute value for IEEE encoded types. */

#define _66_KSB(x) ((x) &= ~((typeof (x))1 << ((sizeof (x) * CHAR_BIT) - 1)))

/* Standard MAX macro. */

#define _66_MAX(x, y) ((x) ^ (((x) ^ (y)) & -((x) < (y))))

#define __66_MEMSET_TYPE_INLINE(dst, src, n)                                  \
  _66_UNROLL_FULL for (size_t i = 0; i < (n);                                 \
					   ++i) ((typeof (*(dst)) *_66_RESTRICT const) (dst))[i]  \
	  = src;

#define __66_MEMSET_TYPE(dst, src, n)                                         \
  _66_IVDEP for (size_t i = 0; i < (n);                                       \
				 ++i) ((typeof (*(dst)) *_66_RESTRICT const) (dst))[i]        \
	  = src;

#define __66_MEMCPY(dst, src, n)                                              \
  _66_IVDEP for (size_t i = 0; i < (n); ++i) (dst)[i]                         \
	  = _66_readtypedoffst ((src), typeof (*(src)), i);

#define __66_MEMCPY_TYPE_INLINE(dst, src, n)                                  \
  _66_UNROLL_FULL for (size_t i = 0; i < (n); ++i) (dst)[i]                   \
	  = _66_readtypedoffst ((src), typeof (*(src)), i);

/* Assumes that dst is a type * and src is also a type * */
#define _66_COPY_INLINE(dst, src, n)                                          \
  ({                                                                          \
	_66_PANIC (                                                               \
		_66_LIKELY (_66_TYPES_CMP (typeof (*(dst)), typeof (*(src)))),        \
		"_66Error: src and dest are not compatible: " _66_LOCATION_STR);      \
	_66_PREFETCH ((void *)((dst) + (n)), 1, 2);                               \
	_66_PREFETCH ((void *)((src) + (n)), 0, 2);                               \
	__66_MEMCPY_TYPE_INLINE (dst, src, n);                                    \
  })

#define _66def_jmptable_st(name, ...)                                         \
  static _66_RAWPTRR name[] = { __VA_ARGS__ }
#define _66def_jmptable(name, ...) _66_RAWPTRR name[] = { __VA_ARGS__ }
#define _66ldlbl(x)				   &&x
#define _66lbl(x)				   x##:

typedef struct _66map_s
{
  size_t		   size;
  _66_RAWMEMW addr _66_COUNTED_BY (size);
} _66map_t;

#define _66_MAP_GENERAL(_size)                                                \
  ((_66map_t){ .addr = mmap (NULL, ((size_t)(_size)), PROT_READ | PROT_WRITE, \
							 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0),             \
			   .size = (size_t)(_size) });

#define _66_MAP_GENERALW(_size)                                               \
  ((_66map_t){ .addr = mmap (NULL, ((size_t)(_size)), PROT_READ | PROT_WRITE, \
							 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0),             \
			   .size = (size_t)(_size) });

#define __66_MAP_FILE_INTERNAL(_fd, _size)                                    \
  ((_66map_t){                                                                \
	  .addr = mmap (NULL, ((size_t)(_size)), PROT_READ, MAP_PRIVATE, _fd, 0), \
	  .size = (size_t)(_size) })

#define _66_MUNMAP(map) munmap ((map).addr, (map).size)

#define _66_REMAP(old, newsize, type)                                         \
  ({                                                                          \
	_66map_t new_map = _66_MAP_GENERAL (newsize);                             \
	_66_PANIC (new_map.addr != MAP_FAILED,                                    \
			   "Error: map cannot be realloc'd: " _66_LOCATION_STR);          \
	__66_MEMCPY (_66_PTR_CAST ((type) * _66_RESTRICT, new_map.addr),          \
				 _66_PTR_CAST ((type) *const _66_RESTRICT, (old).addr),       \
				 (old).size);                                                 \
	_66_MUNMAP ((old));                                                       \
	(old) = new_map;                                                          \
  })

#define _66_MAP_FILE(filename, map)                                           \
  ({                                                                          \
	struct stat sb;                                                           \
	int			fd = (int)_66_SC_OPEN (filename, 0);                          \
	stat (filename, &sb);                                                     \
	_66_PANIC (fd != -1,                                                      \
			   "File is unreachable or doesn't exist " _66_LOCATION_STR);     \
	(map) = __66_MAP_FILE_INTERNAL (fd, sb.st_size);                          \
  })

#endif /* 66lib */

/*
 * 66str.h
 * String module for 66.
 *
 * This file is part of 66.
 *
 * Author: Jaime Castro Enrique
 */
#pragma once
#ifndef __66str_H
#define __66str_H

#include "66vec.h"

_66vec_default_impl (char);

typedef _66v_char_t			 _66str_t;
typedef _66v_char_view_t	 _66str_view_t;
typedef _66v_char_view_mut_t _66str_view_mut_t;

_66_WARN_UNUSED _66_INLINE_PRAGMA _66str_t
_66str_new (size_t cap)
{
  return _66v_char_new (cap, NULL);
}

_66_INLINE_PRAGMA _66_NONNULL (1) void _66str_free (_66str_t *_66_RESTRICT s)
{
  _66v_char_free (s);
}

_66_INLINE_PRAGMA _66_NONNULL (1) size_t _66str_len (const _66str_t *s)
{
  return s->size;
}

_66_INLINE_PRAGMA
_66_NONNULL (1) void _66str_reserve (_66str_t *_66_RESTRICT s, size_t n)
{
  _66v_char_reserve_exact (s, n);
}

_66_NONNULL (1)
_66_INLINE_PRAGMA void
_66str_fit (_66str_t *_66_RESTRICT s)
{
  _66v_char_fit (s);
}
_66_INLINE_PRAGMA _66_OPT (3)
	_66_NONNULL (1) void _66str_clear (_66str_t *_66_RESTRICT s)
{
  _66v_char_clear (s);
}

_66_INLINE_PRAGMA _66_OPT (3)
	_66_NONNULL (1) void _66str_zero (_66str_t *_66_RESTRICT s)
{
  _66v_char_zero (s);
}

_66_INLINE_PRAGMA _66_NONNULL_RET char *_66_NONNULL (1)
	_66str_data (_66str_t *_66_RESTRICT s)
{
  return s->data;
}

_66_INLINE_PRAGMA _66_NONNULL_RET _66_NONNULL (1) const
	char *_66str_cdata (const _66str_t *_66_RESTRICT s)
{
  return s->data;
}

_66_NONNULL (1)
_66_INLINE_PRAGMA _66_WARN_UNUSED _66_HOTF _66_OPT (3) const
	char *_66str_get (const _66str_t *_66_RESTRICT s, size_t i)
{
  return _66v_char_get (s, i);
}

_66_WARN_UNUSED _66_HOTF _66_OPT (3) _66_PUREF
	_66_NONNULL (1) _66_INLINE_PRAGMA
	char *_66str_get_mut (_66str_t *_66_RESTRICT s, size_t i)
{
  return _66v_char_get_mut (s, i);
}

_66_SIMDF _66_INLINE_PRAGMA
_66_ACCESS (read_write, 1) _66_HOTF _66_OPT (3)
	_66_NONNULL (1) void _66str_push_back (_66str_t *_66_RESTRICT s, char c)
{
  _66v_char_push_back (s, c);
}

_66_WARN_UNUSED _66_HOTF _66_OPT (3) _66_NONNULL (1, 2)
	_66_ACCESS (read_write, 1)
		_66_ACCESS (read_only, 2) _66_SIMDF _66_INLINE_PRAGMA
	void _66str_push_str (_66str_t *_66_RESTRICT		 s,
						  const char *const _66_RESTRICT buf, size_t n)
{
  _66v_char_extend_from (s, buf, n);
}

_66_NONNULL (1)
_66_OPT (3) _66_INLINE_PRAGMA void _66str_pop (_66str_t *_66_RESTRICT s)
{
  _66v_char_pop (s);
}

_66_NONNULL (1, 2)
_66_OPT (3)
_66_WARN_UNUSED _66_INLINE_PRAGMA void
_66str_popmv (char *_66_RESTRICT dst, _66str_t *_66_RESTRICT s)
{
  _66v_char_popmv (dst, s);
}

_66_NONNULL (1)
_66_SIMDF _66_OPT (3) _66_INLINE_PRAGMA
	void _66str_remove (_66str_t *_66_RESTRICT s, size_t i)
{
  _66v_char_remove (s, i);
}

_66_INLINE_PRAGMA void
_66str_reverse (_66str_t *s)
{
  _66v_char_rev (s);
}

_66_OPT (3)
_66_SIMDF _66_NONNULL (1) _66_INLINE_PRAGMA _66str_view_t
	_66str_view (_66str_t *_66_RESTRICT s)
{
  return _66v_char_to_view (s);
}

_66_WARN_UNUSED _66_INLINE_PRAGMA _66str_view_mut_t
_66str_view_mut (_66str_t *_66_RESTRICT s)
{
  return _66v_char_to_view_mut (s);
}

/* writers */
#define _66str_write(v)                                                       \
  _66_IGNORE_RESULT (_66_SC_WRITE (STDOUT_FILENO, (v)->data, (v)->size))
#define _66str_ewrite(v)                                                      \
  _66_IGNORE_RESULT (_66_SC_WRITE (STDERR_FILENO, (v)->data, (v)->size))

/* from constants, optimized into oblivion */
#define _66str_extend_from_constant(v, buf)                                   \
  _66v_extend_inlined ((v), (buf), (sizeof (buf) - 1ULL), char)

/* quick checks */
#define _66str_back(v)                                                        \
  _66str_get ((v), _66str_len ((v))

#define _66str_front(v) _66str_get ((v), 0)
#define _66str_c_canonicalize(v)                                              \
  ({                                                                          \
	size_t		__len = _66str_len ((v));                                     \
	const char *__s	  = _66str_get ((v), __len - 1);                          \
	if (__s && *__s != '\0')                                                  \
	  _66str_push_back (v, '\0');                                             \
  })

#define _66str_is_c_canonical(v)                                              \
  ({                                                                          \
	const char *const __s = _66str_get ((v), (_66str_len ((v)) - 1));         \
	__s ? (*__s == 0) : 0;                                                    \
  })

#endif

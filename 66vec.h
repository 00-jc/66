/*
 * 66vec.h
 *
 * High performance polymorphic dynamic array,
 * based on rust's Vec, but in C.
 *
 * This file is part of 66.
 *
 * Author: Jaime Castro Enrique
 */

#pragma once
#ifndef __66_H_
#define __66_H_

#include "66core.h"

#if defined(__GNUC__) && !defined(__clang__)
#undef _66_NONNULL
#define _66_NONNULL(...)	/* is_valid will break it under gcc bc you can't  \
							   assume nonull twice */
#endif

/* CONFIG */
#define _66_DEFAULT_IMPL  0
#define _66_ZEROIZE_POP	  (1 << 1)
#define _66_ZEROIZE_CLEAR (1 << 2)
#define _66_MUST_DESTROY  (1 << 3)

#define _66_STRUCT(type, conf)                                                \
  typedef struct _66v_##type##_s                                              \
  {                                                                           \
	size_t size;                                                              \
	size_t capacity;                                                          \
	size_t alloc_size;                                                        \
	void (*destructor) (type *);                                              \
	type *_66_RESTRICT _66_MAY_ALIAS data _66_COUNTED_BY (size);              \
  } _66_ALIGN (8) _66v_##type##_t;

#define _66_VIEW(type, conf)                                                  \
  typedef struct _66v_##type##_view_s                                         \
  {                                                                           \
	const size_t									  size;                   \
	const type *const _66_RESTRICT _66_MAY_ALIAS data _66_COUNTED_BY (size);  \
  } _66_ALIGN (8) _66v_##type##_view_t;                                       \
  typedef struct _66v_##type##_view_mut_s                                     \
  {                                                                           \
	size_t								  size;                               \
	type *_66_RESTRICT _66_MAY_ALIAS data _66_COUNTED_BY (size);              \
  } _66_ALIGN (8) _66v_##type##_view_mut_t;

#define _66vec_INVALID(type) ((_66v_##type##_t){ 0 })

#define _66_MEMSWP_SIZE		 1024

#define CHECKER(type, conf)                                                   \
  _66_OPT (3)                                                                 \
  _66_SIMDF _66_TARGET_ATTR _66_HOTF _66_INLINE_PRAGMA void                   \
  _66v_##type##_is_valid (const _66v_##type##_t *_66_RESTRICT vec)            \
  {                                                                           \
	_66_ASSERT (vec);                                                         \
	_66_ASSERT (vec->capacity);                                               \
	_66_ASSERT (vec->data);                                                   \
  }

/* swaps memory from p1 to p2  using the stack if possible */
_66_OPT (3)
_66_NONNULL (1, 2)
_66_SIMDF _66_INLINE_PRAGMA void
memswap (_66_RAWMEMW p1, _66_RAWMEMW p2, size_t size)
{
  _66_ASSERT (p1);
  _66_ASSERT (p2);
  if (!size)
	return;
  if (size <= _66_MEMSWP_SIZE)
	{
	  _66_u8 stackbuf[_66_MEMSWP_SIZE];
	  (void)memcpy ((void *)stackbuf, p1, size);
	  (void)memcpy (p1, p2, size);
	  (void)memcpy (p2, (void *)stackbuf, size);
	  return;
	}
  _66_DEFER void *buf = _66_PTR_CAST (_66_RAWMEMW, malloc (size));
  _66_ASSERT (buf);
  (void)memcpy (buf, p1, size);
  (void)memcpy (p1, p2, size);
  (void)memcpy (p2, buf, size);
}

_66_OPT (3)
_66_NONNULL (1, 2, 4)
_66_SIMDF _66_INLINE_PRAGMA void
memswap_extern (_66_RAWPTRW p1, _66_RAWPTRW p2, size_t size, _66_RAWMEMW buf)
{
  _66_ASSERT (p1);
  _66_ASSERT (p2);
  _66_ASSERT (buf);
  if (!size)
	return;
  (void)memcpy (buf, p1, size);
  (void)memcpy (p1, p2, size);
  (void)memcpy (p2, buf, size);
}

/* clones the memory from p1 */
_66_OPT (3)
_66_NONNULL (1)
_66_SIMDF _66_INLINE_PRAGMA void *
memclone (_66_RAWMEMR ptr1, size_t size)
{
  void *_66_RESTRICT newz = NULL;

  _66_ASSERT (ptr1);
  newz = malloc (size);
  if (!newz)
	return (NULL);
  (void)memcpy (newz, ptr1, size);
  return newz;
}

#define _66_NO_OP_FN(type, conf)                                              \
  _66_INLINE_PRAGMA void _66v_##type##_no_op (type *_66_RESTRICT t)           \
  {                                                                           \
	(void)t;                                                                  \
  }

/* initializes a vector with n_elems elements and
(sizeof_type bytes per each) */
#define _66_INIT(type, conf)                                                  \
  _66_WARN_UNUSED _66_INLINE_PRAGMA _66v_##type##_t _66v_##type##_new (       \
	  size_t n_elems, void (*destructor) (type *))                            \
  {                                                                           \
	_66v_##type##_t out;                                                      \
	size_t			alloc_size;                                               \
                                                                              \
	alloc_size = n_elems * sizeof (type);                                     \
	_66_PANIC (_66_LIKELY (n_elems && sizeof (type)),                         \
			   "_66Error: "                                                   \
			   "cannot create a vec with 0 size: " _66_LOCATION_STR);         \
	_66_PANIC (_66_LIKELY (SIZE_MAX / sizeof (type) >= n_elems),              \
			   "_66Error: "                                                   \
			   "overflow in vector creator: " _66_LOCATION_STR);              \
	_66_PANIC (                                                               \
		_66_LIKELY (!(((conf) & _66_MUST_DESTROY) && !destructor)),           \
		"_66Error: "                                                          \
		"Destructor not provided with _66_MUST_DESTROY: " _66_LOCATION_STR);  \
	out.size	   = 0;                                                       \
	out.capacity   = n_elems;                                                 \
	out.alloc_size = alloc_size;                                              \
	out.data	   = (type *)malloc (alloc_size);                             \
	out.destructor = destructor ? destructor : _66v_##type##_no_op;           \
	_66_PANIC (out.data,                                                      \
			   "_66Error: "                                                   \
			   "Couldn't allocate the vector: " _66_LOCATION_STR);            \
	return (out);                                                             \
  }

/* clears the used data in the vec for reuse */
#define _66_CLEAR(type, conf)                                                 \
  _66_INLINE_PRAGMA _66_OPT (3) _66_NONNULL (1) void _66v_##type##_clear (    \
	  _66v_##type##_t *_66_RESTRICT vec)                                      \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	if ((conf) & _66_ZEROIZE_CLEAR)                                           \
	  {                                                                       \
		_66v_##type##_zero (vec);                                             \
		return;                                                               \
	  }                                                                       \
	if ((conf) & _66_MUST_DESTROY)                                            \
	  {                                                                       \
		_66_PREFETCH ((void *)(vec->data + vec->size), 0, 2);                 \
		_66_IVDEP                                                             \
		while (vec->size > 0)                                                 \
		  vec->destructor (&vec->data[--vec->size]);                          \
	  }                                                                       \
	vec->size = 0;                                                            \
  }

#define _66_TO_VIEW(type, conf)                                               \
  _66_WARN_UNUSED _66_INLINE_PRAGMA _66v_##type##_view_t                      \
  _66v_##type##_to_view (_66v_##type##_t *_66_RESTRICT vec)                   \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	return (_66v_##type##_view_t){ .size = vec->size, .data = vec->data };    \
  }

#define _66_TO_VIEW_MUT(type, conf)                                           \
  _66_WARN_UNUSED _66_INLINE_PRAGMA _66v_##type##_view_mut_t                  \
  _66v_##type##_to_view_mut (_66v_##type##_t *_66_RESTRICT vec)               \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	return (_66v_##type##_view_mut_t){ .size = vec->size,                     \
									   .data = vec->data };                   \
  }

/* clears the used data in the vec for reuse
and zeroes the data */
#define _66_Z(type, conf)                                                     \
  _66_NONNULL (1)                                                             \
  _66_OPT (3)                                                                 \
  _66_INLINE_PRAGMA void _66v_##type##_zero (                                 \
	  _66v_##type##_t *_66_RESTRICT vec)                                      \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	if ((conf) & _66_MUST_DESTROY)                                            \
	  {                                                                       \
		_66_PREFETCH ((void *)(vec->data + vec->size), 1, 3);                 \
		_66_IVDEP                                                             \
		while (vec->size)                                                     \
		  {                                                                   \
			vec->destructor (vec->data + --vec->size);                        \
			vec->data[vec->size] = (type){ 0 };                               \
		  }                                                                   \
		return;                                                               \
	  }                                                                       \
	_66_PREFETCH ((void *)(vec->data + vec->size), 1, 3);                     \
	_66_IVDEP                                                                 \
	while (vec->size)                                                         \
	  vec->data[--vec->size] = (type){ 0 };                                   \
  }

/* fit the allocation to be exactly
the number of bytes of used data */
#define _66_FIT(type, conf)                                                   \
  _66_NONNULL (1)                                                             \
  _66_INLINE_PRAGMA void _66v_##type##_fit (_66v_##type##_t *_66_RESTRICT v)  \
  {                                                                           \
	void  *data;                                                              \
	size_t new_alloc_size;                                                    \
                                                                              \
	_66_ASSERT (v);                                                           \
	_66_PANIC (_66_LIKELY (v->size && v->alloc_size),                         \
			   "_66Error: vec is zeroed in vec_fit: " _66_LOCATION_STR);      \
	new_alloc_size = v->size * sizeof (type);                                 \
	data		   = realloc ((void *)v->data, new_alloc_size);               \
	_66_PANIC (_66_LIKELY ((_66_uptr)data),                                   \
			   "_66Error: OOM in vec_fit: " _66_LOCATION_STR);                \
	v->data		  = (type *)data;                                             \
	v->alloc_size = new_alloc_size;                                           \
  }

/* retrieves a constant pointer from the idx in the vec,
   if it's oob, it returns NULL */
#define _66_INLINE_GET(type, conf)                                            \
  _66_WARN_UNUSED _66_HOTF _66_PUREF _66_NONNULL (1) _66_OPT (3)              \
	  _66_INLINE_PRAGMA const type *                                          \
	  _66v_##type##_get (const _66v_##type##_t *_66_RESTRICT vec, size_t idx) \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	_66_ASSERT (vec->size);                                                   \
	if (_66_UNLIKELY (idx >= vec->size))                                      \
	  return (NULL);                                                          \
	return (const type *)(vec->data + idx);                                   \
  }

/* get a pointer to the element in idx, that pointer will be mutable */
#define _66_INLINE_GET_MUT(type, conf)                                        \
  _66_WARN_UNUSED _66_HOTF _66_OPT (3) _66_PUREF _66_NONNULL (1)              \
	  _66_INLINE_PRAGMA type *                                                \
	  _66v_##type##_get_mut (_66v_##type##_t *_66_RESTRICT vec, size_t idx)   \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	_66_ASSERT (vec->size);                                                   \
	if (_66_UNLIKELY (idx >= vec->size))                                      \
	  return (NULL);                                                          \
	return (vec->data + idx);                                                 \
  }

/* Push some element(s) to the end of the vector, reallocating by n^2 if
 * necessary */
#define _66_INLINE_PUSH(type, conf)                                            \
  _66_ACCESS (read_write, 1)                                                   \
  _66_HOTF _66_OPT (3) _66_NONNULL (1) _66_SIMDF _66_INLINE_PRAGMA void        \
		   _66v_##type##_push_back (_66v_##type##_t *_66_RESTRICT vec,         \
									const type					  data)        \
  {                                                                            \
	_66v_##type##_is_valid (vec);                                              \
	if (_66_UNLIKELY (vec->size == vec->capacity))                             \
	  {                                                                        \
		size_t new_size	 = vec->capacity << 1;                                 \
		size_t new_alloc = new_size * sizeof (type);                           \
		type  *tmp		 = (type *)realloc (vec->data, new_alloc);             \
		_66_PANIC (_66_LIKELY ((_66_uptr)tmp),                                 \
				   "_66Error: OOM in vec_push_back: " _66_LOCATION_STR);       \
		vec->capacity	= new_size;                                            \
		vec->alloc_size = new_alloc;                                           \
		vec->data		= tmp;                                                 \
	  }                                                                        \
	_66_PREFETCH ((void *)(vec->data + vec->size + 1), 1, 0);                  \
	vec->data[vec->size++] = data;                                             \
  }                                                                            \
  _66_ACCESS (read_write, 1)                                                   \
  _66_ACCESS (read_only, 2)                                                    \
  _66_HOTF _66_OPT (3) _66_NONNULL (1, 2) _66_SIMDF _66_INLINE_PRAGMA void     \
		   _66v_##type##_extend_from (_66v_##type##_t *_66_RESTRICT vec,       \
									  const type *_66_RESTRICT data, size_t n) \
  {                                                                            \
	_66v_##type##_is_valid (vec);                                              \
	_66_ASSERT (data);                                                         \
	if (vec->size + n > vec->capacity)                                         \
	  {                                                                        \
		size_t new_size	 = vec->capacity << 1;                                 \
		size_t max		 = _66_MAX (new_size, vec->size + n);                  \
		size_t new_alloc = max * sizeof (type);                                \
		type  *tmp		 = (type *)realloc (vec->data, new_alloc);             \
		_66_PANIC (_66_LIKELY ((_66_uptr)tmp),                                 \
				   "_66Error: OOM in vec_extend_from: " _66_LOCATION_STR);     \
		vec->capacity	= max;                                                 \
		vec->alloc_size = new_alloc;                                           \
		vec->data		= tmp;                                                 \
	  }                                                                        \
	type *dst = vec->data + vec->size;                                         \
	_66_PREFETCH ((void *)(dst + n), 1, 2);                                    \
	_66_PREFETCH ((void *)(data + n), 0, 1);                                   \
	_66_IVDEP for (size_t i = 0; i < n; ++i) dst[i]                            \
		= _66_readtypedoffst (data, type, i);                                  \
	vec->size += n;                                                            \
  }

#define _66v_extend_inlined(vec, _data, N, type)                              \
  ({                                                                          \
	_66_ASSERT ((_data));                                                     \
	_66_ASSERT ((vec).data);                                                  \
	_66_ASSERT ((vec).alloc_size);                                            \
	if ((vec).size + (N) >= (vec).capacity)                                   \
	  {                                                                       \
		size_t new_size	 = (vec).capacity << 1;                               \
		size_t max		 = _66_MAX (new_size, (vec).size + (N));              \
		size_t new_alloc = max * sizeof (type);                               \
		type  *tmp		 = (type *)realloc ((vec).data, new_alloc);           \
		_66_PANIC (_66_LIKELY ((_66_uptr)tmp),                                \
				   "_66Error: OOM in "                                        \
				   "vec_extend_inlined: " _66_LOCATION_STR);                  \
		(vec).capacity	 = max;                                               \
		(vec).alloc_size = new_alloc;                                         \
		(vec).data		 = tmp;                                               \
	  }                                                                       \
	type *_66_RESTRICT cpy_to = (vec).data + (vec).size;                      \
	_66_COPY_INLINE (cpy_to, _data, N);                                       \
	(vec).size += (N);                                                        \
  })

/* pops the last element of the vectorr (last in) so it acts like a stack */
#define _66_INLINE_POP(type, conf)                                            \
  _66_NONNULL (1)                                                             \
  _66_OPT (3)                                                                 \
  _66_INLINE_PRAGMA void _66v_##type##_pop (                                  \
	  _66v_##type##_t *_66_RESTRICT vec)                                      \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	if (!vec->size)                                                           \
	  return;                                                                 \
	--vec->size;                                                              \
	if ((conf) & _66_MUST_DESTROY)                                            \
	  vec->destructor (&vec->data[vec->size]);                                \
	if ((conf) & _66_ZEROIZE_POP)                                             \
	  vec->data[vec->size] = (type){ 0 };                                     \
  }

/* pops the last element of the vector (last in) so it acts like a stack,
   it copies that element to an address provided by the user.

   Note that if the element is dinamically allocated it just transfers the
   ownership, it does not free it. */
#define _66_INLINE_POPMV(type, conf)                                          \
  _66_NONNULL (1, 2)                                                          \
  _66_OPT (3)                                                                 \
  _66_WARN_UNUSED _66_INLINE_PRAGMA _66_RESULT _66v_##type##_popmv (          \
	  type *_66_RESTRICT dst, _66v_##type##_t *vec)                           \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	_66_ASSERT (dst);                                                         \
	_66_PANIC (_66_LIKELY (vec->size),                                        \
			   "Error: "                                                      \
			   "size of vec passed to popmv was zero: " _66_LOCATION_STR);    \
	*dst = vec->data[--vec->size];                                            \
	if ((conf) & _66_ZEROIZE_POP)                                             \
	  vec->data[vec->size] = (type){ 0 };                                     \
	return (_66_OK_);                                                         \
  }

/* erases a element from the vector and moves the elements to keep them
 * contiguous */
#define _66_INLINE_REMOVE(type, conf)                                         \
  _66_NONNULL (1)                                                             \
  _66_SIMDF _66_OPT (3) _66_INLINE_PRAGMA void _66v_##type##_remove (         \
	  _66v_##type##_t *vec, size_t i)                                         \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	_66_ASSERT (i < vec->size);                                               \
	if (i == vec->size - 1)                                                   \
	  {                                                                       \
		_66v_##type##_pop (vec);                                              \
	  }                                                                       \
	else                                                                      \
	  {                                                                       \
		if ((conf) & _66_MUST_DESTROY)                                        \
		  vec->destructor (&vec->data[i]);                                    \
		(void)memcpy (&vec->data[i], &vec->data[i + 1],                       \
					  (vec->size - i - 1) * sizeof (type));                   \
		if ((conf) & _66_ZEROIZE_POP)                                         \
		  vec->data[--vec->size] = (type){ 0 };                               \
		else                                                                  \
		  --vec->size;                                                        \
	  }                                                                       \
  }

/* ensures there are at least n elements free in alloc_size before a realloc is
 * needed */
#define _66_INLINE_RESERVE(type, conf)                                        \
  _66_INLINE_PRAGMA _66_NONNULL (1) void _66v_##type##_reserve_exact (        \
	  _66v_##type##_t *_66_RESTRICT vec, size_t n)                            \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	size_t need = n * sizeof (type);                                          \
	size_t tail = (vec->capacity - vec->size) * sizeof (type);                \
	if (tail >= need)                                                         \
	  return;                                                                 \
	type *p = (type *)realloc (vec->data, vec->alloc_size + need);            \
	_66_ASSERT (p);                                                           \
	vec->data = p;                                                            \
	vec->capacity += n;                                                       \
	vec->alloc_size += need;                                                  \
  }

/*  joins 2 vecs of the same type (note it transfers ownership of B) */
#define _66_INLINE_JOIN(type, conf)                                           \
  _66_OPT (3)                                                                 \
  _66_NONNULL (1, 2)                                                          \
  _66_SIMDF _66_INLINE_PRAGMA _66_RESULT _66v_##type##_join (                 \
	  _66v_##type##_t *a, _66v_##type##_t *b)                                 \
  {                                                                           \
	_66v_##type##_is_valid (a);                                               \
	_66v_##type##_is_valid (b);                                               \
	_66v_##type##_reserve_exact (a, b->size);                                 \
	_66v_##type##_extend_from (a, (type *)b->data, b->size);                  \
	free (b->data);                                                           \
	*b = _66vec_INVALID (type);                                               \
	return (_66_OK_);                                                         \
  }

#define _66_SWAP_ELEMENTS(type, conf)                                         \
  _66_OPT (3)                                                                 \
  _66_SIMDF _66_NONNULL (1) _66_INLINE_PRAGMA void _66v_##type##_swap (       \
	  _66v_##type##_t *vec, size_t e1, size_t e2)                             \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	_66_ASSERT (e1 < vec->size);                                              \
	_66_ASSERT (e2 < vec->size);                                              \
	type t		  = vec->data[e1];                                            \
	vec->data[e1] = vec->data[e2];                                            \
	vec->data[e2] = t;                                                        \
  }

/*  reverses the items */
#define _66_INLINE_REV(type, conf)                                            \
  _66_OPT (3)                                                                 \
  _66_SIMDF _66_NONNULL (1) _66_INLINE_PRAGMA void _66v_##type##_rev (        \
	  _66v_##type##_t *vec)                                                   \
  {                                                                           \
	size_t i;                                                                 \
	size_t half;                                                              \
                                                                              \
	_66v_##type##_is_valid (vec);                                             \
	half = vec->size >> 1;                                                    \
	_66_PREFETCH ((void *)(vec->data + vec->size), 1, 2);                     \
	i = 0;                                                                    \
	_66_IVDEP                                                                 \
	while (i < half)                                                          \
	  {                                                                       \
		_66v_##type##_swap (vec, i, vec->size - i - 1);                       \
		++i;                                                                  \
	  }                                                                       \
  }

/*  frees the vector and zeores it  */
#define _66_INLINE_FREE(type, conf)                                           \
  _66_INLINE_PRAGMA void _66_NONNULL (1)                                      \
	  _66v_##type##_free (_66v_##type##_t *vec)                               \
  {                                                                           \
	_66v_##type##_is_valid (vec);                                             \
	if ((conf) & _66_MUST_DESTROY)                                            \
	  {                                                                       \
		if ((conf) & _66_MUST_DESTROY && vec->size > 0)                       \
		  _66_PREFETCH ((void *)(vec->data + vec->size - 1), 0, 2);           \
		_66_IVDEP                                                             \
		while (vec->size > 0)                                                 \
		  vec->destructor (vec->data + --vec->size);                          \
	  }                                                                       \
	free (vec->data);                                                         \
	*vec = _66vec_INVALID (type);                                             \
  }

#define _66vec_impl_internal(type, conf)                                      \
  _66_STRUCT (type, conf)                                                     \
  CHECKER (type, conf)                                                        \
  _66_NO_OP_FN (type, conf)                                                   \
  _66_INIT (type, conf)                                                       \
  _66_VIEW (type, conf)                                                       \
  _66_TO_VIEW (type, conf)                                                    \
  _66_TO_VIEW_MUT (type, conf)                                                \
  _66_Z (type, conf)                                                          \
  _66_CLEAR (type, conf)                                                      \
  _66_FIT (type, conf)                                                        \
  _66_INLINE_GET (type, conf)                                                 \
  _66_INLINE_GET_MUT (type, conf)                                             \
  _66_INLINE_PUSH (type, conf)                                                \
  _66_INLINE_POP (type, conf)                                                 \
  _66_INLINE_POPMV (type, conf)                                               \
  _66_INLINE_REMOVE (type, conf)                                              \
  _66_INLINE_RESERVE (type, conf)                                             \
  _66_INLINE_JOIN (type, conf)                                                \
  _66_SWAP_ELEMENTS (type, conf)                                              \
  _66_INLINE_REV (type, conf)                                                 \
  _66_INLINE_FREE (type, conf)

#define _66vec_default_impl(type) _66vec_impl_internal (type, _66_DEFAULT_IMPL)
#define _66vec_impl(type, flags)  _66vec_impl_internal (type, flags)

#endif

// The parts of the C++ library of the game that its headers contain. It is STLport 4: the end of the storage and the
// allocator share a class (_M_end_of_storage), and small blocks come from node_alloc.
#pragma once
#include "types.h"
#ifndef STL_PLACEMENT_NEW
#define STL_PLACEMENT_NEW
#ifdef LCS_SYSTEM_NEW // platform.h
#include <new>
#else
inline void *
operator new(size_t, void *p) throw()
{
	return p;
}
#endif
#endif
extern "C" void *memmove(void *dst, const void *src, size_t n);
extern "C" int puts(const char *);
extern "C" void abort();
namespace _STL { // this compiler treats std as the global namespace
template<class T> inline void
swap(T &a, T &b)
{
	T tmp = a;
	a = b;
	b = tmp;
}
template<class T> inline const T &
max(const T &a, const T &b)
{
	return a < b ? b : a;
}
template<class T> inline const T &
min(const T &a, const T &b)
{
	return b < a ? b : a;
}
template<class T, class U> inline void
_Construct(T *p, const U &val)
{
	new (p) T(val);
}
template<class T, class Size> inline T *
fill_n(T *first, Size n, const T &val)
{
	for (; n > 0; --n, ++first)
		*first = val;
	return first;
}

template<class T, class U> inline void
fill(T *first, T *last, const U &val)
{
	for (; first != last; ++first)
		*first = val;
}
template<class T> inline T *
copy(const T *first, const T *last, T *result)
{
	return last == first ? result
						 : (T *)memmove(result, first, (const char *)last - (const char *)first) + (last - first);
}
template<class T, class F> inline F
for_each(T *first, T *last, F f)
{
	for (; first != last; ++first)
		f(*first);
	return f;
}

// a function: 0x14C1E8 in the original for uint16 *, a copy is kept beside the code that calls it
template<class T, class F> void
random_shuffle(T *first, T *last, F &rand)
{
	if (first == last)
		return;
	for (T *i = first + 1; i != last; ++i)
		swap(*i, *(first + rand((i - first) + 1)));
}

struct __true_type {};
struct __false_type {};
// special versions with __false_type: pedattractor.h
template<class T> struct __type_traits {
	typedef __true_type is_trivial;
};
template<class T> inline T *
uninitialized_copy(const T *first, const T *last, T *result)
{
	for (; first != last; ++first, ++result)
		_Construct(result, *first);
	return result;
}
template<class T> inline T *
uninitialized_fill_n(T *first, uint32 n, const T &val)
{
	T *cur = first;
	for (; n > 0; --n, ++cur)
		_Construct(cur, val);
	return cur;
}
template<class T> inline T *
__uninitialized_fill_n(T *first, uint32 n, const T &val, const __true_type &)
{
	return fill_n(first, n, val);
}
template<class T> inline T *
__uninitialized_fill_n(T *first, uint32 n, const T &val, const __false_type &)
{
	return uninitialized_fill_n(first, n, val);
}
template<class T> inline void
_Destroy(T *p)
{
	p->~T();
}
template<class T> inline void
_Destroy(T *first, T *last)
{
	for (; first != last; ++first)
		first->~T();
}
template<class T> inline void
__destroy_aux(T *first, T *last, const __false_type &)
{
	_Destroy(first, last);
}
template<class T> inline void
__destroy_aux(T *, T *, const __true_type &)
{
}
// trivial destructor
inline void
_Destroy(int32 *first, int32 *last)
{
	__destroy_aux(first, last, __type_traits<int32>::is_trivial());
}
inline void
_Destroy(float *, float *)
{
}
inline void
_Destroy(uint8 *, uint8 *)
{
}
template<class T> inline void
_Destroy(T **, T **)
{
}

// The allocator for small pieces: up to 256 bytes in steps of 16, each size with its own list of free pieces
enum { _ALIGN = 16, _MAX_BYTES = 256, _NFREELISTS = 16 };
union _Node_alloc_obj {
	_Node_alloc_obj *_M_free_list_link;
};
template<bool threads, int inst> struct _Node_Alloc_Lock {
	_Node_Alloc_Lock() {}
	~_Node_Alloc_Lock() {}
}; // empty: no threads here
template<bool threads, int inst> class __node_alloc {
	typedef _Node_alloc_obj _Obj;
	static uint32 _S_round_up(uint32 size) { return (size + _ALIGN - 1) & ~(_ALIGN - 1); }
	static uint32 _S_freelist_index(uint32 size) { return (size - 1) / _ALIGN; }
	static void *_S_refill(uint32 size);
	static char *_S_chunk_alloc(uint32 size, int32 &num);
	static _Obj *_S_free_list[_NFREELISTS];
	static char *_S_start_free;
	static char *_S_end_free;
	static uint32 _S_heap_size;
	static void *_M_allocate(uint32 n);
	static void _M_deallocate(void *p, uint32 n);

public:
	static void *allocate(uint32 n) { return n > _MAX_BYTES ? ::operator new(n) : _M_allocate(n); }
	static void deallocate(void *p, uint32 n)
	{
		if (n > _MAX_BYTES)
			::operator delete(p);
		else
			_M_deallocate(p, n);
	}
};
template<bool threads, int inst> void *
__node_alloc<threads, inst>::_M_allocate(uint32 n)
{
	_Node_Alloc_Lock<threads, inst> lock;
	_Obj **list = _S_free_list + _S_freelist_index(n);
	void *result = *list;
	if (result != nil)
		*list = ((_Obj *)result)->_M_free_list_link;
	else
		result = _S_refill(n);
	return result;
}
template<bool threads, int inst> void
__node_alloc<threads, inst>::_M_deallocate(void *p, uint32 n)
{
	_Node_Alloc_Lock<threads, inst> lock;
	_Obj **list = _S_free_list + _S_freelist_index(n);
	((_Obj *)p)->_M_free_list_link = *list;
	*list = (_Obj *)p;
}
template<bool threads, int inst> char *
__node_alloc<threads, inst>::_S_chunk_alloc(uint32 size, int32 &num)
{
	uint32 total = size * num;
	uint32 left = _S_end_free - _S_start_free;
	char *result;
	if (left >= total) {
		result = _S_start_free;
		_S_start_free += total;
		return result;
	}
	if (left >= size) {
		num = left / size;
		total = size * num;
		result = _S_start_free;
		_S_start_free += total;
		return result;
	}
	uint32 wanted = 2 * total + _S_round_up(_S_heap_size >> 4);
	if (left > 0) { // the rest goes into the list of its size
		_Obj **list = _S_free_list + _S_freelist_index(left);
		((_Obj *)_S_start_free)->_M_free_list_link = *list;
		*list = (_Obj *)_S_start_free;
	}
	_S_start_free = (char *)::operator new(wanted);
	if (_S_start_free == nil) {
		for (uint32 i = size; i <= _MAX_BYTES; i += _ALIGN) {
			_Obj **list = _S_free_list + _S_freelist_index(i);
			_Obj *p = *list;
			if (p) {
				*list = p->_M_free_list_link;
				_S_start_free = (char *)p;
				_S_end_free = _S_start_free + i;
				return _S_chunk_alloc(size, num);
			}
		}
		_S_end_free = nil;
		_S_start_free = (char *)::operator new(wanted);
	}
	_S_heap_size += wanted;
	_S_end_free = _S_start_free + wanted;
	return _S_chunk_alloc(size, num);
}
template<bool threads, int inst> void *
__node_alloc<threads, inst>::_S_refill(uint32 size)
{
	size = _S_round_up(size);
	int32 num = 20;
	char *chunk = _S_chunk_alloc(size, num);
	if (num == 1)
		return chunk;
	_Obj **list = _S_free_list + _S_freelist_index(size);
	_Obj *next;
	*list = next = (_Obj *)(chunk + size);
	for (int32 i = 1;; i++) {
		_Obj *current = next;
		next = (_Obj *)((char *)next + size);
		if (num - 1 == i) {
			current->_M_free_list_link = nil;
			break;
		}
		current->_M_free_list_link = next;
	}
	return chunk;
}
template<bool threads, int inst> _Node_alloc_obj *__node_alloc<threads, inst>::_S_free_list[_NFREELISTS] = { nil, nil,
	nil, nil, nil, nil, nil, nil, nil, nil, nil, nil, nil, nil, nil, nil };
template<bool threads, int inst> char *__node_alloc<threads, inst>::_S_start_free = nil;
template<bool threads, int inst> char *__node_alloc<threads, inst>::_S_end_free = nil;
template<bool threads, int inst> uint32 __node_alloc<threads, inst>::_S_heap_size = 0;
typedef __node_alloc<true, 0> node_alloc;
template<class T> struct allocator {
	allocator() {}
	template<class U> allocator(const allocator<U> &) {}
	allocator(const allocator<T> &) {}
	~allocator() {}
	T *allocate(uint32 n) { return n != 0 ? (T *)node_alloc::allocate(n * sizeof(T)) : 0; }
	void deallocate(T *p, uint32 n)
	{
		if (p)
			node_alloc::deallocate(p, n * sizeof(T));
	}
};
template<class T, class U> inline allocator<U>
__stl_alloc_create(const allocator<T> &a, const U *)
{
	return allocator<U>(a);
}
template<class Value, class Tp, class MaybeReboundAlloc> struct _STL_alloc_proxy : public MaybeReboundAlloc {
	Value _M_data;
	_STL_alloc_proxy(const MaybeReboundAlloc &a, Value p) : MaybeReboundAlloc(a), _M_data(p) {}
};
template<class T> inline T *
__copy_trivial(const T *first, const T *last, T *result)
{
	return last == first ? result
						 : (T *)memmove(result, first, (const char *)last - (const char *)first) + (last - first);
}

// types without an operator=
template<class T> inline T *
__copy_backward_ptrs(const T *first, const T *last, T *result)
{
	const int32 n = (const char *)last - (const char *)first;
	return n > 0 ? (T *)memmove((char *)result - n, first, n) : result;
}
template<class T> inline T *
__copy_ptrs(const T *first, const T *last, T *result, const __true_type &)
{
	return __copy_trivial(first, last, result);
}
template<class T> inline T *
__copy_ptrs(const T *first, const T *last, T *result, const __false_type &)
{
	for (int n = last - first; n > 0; --n) {
		*result = *first;
		++first;
		++result;
	}
	return result;
}

template<class T> class _Vector_base {
public:
	T *_M_start, *_M_finish;
	_STL_alloc_proxy<T *, T, allocator<T> > _M_end_of_storage;
	_Vector_base(const allocator<T> &a) : _M_start(0), _M_finish(0), _M_end_of_storage(a, (T *)0) {}
	_Vector_base(uint32 n, const allocator<T> &a) : _M_start(0), _M_finish(0), _M_end_of_storage(a, (T *)0)
	{
		_M_start = _M_end_of_storage.allocate(n);
		_M_finish = _M_start;
		_M_end_of_storage._M_data = _M_start + n;
	}
	~_Vector_base()
	{
		if (_M_start != 0)
			_M_end_of_storage.deallocate(_M_start, _M_end_of_storage._M_data - _M_start);
	}
};
// next, prev: names of a base class in STLport
template<class T> struct _List_node {
	_List_node *_M_next, *_M_prev;
	T _M_data;
};
struct _List_iterator_base {
	void *_M_node;
	_List_iterator_base() {}
	_List_iterator_base(void *n) : _M_node(n) {}
	bool operator==(const _List_iterator_base &x) const { return _M_node == x._M_node; }
	// in the base class as in STLport
	bool operator!=(const _List_iterator_base &x) const { return _M_node != x._M_node; }
};
template<class T> struct _List_iterator : public _List_iterator_base {
	_List_iterator() {}
	_List_iterator(_List_node<T> *n) : _List_iterator_base(n) {}
	// STLport's conversion from iterator, here a copy constructor: keeps the iterators in memory
	_List_iterator(const _List_iterator<T> &x) : _List_iterator_base(x._M_node) {}
	T &operator*() const { return ((_List_node<T> *)_M_node)->_M_data; }
	_List_iterator &operator++()
	{
		_M_node = ((_List_node<T> *)_M_node)->_M_next;
		return *this;
	}
	// as in STLport (CRadar::RemoveObjects)
	_List_iterator operator++(int)
	{
		_List_iterator tmp = *this;
		++*this;
		return tmp;
	}
};
// no copy constructor of its own: STLport's is a conversion from iterator
template<class T> struct _List_const_iterator : public _List_iterator_base {
	_List_const_iterator(_List_node<T> *n) : _List_iterator_base(n) {}
	_List_const_iterator &operator++()
	{
		_M_node = ((_List_node<T> *)_M_node)->_M_next;
		return *this;
	}
};
template<class I> inline int32
distance(const I &first, const I &last)
{
	int32 n = 0;
	I it(first);
	while (it != last) {
		++it;
		++n;
	}
	return n;
}
template<class T> class _List_base {
public:
	_STL_alloc_proxy<_List_node<T> *, _List_node<T>, allocator<_List_node<T> > > _M_node;
	_List_base(const allocator<T> &a) : _M_node(allocator<_List_node<T> >(), (_List_node<T> *)0)
	{
		_List_node<T> *n = _M_node.allocate(1);
		n->_M_next = n;
		n->_M_prev = n;
		_M_node._M_data = n;
	}
	~_List_base()
	{
		clear();
		_M_node.deallocate(_M_node._M_data, 1);
	}
	void clear(); // a function in the original (0x1127F8)
};
template<class T> void
_List_base<T>::clear()
{
	_List_node<T> *cur = _M_node._M_data->_M_next;
	while (cur != _M_node._M_data) {
		_List_node<T> *tmp = cur;
		cur = cur->_M_next;
		_M_node.deallocate(tmp, 1);
	}
	_M_node._M_data->_M_next = _M_node._M_data;
	_M_node._M_data->_M_prev = _M_node._M_data;
}
template<class T> class list : public _List_base<T> {
public:
#ifdef LCS_PC
	using _List_base<T>::_M_node;
#endif
	typedef _List_iterator<T> iterator;
	list(const allocator<T> &a = allocator<T>()) : _List_base<T>(a) {}
	iterator begin() { return iterator(_M_node._M_data->_M_next); }
	iterator end() { return iterator(_M_node._M_data); }
	_List_const_iterator<T> begin() const { return _List_const_iterator<T>(_M_node._M_data->_M_next); }
	_List_const_iterator<T> end() const { return _List_const_iterator<T>(_M_node._M_data); }
	uint32 size() const { return distance(begin(), end()); }
	iterator insert(iterator pos, const T &val)
	{
		_List_node<T> *node = _M_node.allocate(1);
		_Construct(&node->_M_data, val);
		_List_node<T> *next = (_List_node<T> *)pos._M_node;
		_List_node<T> *prev = next->_M_prev;
		node->_M_next = next;
		node->_M_prev = prev;
		prev->_M_next = node;
		next->_M_prev = node;
		return iterator(node);
	}
	void push_back(const T &val) { insert(end(), val); }
	iterator erase(iterator pos)
	{
		_List_node<T> *next = ((_List_node<T> *)pos._M_node)->_M_next, *prev = ((_List_node<T> *)pos._M_node)->_M_prev,
					  *n = (_List_node<T> *)pos._M_node;
		prev->_M_next = next;
		next->_M_prev = prev;
		_M_node.deallocate(n, 1);
		return iterator(next);
	}
	void remove(const T &val)
	{
		iterator first = begin();
		iterator last = end();
		while (first != last) {
			iterator next = first;
			++next;
			if (val == *first)
				erase(first);
			first = next;
		}
	}
};
template<class T> class vector : public _Vector_base<T> {
public:
#ifdef LCS_PC // a modern compiler looks for names of a base class that depends on T only when told so
	using _Vector_base<T>::_M_start;
	using _Vector_base<T>::_M_finish;
	using _Vector_base<T>::_M_end_of_storage;
#endif
	typedef T *iterator;
	typedef const T *const_iterator;
	vector(const allocator<T> &a = allocator<T>()) : _Vector_base<T>(a) {}
	vector(const T *first, const T *last, const allocator<T> &a = allocator<T>()) : _Vector_base<T>(a)
	{
		_M_range_initialize(first, last);
	}
	void _M_range_initialize(const T *first, const T *last)
	{
		const uint32 n = last - first;
		_M_start = _M_end_of_storage.allocate(n);
		_M_end_of_storage._M_data = _M_start + n;
		_M_finish = __copy_ptrs(first, last, _M_start, typename __type_traits<T>::is_trivial());
	}
	vector(uint32 n, const T &val, const allocator<T> &a) : _Vector_base<T>(n, a)
	{
		_M_finish = fill_n(_M_start, n, val);
	}
	allocator<T> get_allocator() const { return allocator<T>(); }
	iterator begin() { return _M_start; }
	iterator end() { return _M_finish; }
	const_iterator begin() const { return _M_start; }
	const_iterator end() const { return _M_finish; }
	uint32 size() const { return uint32(_M_finish - _M_start); }
	bool empty() const { return _M_start == _M_finish; }
	T &operator[](uint32 n) { return *(begin() + n); }
	const T &operator[](uint32 n) const { return *(begin() + n); }
	T &front() { return *begin(); }
	T &back() { return *(end() - 1); }
	// VCS: cMusicManager 0x18C430
	void _M_range_check(uint32 n) const
	{
		if (n >= size()) {
			puts("vector");
			abort();
		}
	}
	T &at(uint32 n)
	{
		_M_range_check(n);
		return (*this)[n];
	}
	void clear() { _M_finish = _M_start; }
	// STLport's version for types with an operator=
	iterator erase(iterator first, iterator last)
	{
		T *i = __copy_ptrs((const T *)last, (const T *)_M_finish, first, typename __type_traits<T>::is_trivial());
		_Destroy(i, _M_finish);
		_M_finish = i;
		return first;
	}
	// clear() of STLport (cUserTracks 0x1839D0); its own name because the other users are not checked with it
	void erase_all() { erase(begin(), end()); }
	~vector() { _Destroy(begin(), end()); }
	void _M_clear() { _M_end_of_storage.deallocate(_M_start, _M_end_of_storage._M_data - _M_start); }
	void _M_set(T *s, T *f, T *e)
	{
		_M_start = s;
		_M_finish = f;
		_M_end_of_storage._M_data = e;
	}
	uint32 capacity() const { return uint32(_M_end_of_storage._M_data - _M_start); }
	T *_M_allocate_and_copy(uint32 n, const T *first, const T *last)
	{
		T *result = _M_end_of_storage.allocate(n);
		__copy_trivial(first, last, result);
		return result;
	}
	void reserve(uint32 n); // a function in the original (0x472520 for pointers)
	void insert(iterator position, uint32 n, const T &x) { _M_fill_insert(position, n, x); }
	// a function in the original (0x47A4F0 for pointers)
	void _M_fill_insert(iterator position, uint32 n, const T &x);
	void _M_insert_overflow(T *position, const T &x, const __false_type &, uint32 fill_len, bool atend)
	{
		const uint32 old_size = size();
		const uint32 len = old_size + max(old_size, fill_len);
		T *new_start = _M_end_of_storage.allocate(len);
		T *new_finish = new_start;
		new_finish = uninitialized_copy(_M_start, position, new_start);
		if (fill_len == 1) {
			_Construct(new_finish, x);
			++new_finish;
		} else
			new_finish = uninitialized_fill_n(new_finish, fill_len, x);
		if (!atend)
			new_finish = uninitialized_copy(position, _M_finish, new_finish);
		// this order of the loads: CPedAttractorManager 0x333F08
		__destroy_aux(_M_start, _M_finish, typename __type_traits<T>::is_trivial());
		_M_clear();
		_M_set(new_start, new_finish, new_start + len);
	}
	void _M_insert_overflow(T *position, const T &x, const __true_type &, uint32 fill_len, bool atend)
	{
		const uint32 old_size = size();
		const uint32 len = old_size + max(old_size, fill_len);
		T *new_start = _M_end_of_storage.allocate(len);
		T *new_finish = fill_n(__copy_trivial(_M_start, position, new_start), fill_len, x);
		if (!atend)
			new_finish = __copy_trivial(position, _M_finish, new_finish);
		_M_clear();
		_M_set(new_start, new_finish, new_start + len);
	}
	//! FAKE: the same again for _M_fill_insert, only the statement with fill_n is divided: CStreaming::FixupAfterDefrag
	//! (push_back) and _M_fill_insert need different forms of it, STLport has one function
	void _M_insert_overflow_n(T *position, const T &x, uint32 fill_len, bool atend)
	{
		const uint32 old_size = size();
		const uint32 len = old_size + max(old_size, fill_len);
		T *new_start = _M_end_of_storage.allocate(len);
		T *new_finish = __copy_trivial(_M_start, position, new_start);
		new_finish = fill_n(new_finish, fill_len, x);
		if (!atend)
			new_finish = __copy_trivial(position, _M_finish, new_finish);
		_M_clear();
		_M_set(new_start, new_finish, new_start + len);
	}
	void push_back(const T &x = T())
	{
		if (_M_finish != _M_end_of_storage._M_data) {
			_Construct(_M_finish, x);
			++_M_finish;
		} else
			_M_insert_overflow(_M_finish, x, typename __type_traits<T>::is_trivial(), 1, true);
	}
	iterator erase(iterator position)
	{
		if (position + 1 != end())
			__copy_ptrs(
				(const T *)(position + 1), (const T *)_M_finish, position, typename __type_traits<T>::is_trivial());
		--_M_finish;
		_Destroy(_M_finish);
		return position;
	}
	void swap(vector &x)
	{
		_STL::swap(_M_start, x._M_start);
		_STL::swap(_M_finish, x._M_finish);
		_STL::swap(_M_end_of_storage, x._M_end_of_storage);
	}
};
template<class T> void
vector<T>::reserve(uint32 n)
{
	if (capacity() < n) {
		const uint32 old_size = size();
		T *tmp;
		if (_M_start) {
			tmp = _M_allocate_and_copy(n, _M_start, _M_finish);
			_M_clear();
		} else
			tmp = _M_end_of_storage.allocate(n);
		_M_set(tmp, tmp + old_size, tmp + n);
	}
}
// the form for types without a constructor and an operator= of their own; no other is used
template<class T> void
vector<T>::_M_fill_insert(iterator position, uint32 n, const T &x)
{
	if (n != 0) {
		if (uint32(_M_end_of_storage._M_data - _M_finish) >= n) {
			T x_copy = x;
			const uint32 elems_after = _M_finish - position;
			T *old_finish = _M_finish;
			if (elems_after > n) {
				__copy_trivial(_M_finish - n, _M_finish, _M_finish);
				_M_finish += n;
				__copy_backward_ptrs(position, old_finish - n, old_finish);
				fill(position, position + n, x_copy);
			} else {
				__uninitialized_fill_n(_M_finish, n - elems_after, x_copy, typename __type_traits<T>::is_trivial());
				_M_finish += n - elems_after;
				__copy_trivial(position, old_finish, _M_finish);
				_M_finish += elems_after;
				fill(position, old_finish, x_copy);
			}
		} else
			_M_insert_overflow_n(position, x, n, false);
	}
}
template<class T> inline void
swap(vector<T> &a, vector<T> &b)
{
	a.swap(b);
}
template<class T> inline bool
equal(const T *first1, const T *last1, const T *first2)
{
	for (; first1 != last1; ++first1, ++first2)
		if (!(*first1 == *first2))
			return false;
	return true;
}
template<class T> inline bool
operator==(const vector<T> &x, const vector<T> &y)
{
	return x.size() == y.size() && equal(x.begin(), x.end(), y.begin());
}

template<class A, class B> struct pair {
	A first;
	B second;
	pair() : first(A()), second(B()) {}
	pair(const A &a, const B &b) : first(a), second(b) {}
	template<class U, class V> pair(const pair<U, V> &p) : first(p.first), second(p.second) {}
	// written out as in STLport: member by member, not one block
	pair(const pair<A, B> &p) : first(p.first), second(p.second) {}
};
template<class A, class B> inline pair<A, B>
make_pair(const A &a, const B &b)
{
	return pair<A, B>(a, b);
}

// The hash table of STLport, as far as hash_set<T> for pointers needs it. Its members are functions of their own.
template<class T> struct _Hashtable_node {
	_Hashtable_node *_M_next;
	T _M_val;
};
template<class T> struct hash {
	uint32 operator()(uint32 x) const { return x; }
};
template<class A, class R> struct unary_function {
	typedef A argument_type;
	typedef R result_type;
};
template<class A, class B, class R> struct binary_function {
	typedef A first_argument_type;
	typedef B second_argument_type;
	typedef R result_type;
};
template<class T> struct _Identity : public unary_function<T, T> {
	const T &operator()(const T &x) const { return x; }
};
template<class T> struct equal_to : public binary_function<T, T, bool> {
	bool operator()(const T &a, const T &b) const { return a == b; }
};
template<class T> class hashtable;
template<class T> struct _Ht_iterator {
	typedef _Hashtable_node<T> _Node;
	_Node *_M_cur;
	hashtable<T> *_M_ht;
	_Ht_iterator() {}
	_Ht_iterator(_Node *n, hashtable<T> *tab) : _M_cur(n), _M_ht(tab) {}
	T &operator*() const { return _M_cur->_M_val; }
	bool operator==(const _Ht_iterator &x) const { return _M_cur == x._M_cur; }
	bool operator!=(const _Ht_iterator &x) const { return _M_cur != x._M_cur; }
	_Node *_M_skip_to_next();
	_Ht_iterator &operator++()
	{
		_Node *n = _M_cur->_M_next;
		_M_cur = n != 0 ? n : _M_skip_to_next();
		return *this;
	}
};
template<class T> struct less : public binary_function<T, T, bool> {
	bool operator()(const T &a, const T &b) const { return a < b; }
};
template<class T> less<T>
__less(T *)
{
	return less<T>();
}
template<class T, class V, class Compare, class Distance> T *
__lower_bound(T *first, T *last, const V &val, Compare comp, Distance *)
{
	Distance len = last - first;
	Distance half;
	while (len > 0) {
		half = len >> 1;
		T *middle = first;
		middle += half;
		if (comp(*middle, val)) {
			first = middle;
			++first;
			len = len - half - 1;
		} else
			len = half;
	}
	return first;
}
template<class T> struct _Stl_prime {
	static const uint32 _M_list[28];
}; // sizes of a hash table
template<class T> const uint32 _Stl_prime<T>::_M_list[28] = { // 0x4CD038
	53, 97, 193, 389, 769, 1543, 3079, 6151, 12289, 24593, 49157, 98317, 196613, 393241, 786433, 1572869, 3145739,
	6291469, 12582917, 25165843, 50331653, 100663319, 201326611, 402653189, 805306457, 1610612741, 3221225473u,
	4294967291u
};
typedef _Stl_prime<bool> _Stl_prime_type;
template<class T> class hashtable {
public:
	typedef _Hashtable_node<T> _Node;
	typedef _Ht_iterator<T> iterator;
	hash<T> _M_hash;
	equal_to<T> _M_equals;
	_Identity<T> _M_get_key;
	vector<_Node *> _M_buckets;
	_STL_alloc_proxy<uint32, _Node, allocator<_Node> > _M_num_elements;

	uint32 _M_next_size(uint32 n) const; // the next prime number
		// can go with the block for LCS_PC at the end of Streaming.cpp
	PC_ONLY(hashtable() : _M_num_elements(allocator<_Node>(), 0){})
	hashtable(uint32 n, const hash<T> &hf, const equal_to<T> &eql, const allocator<T> &a)
		: _M_hash(hf), _M_equals(eql), _M_get_key(_Identity<T>()), _M_buckets(allocator<_Node *>()),
		  _M_num_elements(allocator<_Node>(), 0)
	{
		_M_initialize_buckets(n);
	}
	void _M_initialize_buckets(uint32 n)
	{
		const uint32 n_buckets = _M_next_size(n);
		_M_buckets.reserve(n_buckets);
		_M_buckets.insert(_M_buckets.end(), n_buckets, (_Node *)0);
		_M_num_elements._M_data = 0;
	}
	uint32 bucket_count() const { return _M_buckets.size(); }
	template<class K> uint32 _M_bkt_num_key(const K &key, uint32 n) const { return _M_hash(key) % n; }
	uint32 _M_bkt_num(const T &obj, uint32 n) const { return _M_bkt_num_key(obj, n); }
	uint32 _M_bkt_num(const T &obj) const { return _M_bkt_num_key(obj, bucket_count()); }
	iterator end() { return iterator((_Node *)0, this); }
	iterator begin()
	{
		for (uint32 n = 0; n < _M_buckets.size(); ++n)
			if (_M_buckets[n])
				return iterator(_M_buckets[n], this);
		return end();
	}
	template<class K> iterator find(const K &key)
	{
		uint32 n = _M_bkt_num_key(key, bucket_count());
		_Node *first;
		for (first = _M_buckets[n]; first && !_M_equals(first->_M_val, key); first = first->_M_next) {}
		return iterator(first, this);
	}
	_Node *_M_new_node(const T &obj)
	{
		_Node *n = _M_num_elements.allocate(1);
		n->_M_next = 0;
		_Construct(&n->_M_val, obj);
		return n;
	}
	void _M_delete_node(_Node *n) { _M_num_elements.deallocate(n, 1); }
	pair<iterator, bool> insert_unique_noresize(const T &obj);
	pair<iterator, bool> insert_unique(const T &obj)
	{
		resize(_M_num_elements._M_data + 1);
		return insert_unique_noresize(obj);
	}
	template<class I> void insert_unique(I first, I last)
	{
		uint32 n = last - first;
		resize(_M_num_elements._M_data + n);
		for (; n > 0; --n, ++first)
			insert_unique_noresize(*first);
	}
	void erase(const iterator &it);
	void resize(uint32 hint);
};
template<class T> _Hashtable_node<T> *
_Ht_iterator<T>::_M_skip_to_next()
{
	uint32 bucket = _M_ht->_M_bkt_num(_M_cur->_M_val);
	uint32 h_sz = _M_ht->bucket_count();
	_Node *i = 0;
	while (i == 0 && ++bucket < h_sz)
		i = _M_ht->_M_buckets[bucket];
	return i;
}
template<class T> pair<_Ht_iterator<T>, bool>
hashtable<T>::insert_unique_noresize(const T &obj)
{
	const uint32 n = _M_bkt_num(obj);
	_Node *first = _M_buckets[n];
	for (_Node *cur = first; cur; cur = cur->_M_next)
		if (_M_equals(cur->_M_val, obj))
			return pair<iterator, bool>(iterator(cur, this), false);
	_Node *tmp = _M_new_node(obj);
	tmp->_M_next = first;
	_M_buckets[n] = tmp;
	++_M_num_elements._M_data;
	return pair<iterator, bool>(iterator(tmp, this), true);
}
template<class T> void
hashtable<T>::erase(const iterator &it)
{
	_Node *p = it._M_cur;
	if (p) {
		const uint32 n = _M_bkt_num(p->_M_val);
		_Node *cur = _M_buckets[n];
		if (cur == p) {
			_M_buckets[n] = cur->_M_next;
			_M_delete_node(cur);
			--_M_num_elements._M_data;
		} else {
			_Node *next = cur->_M_next;
			while (next) {
				if (next == p) {
					cur->_M_next = next->_M_next;
					_M_delete_node(next);
					--_M_num_elements._M_data;
					break;
				} else {
					cur = next;
					next = cur->_M_next;
				}
			}
		}
	}
}
template<class T> uint32
hashtable<T>::_M_next_size(uint32 n) const
{
	const uint32 *first = (const uint32 *)_Stl_prime_type::_M_list;
	const uint32 *last = (const uint32 *)_Stl_prime_type::_M_list + 28;
	const uint32 *pos = __lower_bound(first, last, n, __less((uint32 *)0), (int32 *)0);
	return pos == last ? *(last - 1) : *pos;
}
template<class T> void
hashtable<T>::resize(uint32 hint)
{
	const uint32 old_n = bucket_count();
	if (hint > old_n) {
		const uint32 n = _M_next_size(hint);
		if (n > old_n) {
			vector<_Node *> tmp(n, (_Node *)0, _M_buckets.get_allocator());
			for (uint32 bucket = 0; bucket < old_n; ++bucket) {
				_Node *first = _M_buckets[bucket];
				while (first) {
					uint32 new_bucket = _M_bkt_num(first->_M_val, n);
					_M_buckets[bucket] = first->_M_next;
					first->_M_next = tmp[new_bucket];
					tmp[new_bucket] = first;
					first = _M_buckets[bucket];
				}
			}
			_M_buckets.swap(tmp);
		}
	}
}
template<class T> class hash_set {
public:
	typedef hashtable<T> _Ht;
	typedef _Ht_iterator<T> iterator;
	_Ht _M_ht;
	hash_set() : _M_ht(100, hash<T>(), equal_to<T>(), allocator<T>()) {}
	iterator begin() { return _M_ht.begin(); }
	iterator end() { return _M_ht.end(); }
	pair<iterator, bool> insert(const T &obj)
	{
		pair<iterator, bool> p = _M_ht.insert_unique(obj);
		return pair<iterator, bool>(p.first, p.second);
	}
	template<class I> void insert(I first, I last) { _M_ht.insert_unique(first, last); }
	template<class K> iterator find(const K &key) { return _M_ht.find(key); }
	void erase(iterator it) { _M_ht.erase(it); }
};
}
namespace _STL { // sort (0x2048B8-0x205250 in WorldStream.cpp): introsort with heap sort when it goes too deep
template<class T> inline const T &
__median(const T &a, const T &b, const T &c, less<T> comp)
{
	if (comp(a, b)) {
		if (comp(b, c))
			return b;
		else if (comp(a, c))
			return c;
		else
			return a;
	} else if (comp(a, c))
		return a;
	else if (comp(b, c))
		return c;
	else
		return b;
}
template<class T, class Compare> void
__adjust_heap(T *first, int32 hole, int32 len, T val, Compare comp)
{
	int32 top = hole;
	int32 second = 2 * hole + 2;
	while (second < len) {
		if (comp(first[second], first[second - 1]))
			second--;
		first[hole] = first[second];
		hole = second;
		second = 2 * (second + 1);
	}
	if (second == len) {
		first[hole] = first[second - 1];
		hole = second - 1;
	}
	__push_heap(first, hole, top, val, comp);
}
template<class T, class Compare> inline void
__push_heap(T *first, int32 hole, int32 top, T val, Compare comp)
{
	int32 parent = (hole - 1) / 2;
	while (hole > top && comp(first[parent], val)) {
		first[hole] = first[parent];
		hole = parent;
		parent = (hole - 1) / 2;
	}
	first[hole] = val;
}
template<class T, class Compare> void
__make_heap(T *first, T *last, Compare comp)
{
	if (last - first < 2)
		return;
	int32 len = last - first;
	int32 parent = (len - 2) / 2;
	while (true) {
		__adjust_heap(first, parent, len, T(*(first + parent)), comp);
		if (parent == 0)
			return;
		parent--;
	}
}
template<class T, class Compare> inline void
__pop_heap(T *first, T *last, T *result, T val, Compare comp, int32 *)
{
	*result = *first;
	__adjust_heap(first, 0, int32(last - first), val, comp);
}
template<class T, class Compare> void
__pop_heap_aux(T *first, T *last, Compare comp)
{
	__pop_heap(first, last - 1, last - 1, T(*(last - 1)), comp, (int32 *)0);
}
template<class T, class Compare> inline void
pop_heap(T *first, T *last, Compare comp)
{
	__pop_heap_aux(first, last, comp);
}
template<class T, class Compare> inline void
make_heap(T *first, T *last, Compare comp)
{
	__make_heap(first, last, comp);
}
template<class T, class Compare> inline void
sort_heap(T *first, T *last, Compare comp)
{
	while (last - first > 1)
		pop_heap(first, last--, comp);
}
template<class T, class Compare> void
__partial_sort(T *first, T *middle, T *last, T *, Compare comp)
{
	make_heap(first, middle, comp);
	for (T *i = middle; i < last; ++i)
		if (comp(*i, *first))
			__pop_heap(first, middle, i, T(*i), comp, (int32 *)0);
	sort_heap(first, middle, comp);
}
template<class T, class Compare> void
partial_sort(T *first, T *middle, T *last, Compare comp)
{
	__partial_sort(first, middle, last, (T *)0, comp);
}
template<class T, class Compare> T *
__unguarded_partition(T *first, T *last, T pivot, Compare comp)
{
	while (true) {
		while (comp(*first, pivot))
			++first;
		--last;
		while (comp(pivot, *last))
			--last;
		if (!(first < last))
			return first;
		swap(*first, *last);
		++first;
	}
}
template<class T, class Size, class Compare> void
__introsort_loop(T *first, T *last, T *, Size depth, Compare comp)
{
	while (last - first > 16) {
		if (depth == 0) {
			partial_sort(first, last, last, comp);
			return;
		}
		--depth;
		T *cut = __unguarded_partition(
			first, last, T(__median(*first, *(first + (last - first) / 2), *(last - 1), comp)), comp);
		__introsort_loop(cut, last, (T *)0, depth, comp);
		last = cut;
	}
}
template<class T, class Compare> void
__unguarded_linear_insert(T *last, T val, Compare comp)
{
	T *next = last;
	--next;
	while (comp(val, *next)) {
		*last = *next;
		last = next;
		--next;
	}
	*last = val;
}
template<class T> inline T *
__copy_backward(T *first, T *last, T *result)
{
	for (int32 n = last - first; n > 0; --n)
		*--result = *--last;
	return result;
}
template<class T, class Compare> inline void
__linear_insert(T *first, T *last, T val, Compare comp)
{
	if (comp(val, *first)) {
		__copy_backward(first, last, last + 1);
		*first = val;
	} else
		__unguarded_linear_insert(last, val, comp);
}
template<class T, class Compare> void
__insertion_sort(T *first, T *last, Compare comp)
{
	if (first == last)
		return;
	for (T *i = first + 1; i != last; ++i)
		__linear_insert(first, i, T(*i), comp);
}
template<class T, class Compare> void
__unguarded_insertion_sort_aux(T *first, T *last, T *, Compare comp)
{
	for (T *i = first; i != last; ++i)
		__unguarded_linear_insert(i, T(*i), comp);
}
template<class T, class Compare> void
__final_insertion_sort(T *first, T *last, Compare comp)
{
	if (last - first > 16) {
		__insertion_sort(first, first + 16, comp);
		__unguarded_insertion_sort_aux(first + 16, last, (T *)0, comp);
	} else
		__insertion_sort(first, last, comp);
}
template<class Size> inline Size
__lg(Size n)
{
	Size k;
	for (k = 0; n != 1; n >>= 1)
		++k;
	return k;
}
template<class T> void
sort(T *first, T *last)
{
	if (first != last) {
		__introsort_loop(first, last, (T *)0, __lg(last - first) * 2, __less((T *)0));
		__final_insertion_sort(first, last, __less((T *)0));
	}
}
}

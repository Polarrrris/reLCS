// Single linked list whose elements are derived from its node; names ours (only the offsets are proven:
// CTheScripts::mCoronas and its users)
#pragma once
#include "types.h"
template<class T> struct cSListNode {
	int32 unk_0;
	T *next;
};
template<class T> class cSList {
public:
	class iterator {
	public:
		int32 unk_0;
		T *node; // 4
		iterator(T *n) : node(n) {}
		iterator &operator++()
		{
			node = node->next;
			return *this;
		}
		bool operator!=(const iterator &other) const { return node != other.node; }
		T *operator->() const { return node; }
		T *operator*() const { return node; }
	};
	int32 unk_0;
	T *first; // 4
	cSList() { first = nil; }
	iterator begin() { return iterator(first); }
	iterator end() { return iterator(nil); }
	void Insert(T *node)
	{
		node->next = first;
		first = node;
	}
	void Remove(T *node); // 0x250630
};
template<class T> void
cSList<T>::Remove(T *node)
{
	if (first == node) {
		first = node->next;
		return;
	}
	T *next = node->next;
	T *p;
	for (p = first; p; p = p->next) {
		if (p->next == node)
			break;
	}
	p->next = next;  //! @bug the original does not ask whether it was found
}

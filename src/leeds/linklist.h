// Sorted lists of the renderer. The functions are not inline in the original (0x2CCFB0, 0x2D7CF8), so they stand
// outside the classes
#pragma once
#include "types.h"
template<class T> struct CLink {
	T item;  // 0x0
	CLink<T> *prev; // 0x8
	CLink<T> *next; // 0xC
	void Insert(CLink<T> *link);
	void Remove();
};
template<class T> struct CLinkList {
	CLink<T> head, tail;  // 0x00
	CLink<T> freeHead, freeTail; // 0x20
	CLink<T> *links;  // 0x40
	CLinkList() { links = nil; }
	void Init(int32 n);
	void Clear();
	CLink<T> *Insert(const T &item);
	CLink<T> *InsertSorted(const T &item);
	void Remove(CLink<T> *link);
};
template<class T> void
CLink<T>::Insert(CLink<T> *link)
{
	link->next = next;
	next->prev = link;
	link->prev = this;
	next = link;
}
template<class T> void
CLinkList<T>::Init(int32 n)
{
	links = new CLink<T>[n];
	head.next = &tail;
	tail.prev = &head;
	freeHead.next = &freeTail;
	freeTail.prev = &freeHead;
	while (n--)
		freeHead.Insert(&links[n]);
}
template<class T> void
CLink<T>::Remove()
{
	next->prev = prev;
	prev->next = next;
}
template<class T> void
CLinkList<T>::Remove(CLink<T> *link)
{
	link->Remove();
	freeHead.Insert(link);
}
template<class T> void
CLinkList<T>::Clear()
{
	while (head.next != &tail)
		Remove(head.next);
}
template<class T> CLink<T> *
CLinkList<T>::InsertSorted(const T &item)
{
	CLink<T> *sort;
	for (sort = head.next; sort != &tail; sort = sort->next)
		if (sort->item >= item)
			break;
	CLink<T> *node = freeHead.next;
	if (node != &freeTail) {
		node->item = item;
		node->Remove();
		sort->prev->Insert(node);
		return node;
	}
	return nil;
}
template<class T> CLink<T> *
CLinkList<T>::Insert(const T &item)
{
	CLink<T> *node = freeHead.next;
	if (node != &freeTail) {
		node->item = item;
		node->Remove();
		head.Insert(node);
		return node;
	}
	return nil;
}

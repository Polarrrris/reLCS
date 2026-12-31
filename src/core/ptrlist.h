// Linked lists of the sectors
#pragma once
#include "types.h"
class CPtrNode {
public:
	void *item;  // 0x0
	CPtrNode *prev;  // 0x4
	CPtrNode *next;  // 0x8
	CPtrNode(void *data) { item = data; }
	~CPtrNode() {}  // the list code checks for nil before operator delete
	void *operator new(size_t);
	void operator delete(void *p);
};

class CPtrList {
public: // size 0x4 ok
	CPtrNode *first; // 0x0 ok
	CPtrList() { first = nil; }
	void InsertNode(CPtrNode *node)
	{
		node->prev = nil;
		node->next = first;
		if (first)
			first->prev = node;
		first = node;
	}
	CPtrNode *InsertItem(void *item)
	{
		CPtrNode *node = new CPtrNode(item);
		InsertNode(node);
		return node;
	}
	void RemoveNode(CPtrNode *node)
	{
		if (first == node)
			first = node->next;
		if (node->prev)
			node->prev->next = node->next;
		if (node->next)
			node->next->prev = node->prev;
	}
	void DeleteNode(CPtrNode *node)
	{
		RemoveNode(node);
		delete node;
	}
	void RemoveItem(void *item)
	{
		CPtrNode *node = first;
		while (node) {
			if (node->item == item) {
				CPtrNode *found = node;
				node = node->next;
				DeleteNode(found);
			} else
				node = node->next;
		}
	}
};

class CSector;
class CEntryInfoNode {
public:
	CPtrList *list;
	CPtrNode *listnode;
	CSector *sector;
	CEntryInfoNode *prev, *next;
	void *operator new(size_t size);
	void operator delete(void *p);
};
class CEntryInfoList {
public:
	CEntryInfoNode *first;
	CEntryInfoList() { first = 0; }
	~CEntryInfoList() { Flush(); }
	void Flush();
	CEntryInfoNode *InsertNode(CEntryInfoNode *node)
	{
		node->prev = 0;
		node->next = first;
		if (first)
			first->prev = node;
		first = node;
		return node;
	}
	CEntryInfoNode *InsertItem(CPtrList *list, CPtrNode *listnode, CSector *sect)
	{
		CEntryInfoNode *node = new CEntryInfoNode;
		node->list = list;
		node->listnode = listnode;
		node->sector = sect;
		return InsertNode(node);
	}
	void RemoveNode(CEntryInfoNode *node)
	{
		if (first == node)
			first = node->next;
		if (node->prev)
			node->prev->next = node->next;
		if (node->next)
			node->next->prev = node->prev;
	}
	void DeleteNode(CEntryInfoNode *node)
	{
		RemoveNode(node);
		delete node;
	}
};

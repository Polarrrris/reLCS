// DiscObjects.cpp : see DiscObjects.h
#ifdef LCS_64
#include "DiscObjects.h"
#include "native.h"
#include "heap.h"
#include <stdlib.h>
#include <string.h>
extern uint8 gProgramEnd[];
void PlatformFail(const char *format, ...) __attribute__((noreturn));
void PlatformLog(const char *format, ...);
namespace base {
uint32 CalcHashKey(const char *name);
const void *GetChunkClassTable(uint32 hash);
}

enum {
	DISC_START = 1
}; // address of the beginning of the game's heap: odd, so that no address is 0. Static data lies before it: negative
uint32
cDiscObjects::Address(const void *p)
{
	return (uint32)((const uint8 *)p - gProgramEnd) + DISC_START;
}
const uint8 *
FromDisc(uint32 address)
{
	return address ? gProgramEnd + (int32)(address - DISC_START) : nil;
}

void *
cDiscObjects::CopyChunk(const void *chunk)
{
	uint32 size = ((const base::sChunkHeader *)chunk)->fileSize;
	void *copy = cMainMemoryManager::Instance()->Allocate(size);
	memcpy(copy, chunk, size);
	base::cRelocatableChunk(((const base::sChunkHeader *)chunk)->ident).Fixup(copy);
	return copy;
}

static inline uint32
Get(const uint8 *p)
{
	uint32 v;
	memcpy(&v, p, 4);
	return v;
}
static uint32
DiscSize(int32 type)
{
	return type == DISC_POINTERS ? 4 : gDiscTypes[type].discSize;
}
static uint32
NativeSize(int32 type)
{
	return type == DISC_POINTERS ? sizeof(void *) : gDiscTypes[type].nativeSize;
}

cDiscObjects::cDiscObjects(void *chunk, const char *name)
	: m_name(name), m_data((uint8 *)chunk), m_memory(nil), m_free(nil), m_end(nil)
{
	Start(*(const base::sChunkHeader *)chunk);
}
cDiscObjects::cDiscObjects(const base::sChunkHeader &header, void *data, const char *name)
	: m_name(name), m_data((uint8 *)data - sizeof(base::sChunkHeader)), m_memory(nil), m_free(nil), m_end(nil)
{
	Start(header);
}

void
cDiscObjects::Start(const base::sChunkHeader &header)
{
	m_size = header.relocTab; // the data end there
	m_isPointer.resize(m_size / 4 + 1);
	m_used.resize(m_size / 4 + 1);
	const uint32 *relocs = (const uint32 *)(m_data + header.relocTab);
	for (uint32 i = 0; i < header.numRelocs; i++) {
		if (relocs[i] >= m_size || relocs[i] & 3)
			PlatformFail("%s: pointer at %x", m_name, relocs[i]);
		m_isPointer[relocs[i] / 4] = true;
	}
}

cDiscObjects::~cDiscObjects() { FreeMemory(m_memory); }
void *
cDiscObjects::TakeMemory()
{
	void *memory = m_memory;
	m_memory = nil;
	return memory;
}
void
cDiscObjects::FreeMemory(void *memory)
{
	while (memory) {
		void *next = *(void **)memory;
		free(memory);
		memory = next;
	}
}

uint8 *
cDiscObjects::Allocate(uint32 size)
{
	size = (size + 15) & ~15;
	if ((uintptr)(m_end - m_free) < size) {
		uint32 block = size > 0x4000 ? size : 0x4000;
		uint8 *p = (uint8 *)calloc(1, block + 16); // the blocks are a list
		if (p == nil)
			PlatformFail("%s: no memory", m_name);
		*(void **)p = m_memory;
		m_memory = p;
		m_free = p + 16;
		m_end = m_free + block;
	}
	uint8 *p = m_free;
	m_free += size;
	return p;
}

const cDiscObjects::sArray *
cDiscObjects::Find(uint32 address) const
{
	std::map<uint32, sArray>::const_iterator it = m_arrays.upper_bound(address);
	if (it == m_arrays.begin())
		return nil;
	--it;
	return address - it->second.address < it->second.size ? &it->second : nil;
}

void
cDiscObjects::Copy(const uint8 *from, uint8 *to, const sDiscType &type)
{
	for (const sDiscMember *m = type.members; m != type.members + type.numMembers; m++)
		switch (m->kind) {
		case DISC_BYTES: memcpy(to + m->native, from + m->disc, m->num); break;
		case DISC_NUMBER:
			for (int32 i = 0; i < m->num; i++) {
				uint64 v = Get(from + m->disc + i * 4);
				memcpy(to + m->native + i * 8, &v, 8);
			}
			break;
		case DISC_STRUCT:
			for (int32 i = 0; i < m->num; i++)
				Copy(from + m->disc + i * DiscSize(m->type), to + m->native + i * NativeSize(m->type),
					gDiscTypes[m->type]);
			break;
		}
}

// Which class of model infos: the file has the hash of the name where the pointer to the virtual table was
int32
cDiscObjects::ClassOf(uint32 address)
{
	static std::map<uint32, int32> classes;
	if (classes.empty())
		for (int32 i = 0; i < DISC_NUM_TYPES; i++)
			classes[base::CalcHashKey(gDiscTypes[i].name)] = i;
#ifndef GTA_VCS
	std::map<uint32, int32>::const_iterator it = classes.find(Get(FromDisc(address) + 0x20));
#else /* GTA_VCS */
	std::map<uint32, int32>::const_iterator it = classes.find(Get(FromDisc(address) + 0x24));
#endif /* GTA_VCS */
	if (it == classes.end())
		PlatformFail("%s: no class for the model info at %x", m_name, address - Address(m_data));
	return it->second;
}

void *
cDiscObjects::Array(uint32 address, eDiscType type, int32 num, eDiscType element)
{
	if (address == 0 || num < 0)
		return nil;
	if (num == 0) { // nothing in it, but there may be pointers to its beginning and end, which have to be the same
		void *&end = m_ends[std::make_pair(address, (int32)type)];
		if (end == nil)
			end = Allocate(1);
		return end;
	}
	uint32 offset = address - Address(m_data), size = num * DiscSize(type);
	if (offset >= m_size || size > m_size - offset)
		PlatformFail("%s: %d of type %d at %x lie outside", m_name, num, type, offset);
	std::map<uint32, sArray>::const_iterator next = m_arrays.lower_bound(address);
	if (next != m_arrays.end() && next->second.address < address + size || Find(address)) {
		const sArray *a = Find(address);
		if (a && a->address == address && a->type == type && a->num == num)
			return a->native;
		PlatformFail("%s: %d of type %s at %x: something else is there already", m_name, num,
			type >= 0 ? gDiscTypes[type].name : "pointer", offset);
	}
	sArray a = { address, size, Allocate(num * NativeSize(type)), (int16)type, (int16)element, num };
	m_arrays[address] = a;
	m_ends[std::make_pair(address + size, (int32)type)] = a.native + num * NativeSize(type);
	m_queue.push_back(address);
	if (type != DISC_POINTERS)
		for (int32 i = 0; i < num; i++)
			Copy(FromDisc(address) + i * DiscSize(type), a.native + i * NativeSize(type), gDiscTypes[type]);
	return a.native;
}

// a member of a type: disc -> native (back: the other way), through the structures in it
static int32
Place(const sDiscType &type, uint32 offset, bool back)
{
	for (const sDiscMember *m = type.members; m != type.members + type.numMembers; m++) {
		uint32 from = back ? m->native : m->disc, to = back ? m->disc : m->native, a = 1, b = 1;
		if (m->kind == DISC_NUMBER || m->kind == DISC_POINTER) {
			a = back ? 8 : 4;
			b = back ? 4 : 8;
		}
		if (m->kind == DISC_STRUCT) {
			a = back ? NativeSize(m->type) : DiscSize(m->type);
			b = back ? DiscSize(m->type) : NativeSize(m->type);
		}
		if (offset < from || offset >= from + m->num * a || m->kind == DISC_VTABLE)
			continue;
		uint32 i = (offset - from) / a, rest = (offset - from) % a;
		if (m->kind == DISC_STRUCT) {
			int32 p = Place(gDiscTypes[m->type], rest, back);
			return p < 0 ? p : to + i * b + p;
		}
		return rest ? -1 : to + i * b;
	}
	return -1;
}

void *
cDiscObjects::Inside(const sArray &array, uint32 address)
{
	uint32 size = DiscSize(array.type), i = (address - array.address) / size, rest = (address - array.address) % size;
	uint8 *element = array.native + i * NativeSize(array.type);
	if (rest == 0)
		return element;
	int32 p = array.type == DISC_POINTERS ? -1 : Place(gDiscTypes[array.type], rest, false);
	if (p < 0)
		PlatformFail("%s: pointer to %x, %x behind the beginning of a %s", m_name, address - Address(m_data), rest,
			array.type >= 0 ? gDiscTypes[array.type].name : "pointer");
	return element + p;
}

uint32
cDiscObjects::At(const void *pointer) const
{
	const uint8 *p = (const uint8 *)pointer;
	for (std::map<uint32, sArray>::const_iterator it = m_arrays.begin(); it != m_arrays.end(); ++it) {
		const sArray &a = it->second;
		uint32 size = NativeSize(a.type);
		if (p < a.native || p >= a.native + a.num * size)
			continue;
		uint32 i = (p - a.native) / size, rest = (p - a.native) % size;
		int32 place = a.type == DISC_POINTERS ? 0 : Place(gDiscTypes[a.type], rest, true);
		uint32 at = a.address + i * DiscSize(a.type) + place;
		if (place < 0)
			break;
		return m_isPointer[(at - Address(m_data)) / 4] ? Get(FromDisc(at)) : 0;
	}
	PlatformFail("%s: At() with a pointer that is in no object", m_name);
}

void *
cDiscObjects::Pointer(const uint8 *at, int32 type)
{
	uint32 value = Get(at), word = (at - m_data) / 4;
	if (!m_isPointer[word])
		return (void *)(intptr)(int32)value; // 0, -1 or a number in the place of a pointer
	m_used[word] = true;
	const sArray *a = Find(value);
	if (type == DISC_sInstance &&
		!(a &&
			a->type == type)) { // sSector::passes; anywhere else the next object of the type may begin where one ends
		std::map<std::pair<uint32, int32>, void *>::const_iterator end = m_ends.find(std::make_pair(value, type));
		if (end != m_ends.end())
			return end->second;
	}
	if (a) {
		if (type == DISC_RAW &&
			(value - a->address) %
				DiscSize(
					a->type)) // something without a type of its own in the middle of an array: is the array too long?
			if (getenv(GAME_ENV "CHECKDISC"))
				PlatformLog("%s: pointer at %x to %x, %x behind the start of %d %s\n", m_name, word * 4,
					value - Address(m_data), value - a->address, a->num,
					a->type >= 0 ? gDiscTypes[a->type].name : "pointers");
		return Inside(*a, value);
	}
	if (type == DISC_RAW)
		return (void *)FromDisc(value);
	if (type == DISC_POINTERS)
		PlatformFail("%s: %x (from %x) is an array of pointers, how many?", m_name, value - Address(m_data), word * 4);
	return Array(value, type == DISC_MODEL ? (eDiscType)ClassOf(value) : (eDiscType)type, 1);
}

void
cDiscObjects::Pointers(const uint8 *from, uint8 *to, const sDiscType &type)
{
	for (const sDiscMember *m = type.members; m != type.members + type.numMembers; m++)
		switch (m->kind) {
		case DISC_POINTER:
			for (int32 i = 0; i < m->num; i++) {
				void *p = Pointer(from + m->disc + i * 4, m->type);
				memcpy(to + m->native + i * sizeof(p), &p, sizeof(p));
			}
			break;
		case DISC_VTABLE: {
			uint32 hash = Get(from + m->disc);
			const void *table = hash ? base::GetChunkClassTable(hash) : nil; // 0: a free place in a pool
			memcpy(to + m->native, &table, sizeof(table));
			break;
		}
		case DISC_STRUCT:
			for (int32 i = 0; i < m->num; i++)
				Pointers(from + m->disc + i * DiscSize(m->type), to + m->native + i * NativeSize(m->type),
					gDiscTypes[m->type]);
			break;
		}
}

void
cDiscObjects::Finish()
{
	while (!m_queue.empty()) {
		const sArray a = m_arrays[m_queue.back()];
		m_queue.pop_back();
		const uint8 *from = FromDisc(a.address);
		for (int32 i = 0; i < a.num; i++)
			if (a.type == DISC_POINTERS)
				((void **)a.native)[i] = Pointer(from + i * 4, a.element);
			else
				Pointers(from + i * DiscSize(a.type), a.native + i * NativeSize(a.type), gDiscTypes[a.type]);
	}
}

int32
cDiscObjects::NumUnused(bool print)
{
	static const bool check = getenv(GAME_ENV "CHECKDISC") != nil; // for tests
	if (!check)
		return 0;
	int32 n = 0;
	for (uint32 i = 0; i < m_isPointer.size(); i++)
		if (m_isPointer[i] && !m_used[i]) {
			if (print && n < 4000) {
				uint32 at = Address(m_data) + i * 4;
				std::map<uint32, sArray>::const_iterator it = m_arrays.upper_bound(at);
				const sArray *before = it == m_arrays.begin() ? nil : &(--it)->second;
				PlatformLog("%s: pointer at %x to %x is not used; %x behind the start of %d %s\n", m_name, i * 4,
					Get(m_data + i * 4) - Address(m_data), before ? at - before->address : 0, before ? before->num : 0,
					before == nil           ? "nothing"
						: before->type >= 0 ? gDiscTypes[before->type].name
											: "pointers");
			}
			n++;
		}
	if (print && n)
		PlatformLog("%s: %d pointers not used\n", m_name, n);
	return n;
}
#endif

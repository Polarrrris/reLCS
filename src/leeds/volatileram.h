// The volatile memory of the PSP: on the PS2 only the lock and the calls to its users are left
#pragma once
#include "volatilestate.h"
#include "heap.h"
#include "stl.h"
// Something that is called when the volatile memory is taken or given back; counts its references. Names ours.
class cVolatileCallback {
public:
	int32 m_refs;
	cVolatileCallback() : m_refs(0) {}
	virtual void operator()(eVolatileCallbackState state) = 0;
};
template<class T> class cVolatileMemberCallback : public cVolatileCallback {
public:
	void (T::*m_function)(eVolatileCallbackState);
	T *m_object;
	cVolatileMemberCallback(void (T::*function)(eVolatileCallbackState), T *object);
	void operator()(eVolatileCallbackState state) { (m_object->*m_function)(state); }
};
template<class T> cVolatileMemberCallback<T>::cVolatileMemberCallback(
	void (T::*function)(eVolatileCallbackState), T *object)
	: m_function(function), m_object(object)
{
}
template<class T> inline cVolatileCallback *
MakeVolatileCallback(void (T::*function)(eVolatileCallbackState), T *object)
{
	return new cVolatileMemberCallback<T>(function, object);
}
template<class T> inline cVolatileCallback *
MakeVolatileCallback2(void (T::*function)(eVolatileCallbackState), T *object)
{
	return MakeVolatileCallback(function, object);
}
class cVolatileFunctionCallback : public cVolatileCallback {
public: // the same with a plain function (fonts, water)
	void (*m_function)(eVolatileCallbackState); // 0x8
	cVolatileFunctionCallback(void (*function)(eVolatileCallbackState)) : m_function(function) {}
	void operator()(eVolatileCallbackState state) { m_function(state); }
};
inline cVolatileCallback *
MakeVolatileCallback(void (*function)(eVolatileCallbackState))
{
	return new cVolatileFunctionCallback(function);
}
class cVolatileCallbackRef {
public:
	cVolatileCallback *m_callback;
	cVolatileCallbackRef(cVolatileCallback *callback) : m_callback(callback)
	{
		if (m_callback)
			m_callback->m_refs++;
	}
	cVolatileCallbackRef(const cVolatileCallbackRef &other) : m_callback(other.m_callback)
	{
		if (m_callback)
			m_callback->m_refs++;
	}
	~cVolatileCallbackRef()
	{
		cVolatileCallback *callback = m_callback;
		if (callback && --callback->m_refs == 0)
			delete callback;
	}
};
namespace _STL {
template<> struct __type_traits<cVolatileCallbackRef> {
	typedef __false_type is_trivial;
};
}
class cVolatileRam : public base::cMemoryManager {
public:
	bool m_lockWanted; // 0x12C, name ours: CGame::Process locks when it is set
	bool m_locked; // 0x130
	bool m_unlockWanted; // 0x134, name ours
	_STL::vector<cVolatileCallbackRef> m_callbacks; // 0x138
	cVolatileRam();
	void Lock(bool);
	void Unlock(bool);
	static cVolatileRam msInstance;
	void AddCallback(const cVolatileCallbackRef &callback)
	{
		m_callbacks.push_back(callback);
		if (m_locked)
			(*callback.m_callback)(VOLATILE_SUSPEND);
	} // name ours
	int32 IsLocked(); // 0x205558, name ours
	bool IsLockWanted(); // 0x346628 (behind the menu functions), name ours
};

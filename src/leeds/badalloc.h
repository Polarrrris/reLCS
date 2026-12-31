// The start of STLport's <new>. tools/compare.py includes it in every C++ file before the first line: in the original
// the constants of all of them begin with this string. The build doesn't need it
#pragma once
class exception {
public:
	exception() {}
	virtual ~exception();
	virtual const char *what() const;
};
class bad_alloc : public exception {
public:
	bad_alloc() {}
	~bad_alloc() {}
	const char *what() const { return "bad_alloc"; }
};

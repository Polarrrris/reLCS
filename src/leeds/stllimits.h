// The part of STLport's <limits> that leaves something in the program: the number of bits of each type of integer. The
// constants of 87 files end with these numbers
#pragma once
template<class T, int bits> class IntegerLimits {
public:
	static const int digits;
};
template<class T, int bits> const int IntegerLimits<T, bits>::digits = bits;
inline int
AllLimits() // ours, instead of the class numeric_limits: the compiler writes only what is mentioned
{
	return IntegerLimits<bool, 1>::digits + IntegerLimits<char, 7>::digits + IntegerLimits<signed char, 7>::digits +
		IntegerLimits<unsigned char, 8>::digits + IntegerLimits<wchar_t, 32>::digits +
		IntegerLimits<short, 15>::digits + IntegerLimits<unsigned short, 16>::digits + IntegerLimits<int, 31>::digits +
		IntegerLimits<unsigned int, 32>::digits + IntegerLimits<long, 63>::digits +
		IntegerLimits<unsigned long, 64>::digits;
}

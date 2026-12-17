#pragma once
#include <bits/stdc++.h>

#if __has_include(<boost/multiprecision/cpp_int.hpp>)
#include <boost/multiprecision/cpp_int.hpp>

namespace koma {

/** 任意精度の符号付き整数。boost::multiprecision::cpp_int と同じ操作・入出力を使える。 */
using cpp_int = boost::multiprecision::cpp_int;

/** Boost が利用できるときに使える cpp_int の別名。 */
using bigint = cpp_int;

}
#endif

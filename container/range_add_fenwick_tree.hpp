#pragma once
#include "fenwick_tree.hpp"
#include <bits/stdc++.h>

namespace koma {

/**
半開区間への一括加算と、指定した1要素の値の取得ができる。
T は FenwickTree が対応する整数型または modint など。既定は long long。
整数型の演算は型のビット数を w として 2^w を法として扱う。

コンストラクタ:
`range_add_fenwick_tree<T>()`: 要素数0で構築する。
`range_add_fenwick_tree<T>(int n)`: n >= 0。n 要素を0で初期化する。O(n)。
`range_add_fenwick_tree<T>(const std::vector<T>& v)`: v の各要素で初期化する。
要素数は INT_MAX 以下。O(n)。

関数:
`add(l, r, x)`: 0 <= l <= r <= size() の半開区間 [l, r) に x を加算する。
空区間は何もしない。O(log(n+1))。
`get(p)`: 0 <= p < size() の要素の値を取得する。O(log(n+1))。
`size()`: 要素数を返す。O(1)。

使用例:
```cpp
koma::range_add_fenwick_tree<> fw(5);
fw.add(1, 4, 3);
fw.add(2, 5, 2);
auto x = fw.get(2); // 5
auto y = fw.get(4); // 2
```
*/
template <class T = long long>
class range_add_fenwick_tree {
	using U = typename detail::FenwickStorage<T>::type;
	FenwickTree<T> bit_;

	static std::vector<T> differences(std::vector<T> v) {
		for(std::size_t i = v.size(); i > 1; --i)
			v[i - 1] = T(U(v[i - 1]) - U(v[i - 2]));
		return v;
	}

  public:
	/** 要素数0で構築する。 */
	range_add_fenwick_tree() = default;

	/** n >= 0 の n 要素を0で初期化する。O(n)。 */
	explicit range_add_fenwick_tree(int n) : bit_(n) {}

	/** v の各要素で初期化する。v.size() <= INT_MAX。O(n)。 */
	explicit range_add_fenwick_tree(const std::vector<T> &v) : bit_(differences(v)) {}

	/** 半開区間 [l, r) に x を加算する。0 <= l <= r <= size()。O(log(n+1))。 */
	void add(int l, int r, T x) {
		assert(0 <= l && l <= r && r <= size());
		if(l == r) return;
		bit_.add(l, x);
		if(r < size()) bit_.add(r, T(U(0) - U(x)));
	}

	/** p 番目の値を返す。0 <= p < size()。O(log(n+1))。 */
	T get(int p) const {
		assert(0 <= p && p < size());
		return bit_.sum(p + 1);
	}

	/** 要素数を返す。O(1)。 */
	int size() const { return bit_.size(); }
};

} // namespace koma

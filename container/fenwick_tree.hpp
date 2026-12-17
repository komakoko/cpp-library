#pragma once
#include <bits/stdc++.h>

namespace koma {
namespace detail {

template <class T>
struct FenwickStorage : std::type_identity<T> {};

template <std::integral T>
struct FenwickStorage<T> : std::make_unsigned<T> {};

template <>
struct FenwickStorage<__int128_t> : std::type_identity<__uint128_t> {};

} // namespace detail

/**
1点加算・代入と半開区間の和を扱う Fenwick 木。添字は0始まり。
T は bool 以外の整数型、または 0 と加減算が使える modint など。既定は long long。
整数型の和と差は型のビット数を w として 2^w を法として扱う。

コンストラクタ:
- `FenwickTree()`: 空の列で構築する。
- `FenwickTree(int n)`: n >= 0。n 要素を0で初期化する。O(n)。
- `FenwickTree(const std::vector<T>& v)`: v の値で構築する。v.size() <= INT_MAX。O(n)。

関数:
- `add(p, x)`, `set(p, x)`, `get(p)`: 1点の加算、代入、取得。
- `sum(r)`, `sum(l, r)`: [0, r)、[l, r) の和。空区間では0。
- `lower_bound(x)`: 累積和が x 以上になる最初の要素の添字。存在しなければ size()。
  全要素が非負で累積和が T の範囲内に収まり、大小比較できる場合に使う。
- `size()`: 要素数。O(1)。ほかの操作は O(log(n+1))。

使用例:
```cpp
koma::FenwickTree<> fw(5);
fw.add(1, 3);
fw.set(3, 5);
fw.sum(1, 4); // 8
fw.lower_bound(4); // 3
```
*/
template <class T = long long>
class FenwickTree {
	using U = typename detail::FenwickStorage<T>::type;
	std::vector<U> tree_;

	U prefix(int r) const {
		U result = U(0);
		for(; r > 0; r &= r - 1) result += tree_[r - 1];
		return result;
	}

  public:
	/** 要素数0で構築する。 */
	FenwickTree() = default;

	/** n >= 0 の n 要素を0で初期化する。O(n)。 */
	explicit FenwickTree(int n) {
		assert(n >= 0);
		tree_.assign(n, U(0));
	}

	/** v の各要素で初期化する。v.size() <= INT_MAX。O(n)。 */
	explicit FenwickTree(const std::vector<T> &v) : tree_(v.begin(), v.end()) {
		assert(v.size() <= INT_MAX);
		for(std::size_t i = 0; i < tree_.size(); ++i) {
			std::size_t parent = i | (i + 1);
			if(parent < tree_.size()) tree_[parent] += tree_[i];
		}
	}

	/** 要素数を返す。O(1)。 */
	int size() const { return static_cast<int>(tree_.size()); }

	/** 位置 p に x を加算する。0 <= p < size()。O(log(n+1))。 */
	void add(int p, T x) {
		assert(0 <= p && p < size());
		for(std::size_t i = p; i < tree_.size(); i |= i + 1) tree_[i] += U(x);
	}

	/** 位置 p に x を代入する。0 <= p < size()。O(log(n+1))。 */
	void set(int p, T x) { add(p, T(U(x) - U(get(p)))); }

	/** 位置 p の値を返す。0 <= p < size()。O(log(n+1))。 */
	T get(int p) const {
		assert(0 <= p && p < size());
		return sum(p, p + 1);
	}

	/** [0, r) の和を返す。0 <= r <= size()。O(log(n+1))。 */
	T sum(int r) const {
		assert(0 <= r && r <= size());
		return T(prefix(r));
	}

	/** [l, r) の和を返す。0 <= l <= r <= size()。O(log(n+1))。 */
	T sum(int l, int r) const {
		assert(0 <= l && l <= r && r <= size());
		return T(prefix(r) - prefix(l));
	}

	/**
	sum(i+1) >= x となる最小の添字 i を返す。存在しなければ size()。
	全要素が非負で、累積和が T の範囲内に収まること。O(log(n+1))。
	*/
	int lower_bound(T x) const {
		std::size_t count = 0;
		U acc = U(0);
		for(auto step = std::bit_floor(tree_.size()); step; step /= 2) {
			std::size_t next = count + step;
			if(next > tree_.size()) continue;
			U candidate = acc + tree_[next - 1];
			if(T(candidate) < x) {
				count = next;
				acc = candidate;
			}
		}
		return static_cast<int>(count);
	}
};

} // namespace koma

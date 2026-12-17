#pragma once
#include <bits/stdc++.h>

namespace koma {

/**
1点更新と半開区間の積、条件を満たす区間の境界探索を行うセグメント木。
S は要素型、op は結合則を満たす二項演算、e はその単位元を返す関数。
演算は左から順に適用する。交換法則は不要。添字は0始まり。

コンストラクタ:
- `SegTree()`: 要素数0で構築する。
- `SegTree(int n)`: 0以上の n 個の要素を e() で初期化する。O(n)。
- `SegTree(const std::vector<S>& v)`: v の要素で初期化する。要素数は INT_MAX 以下。O(n)。

関数:
- `size()`, `get(p)`, `all_prod()`: 要素数、1点の値、全体の積を取得する。O(1)。
- `set(p, x)`, `prod(l, r)`: 1点の代入、区間 [l, r) の積の取得。O(log(n+1))。
- `max_right(l, f)`, `min_left(r, f)`: f が真になる最大の右端、最小の左端を求める。O(log(n+1))。
各計算量は S のコピー、op、e、f が O(1) の場合。空区間の積は e()。

使用例:
```cpp
constexpr auto op = [](int a, int b) { return a + b; };
constexpr auto e = [] { return 0; };
koma::SegTree<int, op, e> seg(std::vector<int>{2, 1, 4});
seg.set(1, 3);
seg.prod(0, 2); // 5
seg.max_right(0, [](int x) { return x <= 5; }); // 2
```
*/
template <class S, auto op, auto e>
class SegTree {
	int n_;
	std::size_t base_;
	std::vector<S> tree_;

	void pull(std::size_t p) {
		tree_[p] = op(tree_[2 * p], tree_[2 * p + 1]);
	}

  public:
	/** 空のセグメント木を作る。 */
	SegTree() : SegTree(0) {}

	/** n 個の単位元で初期化する。n >= 0。O(n)。 */
	explicit SegTree(int n) : n_(n) {
		assert(n >= 0);
		base_ = std::bit_ceil(std::size_t(n));
		tree_.assign(2 * base_, e());
	}

	/** v の順序を保って構築する。v.size() <= INT_MAX。O(n)。 */
	explicit SegTree(const std::vector<S> &v) : SegTree(static_cast<int>(v.size())) {
		assert(v.size() <= INT_MAX);
		std::copy(v.begin(), v.end(), tree_.begin() + base_);
		for(std::size_t p = base_ - 1; p > 0; --p) pull(p);
	}

	/** 要素数を返す。O(1)。 */
	int size() const { return n_; }

	/** 位置 p に x を代入する。0 <= p < size()。O(log(n+1))。 */
	void set(int p, S x) {
		assert(0 <= p && p < n_);
		std::size_t node = base_ + p;
		tree_[node] = std::move(x);
		while(node > 1) {
			node /= 2;
			pull(node);
		}
	}

	/** 位置 p の値を返す。0 <= p < size()。O(1)。 */
	S get(int p) const {
		assert(0 <= p && p < n_);
		return tree_[base_ + p];
	}

	/** [l, r) の積を返す。0 <= l <= r <= size()。空区間は e()。O(log(n+1))。 */
	S prod(int l, int r) const {
		assert(0 <= l && l <= r && r <= n_);
		S left = e(), right = e();
		for(std::size_t a = base_ + l, b = base_ + r; a < b; a /= 2, b /= 2) {
			if(a % 2) left = op(left, tree_[a++]);
			if(b % 2) right = op(tree_[--b], right);
		}
		return op(left, right);
	}

	/** 全体の積を返す。要素数0なら e()。O(1)。 */
	S all_prod() const { return tree_[1]; }

	/**
	f(prod(l, r)) が真となる最大の r を返す。0 <= l <= size()。
	f(e()) は真で、右に延ばして一度偽になれば以後も偽であること。O(log(n+1))。
	*/
	template <class F>
	int max_right(int l, F f) const {
		assert(0 <= l && l <= n_ && f(e()));
		if(l == n_) return n_;
		S acc = e();
		std::size_t p = base_ + l;
		while(true) {
			while(p % 2 == 0) p /= 2;
			S next = op(acc, tree_[p]);
			if(!f(next)) {
				while(p < base_) {
					p *= 2;
					next = op(acc, tree_[p]);
					if(f(next)) {
						acc = std::move(next);
						++p;
					}
				}
				return static_cast<int>(p - base_);
			}
			acc = std::move(next);
			++p;
			if(std::has_single_bit(p)) return n_;
		}
	}

	/** `max_right<f>(l)` の形で判定関数を指定する版。 */
	template <auto f>
	int max_right(int l) const { return max_right(l, f); }

	/**
	f(prod(l, r)) が真となる最小の l を返す。0 <= r <= size()。
	f(e()) は真で、左に延ばして一度偽になれば以後も偽であること。O(log(n+1))。
	*/
	template <class F>
	int min_left(int r, F f) const {
		assert(0 <= r && r <= n_ && f(e()));
		if(r == 0) return 0;
		S acc = e();
		std::size_t p = base_ + r - 1;
		while(true) {
			while(p > 1 && p % 2 == 1) p /= 2;
			S next = op(tree_[p], acc);
			if(!f(next)) {
				while(p < base_) {
					p = 2 * p + 1;
					next = op(tree_[p], acc);
					if(f(next)) {
						acc = std::move(next);
						--p;
					}
				}
				return static_cast<int>(p - base_ + 1);
			}
			acc = std::move(next);
			if(std::has_single_bit(p)) return 0;
			--p;
		}
	}

	/** `min_left<f>(r)` の形で判定関数を指定する版。 */
	template <auto f>
	int min_left(int r) const { return min_left(r, f); }
};

namespace detail {

template <class T>
T segtree_max(T a, T b) { return std::max(a, b); }

template <class T>
T segtree_max_identity() {
	static_assert(std::numeric_limits<T>::is_specialized);
	if constexpr(std::numeric_limits<T>::has_infinity) return -std::numeric_limits<T>::infinity();
	return std::numeric_limits<T>::lowest();
}

template <class T>
T segtree_min(T a, T b) { return std::min(a, b); }

template <class T>
T segtree_min_identity() {
	static_assert(std::numeric_limits<T>::is_specialized);
	if constexpr(std::numeric_limits<T>::has_infinity) return std::numeric_limits<T>::infinity();
	return std::numeric_limits<T>::max();
}

template <class T>
T segtree_sum(T a, T b) { return a + b; }

template <class T>
T segtree_sum_identity() { return T(0); }

template <class T>
T segtree_gcd(T a, T b) { return std::gcd(a, b); }

template <class T>
T segtree_prod(T a, T b) { return a * b; }

template <class T>
T segtree_prod_identity() { return T(1); }

template <class T>
T segtree_xor(T a, T b) { return a ^ b; }

template <class T>
T segtree_or(T a, T b) { return a | b; }

template <class T>
T segtree_and(T a, T b) { return a & b; }

template <class T>
T segtree_and_identity() { return T(~T(0)); }

}

template <class T = long long>
using max_segtree = SegTree<T, detail::segtree_max<T>, detail::segtree_max_identity<T>>;

template <class T = long long>
using min_segtree = SegTree<T, detail::segtree_min<T>, detail::segtree_min_identity<T>>;

template <class T = long long>
using sum_segtree = SegTree<T, detail::segtree_sum<T>, detail::segtree_sum_identity<T>>;

template <class T = long long>
using gcd_segtree = SegTree<T, detail::segtree_gcd<T>, detail::segtree_sum_identity<T>>;

template <class T = long long>
using prod_segtree = SegTree<T, detail::segtree_prod<T>, detail::segtree_prod_identity<T>>;

template <class T = long long>
using xor_segtree = SegTree<T, detail::segtree_xor<T>, detail::segtree_sum_identity<T>>;

template <class T = long long>
using or_segtree = SegTree<T, detail::segtree_or<T>, detail::segtree_sum_identity<T>>;

template <class T = long long>
using and_segtree = SegTree<T, detail::segtree_and<T>, detail::segtree_and_identity<T>>;

} // namespace koma

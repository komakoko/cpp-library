#pragma once
#include <bits/stdc++.h>
#include "../sequence/coordinate_compression.hpp"

namespace koma {

/**
静的な列の区間で順位、個数、指定値の前後の値を求める。重複は個別に数える。
T は既定で long long。比較 < は厳密弱順序を満たすこと。負数も使える。
区間は 0 <= l <= r <= size() の半開区間。順位は0始まり。
長さ N、異なる値の数 D として構築 O(N log(N+1))。各段のビット列と累積個数は64要素単位で保持する。

コンストラクタ:
- `WaveletMatrix()`: 空の列を作る。
- `WaveletMatrix(const std::vector<T>& a)`: 長さ INT_MAX 以下の列 a から構築する。

関数:
- `build(a)`: 列を入れ替えて再構築する。
- `size()`, `empty()`: 要素数と空判定。O(1)。
- `access(i)`, `operator[](i)`: 元の列の i 番目。
- `kth_smallest(l,r,k)`, `kth_largest(l,r,k)`: 昇順、降順で k 番目。
- `count(l,r,x)`, `rank(x,r)`: [l,r)、[0,r) にある x の個数。
- `range_freq(l,r,upper)`, `range_freq(l,r,lower,upper)`: upper 未満、または [lower,upper) の個数。
- `prev_value(l,r,upper)`, `next_value(l,r,lower)`: upper 未満の最大値、lower 以上の最小値。
- 上記の値・順位・個数の問い合わせは O(log(D+1))。

使用例:
```cpp
koma::WaveletMatrix wm(std::vector<int>{3, -1, 4, -1, 5});
wm.kth_smallest(0, 5, 2); // 3
wm.range_freq(0, 5, -1, 4); // 3
wm.next_value(1, 4, 0); // 4
```
*/
template <class T = long long>
class WaveletMatrix {
	struct Level {
		std::vector<std::uint64_t> bits;
		std::vector<int> prefix;
		int zeros;

		/** 先頭 p 個のうちビットが1の個数を返す。 */
		int ones(int p) const {
			int b = p / 64;
			return prefix[b] + std::popcount(bits[b] & ((std::uint64_t{1} << (p % 64)) - 1));
		}
	};

	int n_ = 0;
	CoordinateCompression<T> keys_;
	std::vector<Level> levels_;

	/** [l,r) で圧縮後の値が id 未満の個数を返す。 */
	int less_than(int l, int r, int id) const {
		assert(0 <= l && l <= r && r <= n_);
		if(id == 0) return 0;
		if(id == keys_.size()) return r - l;
		int result = 0, shift = int(levels_.size());
		for(const auto &level : levels_) {
			int a = level.ones(l), b = level.ones(r);
			if((id >> --shift) & 1) {
				result += (r - l) - (b - a);
				l = level.zeros + a;
				r = level.zeros + b;
			} else {
				l -= a;
				r -= b;
			}
		}
		return result;
	}

  public:
	/** 空の列を作る。 */
	WaveletMatrix() = default;

	/** 長さ INT_MAX 以下の列 a から構築する。O(N log(N+1))。 */
	explicit WaveletMatrix(const std::vector<T> &a) { build(a); }

	/** 長さ INT_MAX 以下の列 a で再構築する。空列も指定可能。O(N log(N+1))。 */
	void build(const std::vector<T> &a) {
		assert(a.size() <= INT_MAX);
		n_ = int(a.size());
		keys_ = CoordinateCompression<T>(a);
		levels_.clear();
		if(keys_.size() <= 1) return;
		int height = std::bit_width(unsigned(keys_.size() - 1));
		auto ids = keys_.compress(a);
		std::vector<long long> next(n_);
		levels_.resize(height);
		for(auto &level : levels_) {
			int shift = --height;
			level.bits.assign(n_ / 64 + 1, 0);
			for(int i = 0; i < n_; ++i) {
				if((ids[i] >> shift) & 1) level.bits[i / 64] |= std::uint64_t{1} << (i % 64);
			}
			level.prefix.resize(level.bits.size());
			for(int i = 1; i < int(level.bits.size()); ++i)
				level.prefix[i] = level.prefix[i - 1] + std::popcount(level.bits[i - 1]);
			level.zeros = n_ - level.ones(n_);
			int zero = 0, one = level.zeros;
			for(auto id : ids) {
				if((id >> shift) & 1) next[one++] = id;
				else next[zero++] = id;
			}
			ids.swap(next);
		}
	}

	/** 列の長さを返す。O(1)。 */
	int size() const { return n_; }

	/** 空列なら true を返す。O(1)。 */
	bool empty() const { return n_ == 0; }

	/** [l,r) で小さい順に k 番目の値を返す。0 <= k < r-l。O(log(D+1))。 */
	T kth_smallest(int l, int r, int k) const {
		assert(0 <= l && l < r && r <= n_ && 0 <= k && k < r - l);
		int id = 0;
		for(const auto &level : levels_) {
			int a = level.ones(l), b = level.ones(r);
			int zeros = (r - l) - (b - a);
			id <<= 1;
			if(k < zeros) {
				l -= a;
				r -= b;
			} else {
				k -= zeros;
				id |= 1;
				l = level.zeros + a;
				r = level.zeros + b;
			}
		}
		return keys_.value(id);
	}

	/** [l,r) で大きい順に k 番目の値を返す。0 <= k < r-l。O(log(D+1))。 */
	T kth_largest(int l, int r, int k) const {
		return kth_smallest(l, r, r - l - 1 - k);
	}

	/** 元の列の i 番目を返す。0 <= i < size()。O(log(D+1))。 */
	T access(int i) const { return kth_smallest(i, i + 1, 0); }

	/** 元の列の i 番目を返す。0 <= i < size()。O(log(D+1))。 */
	T operator[](int i) const { return access(i); }

	/**
	区間内で指定値未満の要素数を求める。

	引数:
	`l`, `r`: 半開区間 [l,r) の両端。
	`upper`: 含めない上限。

	返り値:
	upper 未満の個数。空区間なら0。

	計算量:
	O(log(D+1))。

	使用例:
	```cpp
	koma::WaveletMatrix<> wm({3, -1, 4, -1, 5});
	wm.range_freq(0, 5, 3); // 2
	```
	*/
	int range_freq(int l, int r, const T &upper) const {
		const auto &v = keys_.values();
		return less_than(l, r, int(std::lower_bound(v.begin(), v.end(), upper) - v.begin()));
	}

	/**
	区間内で指定した値域に入る要素数を求める。

	引数:
	`l`, `r`: 半開区間 [l,r) の両端。
	`lower` (オーバーロード): 含める下限。
	`upper`: 含めない上限。

	返り値:
	lower 以上 upper 未満の個数。空区間や lower >= upper なら0。

	計算量:
	O(log(D+1))。

	使用例:
	```cpp
	koma::WaveletMatrix<> wm({3, -1, 4, -1, 5});
	wm.range_freq(0, 5, 3, 5); // 2
	```
	*/
	int range_freq(int l, int r, const T &lower, const T &upper) const {
		if(!(lower < upper)) return 0;
		return range_freq(l, r, upper) - range_freq(l, r, lower);
	}

	/** [l,r) の x の個数を返す。存在しなければ0。O(log(D+1))。 */
	int count(int l, int r, const T &x) const {
		const auto &v = keys_.values();
		auto it = std::lower_bound(v.begin(), v.end(), x);
		if(it == v.end() || x < *it) return 0;
		int id = int(it - v.begin());
		return less_than(l, r, id + 1) - less_than(l, r, id);
	}

	/** [0,r) の x の個数を返す。存在しなければ0。O(log(D+1))。 */
	int rank(const T &x, int r) const { return count(0, r, x); }

	/** [l,r) で upper 未満の最大値を返す。存在しなければ std::nullopt。O(log(D+1))。 */
	std::optional<T> prev_value(int l, int r, const T &upper) const {
		int k = range_freq(l, r, upper);
		if(k == 0) return std::nullopt;
		return kth_smallest(l, r, k - 1);
	}

	/** [l,r) で lower 以上の最小値を返す。存在しなければ std::nullopt。O(log(D+1))。 */
	std::optional<T> next_value(int l, int r, const T &lower) const {
		int k = range_freq(l, r, lower);
		if(k == r - l) return std::nullopt;
		return kth_smallest(l, r, k);
	}
};

} // namespace koma

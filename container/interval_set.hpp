#pragma once
#include <bits/stdc++.h>

namespace koma {

/**
整数の半開区間 [l, r) の和集合を管理する。隣接する区間も結合する。

コンストラクタ:
IntervalSet(): 空集合を作る。

関数:
insert(l, r): 区間を追加する。
erase(l, r): 区間を取り除く。
contains(x), contains(l, r): 点または区間全体の包含を判定する。
intervals(): 保持している区間を開始位置順に参照する。
l <= r を前提とし、空区間は常に含まれる。
区間数 n、触れる区間数 k として、更新は償却 O(log(n+1) + k)、判定は O(log(n+1))。

使用例:
```cpp
koma::IntervalSet s;
s.insert(1, 5);
s.erase(2, 4); // [1, 2), [4, 5)
for(const auto &[l, r] : s.intervals()) {
	std::cout << '[' << l << ", " << r << ")\n";
}
```
*/
class IntervalSet {
	using Range = std::pair<long long, long long>;
	std::set<Range> ranges_;

	auto first_touching(long long l) {
		auto it = ranges_.lower_bound({l, l});
		if(it != ranges_.begin() && std::prev(it)->second >= l) return std::prev(it);
		return it;
	}

  public:
	/** 半開区間 [l, r) を追加する。 */
	void insert(long long l, long long r) {
		assert(l <= r);
		if(l == r) return;
		auto it = first_touching(l);
		while(it != ranges_.end() && it->first <= r) {
			l = std::min(l, it->first);
			r = std::max(r, it->second);
			it = ranges_.erase(it);
		}
		ranges_.emplace_hint(it, l, r);
	}

	/** 半開区間 [l, r) を取り除く。 */
	void erase(long long l, long long r) {
		assert(l <= r);
		if(l == r) return;
		auto it = first_touching(l);
		if(it != ranges_.end() && it->second == l) ++it;
		while(it != ranges_.end() && it->first < r) {
			auto [a, b] = *it;
			it = ranges_.erase(it);
			if(a < l) ranges_.emplace_hint(it, a, l);
			if(r < b) ranges_.emplace_hint(it, r, b);
		}
	}

	/** 点 x の包含を判定する。 */
	bool contains(long long x) const {
		auto it = ranges_.upper_bound({x, LLONG_MAX});
		return it != ranges_.begin() && x < std::prev(it)->second;
	}

	/** 半開区間全体の包含を判定する。 */
	bool contains(long long l, long long r) const {
		assert(l <= r);
		auto it = ranges_.upper_bound({l, LLONG_MAX});
		return l == r || (it != ranges_.begin() && r <= std::prev(it)->second);
	}

	/** 現在の区間を開始位置順に参照する。 */
	const std::set<Range>& intervals() const { return ranges_; }
};

} // namespace koma

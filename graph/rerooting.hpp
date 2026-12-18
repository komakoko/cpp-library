#pragma once
#include <bits/stdc++.h>

namespace koma {

/**
全方位木DPで、各頂点に全方向から届く値を集計する。
辺を通して渡す値と集計結果には同じ型 `S` を使う。複数の情報を持たせるときは `struct` などにまとめる。

コンストラクタ:
`Rerooting<S>(int n)`: 頂点番号 0 から n-1 までの n 頂点を用意する。n >= 0。O(n)。

使い方:

1. `dp.add_edge(u, v)` で木の各辺を 1 回ずつ登録する。登録順に 0 から振った辺番号を返す。ならし O(1)。
2. `dp.build(e, merge, send)` で全頂点の値を計算する。第 4 引数は探索の開始頂点（既定値 0）。各操作が O(1) なら O(n)。
3. `dp[u]` で頂点 u の全方向から届いた値の集計結果を読む。O(1)。頂点 u 自身の重みなどは必要に応じて最後に加える。

**自分で定義して build に渡す 3 つの関数**

- `S e()` は集計の初期値（単位元）を返す。
- `S merge(S a, S b)` は隣から届いた値を辺の登録順にまとめる。結合則が必要。交換則や逆元は不要。
- `S send(S x, int from, int to, int id)` は、頂点 from から隣の to へ渡す値を求める。
  `x` は from に届いた値のうち、送り先 to からの分を除いた集計結果。ここで from 自身や辺の重みを加える。

`send` の `id` は `dp.add_edge(u, v)` が返した辺番号で、両方向で共通。重み付きなら `x + W[id]` のように使える。
使わない引数は末尾から省略できる。`(x)`、`(x, from)`、`(x, from, to)`、`(x, from, to, id)` の順に引数が増える。
複数の形で呼べる場合は、最も引数の多い形を使う。

使用例:
各頂点から最も遠い頂点までの距離を求める。
```cpp
koma::Rerooting<int> dp(3);
dp.add_edge(0, 1);
dp.add_edge(1, 2);
auto e = [] { return 0; };
auto merge = [](int a, int b) { return std::max(a, b); };
auto send = [](int x) { return x + 1; };
auto ans = dp.build(e, merge, send); // {2, 1, 2}
```
頂点 1 から 2 へ渡すときは、0 から届いた距離 1 だけを使う。
`send` が辺 1 本分を足して 2 を渡す。

1 つの駒を交互に、まだ訪れていない隣の頂点へ動かす。動かせない人が負けるとき、各開始位置で先手が勝てるかを求める。
移動先で相手が負けるなら 1、勝つなら 0 を返す。合計が 1 以上なら勝てる手がある。
```cpp
koma::Rerooting<int> game(3);
game.add_edge(0, 1);
game.add_edge(1, 2);
auto no_moves = [] { return 0; };
auto winning_move = [](int count) { return count == 0 ? 1 : 0; };
game.build(no_moves, std::plus<int>{}, winning_move); // 勝てる手の数は {0, 2, 0}
bool can_win = game[1] > 0; // true
```

参考:
- https://trap.jp/post/1702/
- https://null-mn.hatenablog.com/entry/2020/04/14/124151
- https://qiita.com/Kiri8128/items/a011c90d25911bdb3ed3
*/
template <class S>
class Rerooting {
	struct Edge {
		int to, id;
	};
	std::vector<std::vector<Edge>> adj_;
	int edge_count_ = 0;
	std::vector<S> values_;

  public:
	/** 辺を持たない n 頂点で初期化する。n >= 0。O(n)。 */
	explicit Rerooting(int n) {
		assert(n >= 0);
		adj_.resize(n);
	}

	/** 異なる頂点 u, v を結び、0始まりの辺番号を返す。両方向で同じ番号を使う。ならし O(1)。 */
	int add_edge(int u, int v) {
		assert(0 <= u && u < static_cast<int>(adj_.size()));
		assert(0 <= v && v < static_cast<int>(adj_.size()) && u != v);
		int id = edge_count_++;
		adj_[u].push_back({v, id});
		adj_[v].push_back({u, id});
		return id;
	}

	/**
	登録した木の各頂点を根としたときのDPの値を求める。
	空の場合を除き、n-1 本の辺で全頂点を連結してから呼ぶ。

	引数:
	`e` (() → S): merge の単位元を返す引数なしの関数。隣から何も届かないときは e() を使う。
	`merge(a, b)` (S, S → S): 隣から届いた値を辺の登録順にまとめる。結合則が必要。
	`send(x, from, to, id)` (S → S): to 側を除いた from の集計結果 x を、to に渡す値に変える。
	末尾から引数を省略できる。1 引数なら `(x)`、2 引数なら `(x, from)`、3 引数なら `(x, from, to)`。
	`root`: 計算を始める頂点（既定値 0）。どの頂点から始めても答えは同じ。

	返り値:
	各頂点の全方向から届いた値を集計した `std::vector<S>` への const 参照。n = 0 なら空。

	計算量:
	各操作と値のコピーが O(1) なら O(n)。再帰は使用しない。

	使用例:
	```cpp
	auto e = [] { return 0; };
	const auto &ans = dp.build(e, merge, send);
	```
	*/
	template <class Identity, class Merge, class Send>
	const std::vector<S> &build(Identity e, Merge merge, Send send, int root = 0) {
		const int n = static_cast<int>(adj_.size());
		if(n == 0) return values_;
		assert(edge_count_ == n - 1 && 0 <= root && root < n);
		std::vector<int> parent(n, -1), parent_edge(n, -1), order{root};
		parent[root] = root;
		for(int i = 0; i < static_cast<int>(order.size()); ++i) {
			int u = order[i];
			for(auto [v, id] : adj_[u]) {
				if(parent[v] != -1) continue;
				parent[v] = u;
				parent_edge[v] = id;
				order.push_back(v);
			}
		}
		assert(static_cast<int>(order.size()) == n);

		auto call_send = [&](S x, int from, int to, int id) -> S {
			if constexpr(std::invocable<Send &, S, int, int, int>) return send(std::move(x), from, to, id);
			else if constexpr(std::invocable<Send &, S, int, int>) return send(std::move(x), from, to);
			else if constexpr(std::invocable<Send &, S, int>) return send(std::move(x), from);
			else return send(std::move(x));
		};
		const S unit = e();
		std::vector<S> to_parent(n, unit);
		for(int i = n - 1; i > 0; --i) {
			int u = order[i];
			S merged = unit;
			for(auto [v, id] : adj_[u]) {
				if(v != parent[u]) merged = merge(merged, to_parent[v]);
			}
			to_parent[u] = call_send(std::move(merged), u, parent[u], parent_edge[u]);
		}

		std::vector<S> from_parent(n, unit);
		values_.resize(n, unit);
		for(int u : order) {
			auto incoming = [&](int v) -> S { return v == parent[u] ? from_parent[u] : to_parent[v]; };
			S prefix = unit;
			for(auto [v, id] : adj_[u]) {
				if(v != parent[u]) from_parent[v] = prefix;
				prefix = merge(prefix, incoming(v));
			}
			values_[u] = std::move(prefix);

			S suffix = unit;
			for(auto [v, id] : std::views::reverse(adj_[u])) {
				if(v != parent[u]) {
					from_parent[v] = call_send(merge(from_parent[v], suffix), u, v, id);
				}
				suffix = merge(incoming(v), suffix);
			}
		}
		return values_;
	}

	/** build 後に v の全方向から届いた値の集計結果を返す。0 <= v < n。O(1)。 */
	typename std::vector<S>::const_reference operator[](int v) const {
		assert(0 <= v && v < static_cast<int>(values_.size()));
		return values_[v];
	}
};

} // namespace koma

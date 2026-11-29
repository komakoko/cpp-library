// https://github.com/komakoko/cpp-library
// https://github.com/komakoko/cpp-snippets
// clang-format off
#include <bits/stdc++.h>
#include <koma/common.hpp>
#include <koma/heuristic/time.hpp>
#include <koma/utility/rand_fast.hpp>
#include <koma/heuristic/simulated_annealing.hpp>
// #include <atcoder/all>
using namespace std; // using namespace atcoder; using mint = modint998244353;
using namespace koma;
// clang-format on

// 入力は都市数 N（1 以上）と N 行の座標 x y。
// 出力は巡回距離と、都市 1 から始まり都市 1 に戻る訪問順（1 始まり）。
namespace koma {
vector<pair<double, double>> points;

double distance_between(int a, int b) {
	const auto [ax, ay] = points[a];
	const auto [bx, by] = points[b];
	return hypot(ax - bx, ay - by);
}

// 2-opt では訪問順の区間 [left, right] を反転する。
struct Move {
	int left, right;
	double previous_length;
};

struct State {
	vector<int> tour;
	double length = 0;

	double score() const {
		return length;
	}

	optional<Move> propose_move() const {
		const int n = static_cast<int>(tour.size());
		if(n < 4) return nullopt;

		// 始点を固定し、残りの位置から異なる2点を選ぶ。
		int left = fastrand(1, n);
		int right = fastrand(1, n - 1);
		if(right >= left) ++right;
		if(left > right) swap(left, right);
		// 始点以外をすべて反転すると同じ巡回路を逆向きにたどるだけ。
		if(left == 1 && right == n - 1) return nullopt;
		return Move{left, right, length};
	}

	bool apply(const Move& move) {
		const int left = move.left, right = move.right;
		const int a = tour[left - 1], b = tour[left];
		const int c = tour[right], d = tour[(right + 1) % tour.size()];

		// ユークリッド距離は対称なので、区間内の辺は反転しても長さが同じ。
		// 境界の2辺だけを (a,b), (c,d) から (a,c), (b,d) に付け替える。
		length += distance_between(a, c) + distance_between(b, d)
		        - distance_between(a, b) - distance_between(c, d);
		reverse(tour.begin() + left, tour.begin() + right + 1);
		return true;
	}

	void undo(const Move& move) {
		// 不採用なら同じ区間を再反転し、保存していた距離を復元する。
		reverse(tour.begin() + move.left, tour.begin() + move.right + 1);
		length = move.previous_length;
	}
};

bool input() {
	int n;
	if(!(cin >> n) || n < 1) return false;
	points.resize(n);
	for(auto& [x, y] : points) {
		if(!(cin >> x >> y)) return false;
	}
	return true;
}

State make_initial_state() {
	// まず入力順で全都市を回り、最後の都市から始点に戻る。
	const int n = static_cast<int>(points.size());
	State state;
	state.tour.resize(n);
	iota(state.tour.begin(), state.tour.end(), 0);
	for(int i = 0; i < n; ++i) {
		state.length += distance_between(state.tour[i], state.tour[(i + 1) % n]);
	}
	return state;
}

void output(const State& best) {
	// 出力時に実際の巡回距離を再計算し、差分更新で蓄積した丸め誤差を除く。
	double length = 0;
	const auto& tour = best.tour;
	for(size_t i = 0; i < tour.size(); ++i) {
		length += distance_between(tour[i], tour[(i + 1) % tour.size()]);
	}
	cout << fixed << setprecision(10) << length << '\n';
	for(int city : tour) cout << city + 1 << ' ';
	cout << tour.front() + 1 << '\n';
}

void solve(double start_time) {
	State initial = make_initial_state();
	koma::SAConfig config;
	config.maximize = false;      // 巡回距離を最小化する。
	config.time_limit_ms = 1900.0; // start_time からの制限時間（入力・初期解の作成も含む）。
	config.start_temperature = 100.0; // 序盤の温度。距離の増分と同じ単位なので、座標のスケールに合わせて調整する。
	config.end_temperature = 0.1;     // 終盤の温度。低いほど悪化する変更を採用しにくい。
	config.iterations = -1;       // -1 なら時間制限、0 以上なら指定した試行回数で終了。
	config.update_interval = 256; // 時刻の確認と温度の更新を何試行ごとに行うか。
	if(points.size() < 4) {
		// 3 都市以下では、巡回路を反転しても距離は変わらない。
		output(initial);
		return;
	}
	auto result = koma::simulated_annealing(initial, start_time, config);
	// 探索中に見つけた最良の解を出力する。
	output(result.best);
}
}

int main() {
	cin.tie(nullptr);
	ios::sync_with_stdio(false);
	double start_time = now();
	if(!input()) return 0;
	solve(start_time);
	return 0;
}

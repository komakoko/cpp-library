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

namespace koma {
// 1回の変更を表す。変更箇所、変更後の値、元に戻すための情報などを持たせる。
struct Move {
};

struct State {
	// 現在の解を表すデータをここに追加する。
	double current_score = 0;

	// 現在の解のスコアを返す。キャッシュする場合は apply と undo で更新する。
	double score() const {
		return current_score;
	}

	// 現在の解を変えずに、試す変更を1つ選ぶ。候補がなければ nullopt を返す。
	optional<Move> propose_move() const {
		return nullopt;
	}

	// 変更を適用し、解とスコアを更新して true を返す。
	// 制約違反などで適用できない場合は、状態を変えずに false を返す。
	bool apply(const Move &move) {
		(void)move;
		return false;
	}

	// 不採用になった変更を取り消し、解とスコアを適用直前の状態に戻す。
	void undo(const Move &move) {
		(void)move;
	}
};

// 問題の入力を読み込み、初期解の作成や探索で使うデータを用意する。
void input() {
}

// 制約を満たす初期解を作り、そのスコアを設定する。
State make_initial_state() {
	return State{};
}

// 探索で見つかった最良解を、問題が指定する形式で出力する。
void output(const State &best) {
	(void)best;
}

void solve(double start_time) {
	State initial = make_initial_state();
	SAConfig config;
	config.maximize = true;			  // スコアを最小化する問題では false。
	config.time_limit_ms = 1900.0;	  // 計測開始からの制限時間。入力と初期解の作成を含む。
	config.start_temperature = 100.0; // スコアの典型的な悪化量に合わせて調整する。
	config.end_temperature = 0.1;	  // 終盤は温度を下げ、悪化する変更を採用しにくくする。
	config.iterations = -1;			  // -1 は時間制限。0 以上は固定の試行回数。
	config.update_interval = 256;	  // 時刻の確認と温度の更新を何試行ごとに行うか。
	auto result = simulated_annealing(initial, start_time, config);
	output(result.best);
}
} // namespace koma

int main() {
	cin.tie(nullptr);
	ios::sync_with_stdio(false);
	double start_time = now();
	input();
	solve(start_time);
	return 0;
}

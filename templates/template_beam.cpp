// https://github.com/komakoko/cpp-library
// https://github.com/komakoko/cpp-snippets
// clang-format off
#include <bits/stdc++.h>
#include <koma/common.hpp>
#include <koma/heuristic/time.hpp>
#include <koma/heuristic/beam_search.hpp>
// #include <atcoder/all>
using namespace std; // using namespace atcoder; using mint = modint998244353;
using namespace koma;
// clang-format on

namespace koma {
struct Move {
};

struct State {
	int turn = 0;
	double current_score = 0;

	double score() const {
		return current_score;
	}

	long double evaluate() const {
		return current_score;
	}

	vector<Move> next_moves() const {
		return {};
	}

	void apply(const Move& move) {
		(void)move;
		++turn;
	}

	optional<uint64_t> diversity_hash() const {
		return nullopt;
	}
};

void input() {
}

State make_initial_state() {
	return State{};
}

void output(const State& best, const vector<Move>& moves) {
	(void)best;
	(void)moves;
}

void solve(double start_time) {
	State initial = make_initial_state();
	int max_depth = 100;
	koma::BeamConfig config;
	config.width = 100;
	config.time_limit_ms = 1900.0;
	config.maximize = true;
	config.chokudai = false;
	config.use_diversity = false;
	auto result = koma::beam_search<State, Move>(initial, max_depth, start_time, config);
	output(result.best, result.moves);
}
}

int main() {
	cin.tie(nullptr);
	ios::sync_with_stdio(false);
	double start_time = now();
	input();
	solve(start_time);
	return 0;
}

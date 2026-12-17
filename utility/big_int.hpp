#pragma once
#include <bits/stdc++.h>

namespace koma {

/**
Boost に依存しない符号付き多倍長整数。10進9桁を1ブロックとして保持する。
ブロック数を n, m とすると、加減算・比較は O(n+m)、乗除算・剰余は O(nm)。
1ブロックの整数との乗除算、10進入出力は O(n)。

コンストラクタ:
BigInt(): 0 を作る。
BigInt(value): 64ビット以下の整数から暗黙変換できる。
BigInt(text): 符号を省略できる10進文字列。形式が不正なら std::invalid_argument。

関数:
+, -, *, /, %, 複合代入、比較、単項 + と -、++ と --、abs、入出力に対応。
除算は0方向に丸め、余りは0または被除数と同符号。0除算は std::domain_error。
divmod(b): 商と余りを同時に返す。
str(): 10進文字列に変換する。整数への明示変換は範囲外なら std::out_of_range。
bool への変換は0以外で true。

使用例:
```cpp
koma::BigInt a = 1;
for(int i = 2; i <= 100; ++i) a *= i;
std::cout << a * a + 1 << '\n';
auto [q, r] = a.divmod(97);
```
*/
class BigInt {
	using Digit = std::uint32_t;
	using Wide = std::uint64_t;
	static constexpr Digit base = 1'000'000'000;
	std::vector<Digit> digits_;
	bool negative_ = false;

	void trim() {
		while(!digits_.empty() && digits_.back() == 0) digits_.pop_back();
		if(digits_.empty()) negative_ = false;
	}

	int compare_abs(const BigInt &b) const {
		if(digits_.size() != b.digits_.size()) return digits_.size() < b.digits_.size() ? -1 : 1;
		for(size_t i = digits_.size(); i-- > 0;)
			if(digits_[i] != b.digits_[i]) return digits_[i] < b.digits_[i] ? -1 : 1;
		return 0;
	}

	BigInt &combine(const BigInt &b, bool subtract) {
		const bool add = negative_ == (b.negative_ != subtract);
		const bool reverse = !add && compare_abs(b) < 0;
		digits_.resize(std::max(digits_.size(), b.digits_.size()));
		int carry = 0;
		for(size_t i = 0; i < digits_.size(); ++i) {
			int x = digits_[i], y = i < b.digits_.size() ? b.digits_[i] : 0;
			int sum = (add ? x + y : reverse ? y - x : x - y) + carry;
			carry = (sum >= int(base)) - (sum < 0);
			digits_[i] = sum - carry * int(base);
		}
		if(carry) digits_.push_back(1);
		if(reverse) negative_ = !negative_;
		trim();
		return *this;
	}

	void multiply_small(Digit factor) {
		Wide carry = 0;
		for(auto &digit : digits_) {
			Wide x = Wide(digit) * factor + carry;
			digit = x % base;
			carry = x / base;
		}
		if(carry) digits_.push_back(carry);
	}

	Digit divide_small(Digit divisor) {
		Wide rem = 0;
		for(size_t i = digits_.size(); i-- > 0;) {
			Wide x = rem * base + digits_[i];
			digits_[i] = x / divisor;
			rem = x % divisor;
		}
		trim();
		return rem;
	}

  public:
	BigInt() = default;

	template <std::integral T>
	requires (sizeof(T) <= sizeof(Wide))
	BigInt(T value) {
		if constexpr(std::is_signed_v<T>) negative_ = value < 0;
		Wide x = negative_ ? Wide(0) - Wide(value) : Wide(value);
		while(x) {
			digits_.push_back(x % base);
			x /= base;
		}
	}

	explicit BigInt(std::string_view s) {
		if(s.starts_with('-') || s.starts_with('+')) {
			negative_ = s.front() == '-';
			s.remove_prefix(1);
		}
		if(s.empty()) throw std::invalid_argument("BigInt: missing digits");
		while(!s.empty()) {
			size_t len = std::min<size_t>(9, s.size());
			auto last = s.data() + s.size();
			Digit d;
			auto [ptr, ec] = std::from_chars(last - len, last, d);
			if(ec != std::errc{} || ptr != last) throw std::invalid_argument("BigInt: invalid decimal");
			digits_.push_back(d);
			s.remove_suffix(len);
		}
		trim();
	}

	/** 符号付き10進表記を返す。 */
	std::string str() const {
		if(digits_.empty()) return "0";
		std::string s = negative_ ? "-" : "";
		s += std::to_string(digits_.back());
		for(size_t i = digits_.size() - 1; i-- > 0;) {
			auto part = std::to_string(digits_[i]);
			s.append(9 - part.size(), '0');
			s += part;
		}
		return s;
	}

	explicit operator bool() const { return !digits_.empty(); }

	template <std::integral T>
	requires (sizeof(T) <= sizeof(Wide) && !std::same_as<T, bool>)
	explicit operator T() const {
		using Limits = std::numeric_limits<T>;
		Wide limit = negative_ ? Wide(0) - Wide(Limits::min()) : Wide(Limits::max());
		Wide x = 0;
		for(size_t i = digits_.size(); i-- > 0;) {
			if(x > limit / base || (x == limit / base && digits_[i] > limit % base))
				throw std::out_of_range("BigInt: integer conversion");
			x = x * base + digits_[i];
		}
		if(negative_ && x == limit) return Limits::min();
		return negative_ ? -T(x) : T(x);
	}

	friend bool operator==(const BigInt &, const BigInt &) = default;
	friend std::strong_ordering operator<=>(const BigInt &a, const BigInt &b) {
		if(a.negative_ != b.negative_) return b.negative_ <=> a.negative_;
		int cmp = a.compare_abs(b);
		return (a.negative_ ? -cmp : cmp) <=> 0;
	}

	friend BigInt abs(BigInt x) {
		x.negative_ = false;
		return x;
	}
	BigInt operator+() const { return *this; }
	BigInt operator-() const {
		BigInt x = *this;
		if(x) x.negative_ = !negative_;
		return x;
	}

	BigInt &operator+=(const BigInt &b) { return combine(b, false); }
	BigInt &operator-=(const BigInt &b) { return combine(b, true); }
	BigInt &operator++() { return *this += 1; }
	BigInt &operator--() { return *this -= 1; }
	BigInt operator++(int) { BigInt old = *this; ++*this; return old; }
	BigInt operator--(int) { BigInt old = *this; --*this; return old; }

	BigInt &operator*=(const BigInt &b) {
		if(!*this || !b) return *this = BigInt{};
		negative_ = negative_ != b.negative_;
		if(b.digits_.size() == 1) {
			multiply_small(b.digits_[0]);
			return *this;
		}
		std::vector<Digit> product(digits_.size() + b.digits_.size());
		for(size_t i = 0; i < digits_.size(); ++i) {
			Wide carry = 0;
			for(size_t j = 0; j < b.digits_.size(); ++j) {
				Wide x = Wide(digits_[i]) * b.digits_[j] + product[i + j] + carry;
				product[i + j] = x % base;
				carry = x / base;
			}
			product[i + b.digits_.size()] = carry;
		}
		digits_.swap(product);
		trim();
		return *this;
	}

	/** 0方向に丸めた商と余りを返す。b が0なら std::domain_error。 */
	std::pair<BigInt, BigInt> divmod(const BigInt &b) const {
		if(!b) throw std::domain_error("BigInt: division by zero");
		if(compare_abs(b) < 0) return {0, *this};
		BigInt q, r;
		const size_t m = b.digits_.size();
		if(m == 1) {
			q = abs(*this);
			r = q.divide_small(b.digits_[0]);
		} else {
			const Digit scale = base / (b.digits_.back() + 1);
			BigInt x = abs(*this), y = abs(b);
			x.multiply_small(scale);
			y.multiply_small(scale);
			q.digits_.resize(digits_.size() - m + 1);
			r.digits_.assign(x.digits_.begin() + q.digits_.size(), x.digits_.end());
			for(size_t i = q.digits_.size(); i-- > 0;) {
				r.digits_.insert(r.digits_.begin(), x.digits_[i]);
				r.trim();
				if(r < y) continue;
				Wide top = r.digits_[m - 1];
				if(r.digits_.size() > m) top += Wide(r.digits_[m]) * base;
				Digit digit = std::min<Wide>(base - 1, top / y.digits_.back());
				BigInt product = y;
				product.multiply_small(digit);
				while(product > r) {
					--digit;
					product -= y;
				}
				r -= product;
				q.digits_[i] = digit;
			}
			q.trim();
			r.divide_small(scale);
		}
		q.negative_ = negative_ != b.negative_;
		r.negative_ = negative_ && r;
		return {std::move(q), std::move(r)};
	}

	BigInt &operator/=(const BigInt &b) { return *this = divmod(b).first; }
	BigInt &operator%=(const BigInt &b) { return *this = divmod(b).second; }
	friend BigInt operator+(BigInt a, const BigInt &b) { a += b; return a; }
	friend BigInt operator-(BigInt a, const BigInt &b) { a -= b; return a; }
	friend BigInt operator*(BigInt a, const BigInt &b) { a *= b; return a; }
	friend BigInt operator/(const BigInt &a, const BigInt &b) { return a.divmod(b).first; }
	friend BigInt operator%(const BigInt &a, const BigInt &b) { return a.divmod(b).second; }

	friend std::ostream &operator<<(std::ostream &os, const BigInt &x) { return os << x.str(); }
	friend std::istream &operator>>(std::istream &is, BigInt &x) {
		std::istream::sentry sentry(is);
		if(!sentry) return is;
		auto *buf = is.rdbuf();
		auto c = buf->sgetc();
		bool negative = c == '-';
		if(c == '+' || c == '-') c = buf->snextc();
		std::string s;
		while(c >= '0' && c <= '9') {
			s.push_back(char(c));
			c = buf->snextc();
		}
		if(!s.empty()) {
			x = BigInt(s);
			x.negative_ = negative && x;
		}
		auto state = s.empty() ? std::ios::failbit : std::ios::goodbit;
		if(c == std::char_traits<char>::eof()) state |= std::ios::eofbit;
		if(state) is.setstate(state);
		return is;
	}
};

} // namespace koma

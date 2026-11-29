#pragma once
#include <bits/stdc++.h>

namespace koma {
/** 単調時計の時刻を秒単位で返す。差分で経過時間を測定する。 */
inline double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
} // namespace koma

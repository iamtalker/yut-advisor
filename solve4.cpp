// 말 네 개까지 윷놀이를 끝까지 푼다. 규칙은 solve.cpp와 같다.
// 한 번 난 말은 돌아오지 않으므로 (내게 남은 말 수, 상대에게 남은 말 수)로 묶음을 나누어 적게 남은 쪽부터 푼다.
// 서로 말이 겹치는 판은 있을 수 없으니 자리를 주지 않고, 큰 묶음은 확률을 2바이트로 적어 메모리를 아낀다.
//   solve4 <말 수> <배 확률> <겨루는 판 수> [small]    small: 작은 묶음도 2바이트로 적어 오차를 재 본다
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>
using namespace std;

constexpr int DONE = 30, P = 31, TH = 6;
int step1(int at, bool first, int from) {
    if (at == DONE || at == 20) return DONE;
    if (first && at == 5) return 21;
    if (first && at == 10) return 26;
    if (at < 20) return at + 1;
    if (at == 22 || at == 27) return 23;
    if (at == 23) return !first && (from == 5 || from == 21 || from == 22) ? 24 : 28;
    if (at == 25) return 15;
    if (at == 29) return 20;
    return at + 1;
}
int go(int from, int n) { int at = from; for (int i = 0; i < n; i++) at = step1(at, i == 0, from); return at; }

struct Set { uint8_t k, p[4]; uint32_t mask; };   // 아직 나지 않은 말의 수, 정렬된 위치, 판에 선 칸
vector<Set> sets;
int base_[6];
uint32_t C[40][5];
double pr[6];
inline uint32_t rankOf(const Set &b, uint32_t mask) { // 상대가 선 칸을 뺀 나머지 칸으로 번호를 매긴다
    uint32_t x = 0;
    for (int i = 0; i < b.k; i++) { int p = b.p[i]; p -= popcount(mask & ((1u << p) - 1)); x += C[p + i][i + 1]; }
    return x;
}
int key(vector<int> a) {
    a.erase(remove(a.begin(), a.end(), DONE), a.end()); sort(a.begin(), a.end());
    Set s{(uint8_t)a.size(), {}, 0}; for (size_t i = 0; i < a.size(); i++) s.p[i] = a[i];
    return base_[s.k] + rankOf(s, 0);
}
struct Choice { int moved; int8_t from, to; bool stack; };
vector<Choice> choice;  // [말 묶음][던진 값][선택]
vector<int> sentHome;
struct Table { bool wide = false; vector<uint64_t> off; vector<float> f; vector<uint16_t> h; } T[5][5];
inline float look(int a, int b) {
    const Set &A = sets[a], &B = sets[b]; const Table &t = T[A.k][B.k];
    uint64_t i = t.off[a - base_[A.k]] + rankOf(B, A.mask);
    return t.wide ? t.f[i] : t.h[i] * (1 / 65535.f);
}
struct Move { int from, to, mine, theirs; bool cap, stack; };
inline int moves(int me, int op, int r, Move *out) {
    const Choice *c = &choice[(me * 6 + r) * 4]; int n = 0;
    for (; n < 4 && c[n].from >= 0; n++) {
        bool cap = c[n].to != DONE && (sets[op].mask >> c[n].to & 1);
        out[n] = {c[n].from, c[n].to, c[n].moved, cap ? sentHome[op * P + c[n].to] : op, cap, c[n].stack};
    }
    return n;
}
inline float after(const Move &m, int r) { // 옮긴 사람이 이길 확률
    if (!sets[m.mine].k) return 1;
    return r >= 4 || m.cap ? look(m.mine, m.theirs) : 1 - look(m.theirs, m.mine);
}
inline float solveOne(int a, int b) {
    Move m[4]; double x = 0;
    for (int r = 1; r <= 5; r++) { int n = moves(a, b, r, m); float best = 0; for (int i = 0; i < n; i++) best = max(best, after(m[i], r)); x += pr[r] * best; }
    return x;
}
// 한 묶음을 한 번 훑는다. 가까운 기억을 되풀이해 읽도록 작은 네모로 나누어 돈다.
// 돌려주는 값은 네모마다 낸 평균 변화의 크기. 2바이트 값의 무작위 반올림은 네모 안에서 서로 지워진다.
double sweep(int k, int l) {
    constexpr int TA = 32, TB = 64;
    Table &t = T[k][l]; int na = base_[k + 1] - base_[k], nb = base_[l + 1] - base_[l];
    atomic<int> next{(na - 1) / TA}; vector<thread> th; vector<array<double, 2>> res(TH);
    static atomic<uint32_t> seed{1};
    for (int w = 0; w < TH; w++) th.emplace_back([&, w] {
        uint64_t g = 0x9E3779B97F4A7C15ull * seed++; double sum = 0, cnt = 0;
        for (int ta; (ta = next--) >= 0;) {
            int a0 = ta * TA, a1 = min(na, a0 + TA); uint64_t cur[TA];
            for (int a = a0; a < a1; a++) cur[a - a0] = t.off[a + 1];
            for (int tb = (nb - 1) / TB; tb >= 0; tb--) {
                double diff = 0; int n = 0;
                for (int a = a1 - 1; a >= a0; a--) { uint32_t mask = sets[base_[k] + a].mask;
                    for (int b = min(nb, tb * TB + TB) - 1; b >= tb * TB; b--) {
                        if (mask & sets[base_[l] + b].mask) continue;
                        uint64_t i = --cur[a - a0]; float x = solveOne(base_[k] + a, base_[l] + b);
                        if (t.wide) { diff += x - t.f[i]; t.f[i] = x; }
                        else {
                            g ^= g << 13; g ^= g >> 7; g ^= g << 17;
                            uint16_t q = min(65535.f, x * 65535.f + (g >> 40) * (1 / 16777216.f));
                            diff += (q - t.h[i]) / 65535.0; t.h[i] = q;
                        }
                        n++;
                    } }
                if (n) sum += fabs(diff), cnt += n;
            }
        }
        res[w] = {sum, cnt}; });
    for (auto &x : th) x.join();
    double s = 0, n = 0; for (auto &r : res) s += r[0], n += r[1];
    return s / n;
}

const char *NAMES[] = {"최선", "아무렇게나", "앞선 말부터", "뒤의 말부터", "잡기 > 앞선 말", "잡기 > 뒤의 말", "잡기 > 업기 > 앞선 말",
                       "잡기 > 업기 > 뒤의 말", "잡기 > 지름길 > 업기 > 뒤의 말", "잡기 > 덜 잡힐 수", "잡기 > 지름길 > 업기 > 덜 잡힐 수"};
constexpr int POL = 11;
int left_[P];
double danger(const Move &m) {
    Move o[4]; double x = 0; if (!sets[m.mine].k) return 0;
    for (int r = 1; r <= 5; r++) { int n = moves(m.theirs, m.mine, r, o); for (int i = 0; i < n; i++) if (o[i].cap) { x += pr[r]; break; } }
    return x;
}
int choose(int pol, const Move *m, int n, int r, mt19937 *g) {
    int best = 0; double bv = -1e9;
    for (int i = 0; i < n; i++) {
        double front = -left_[m[i].from] / 100.0, v = 0; bool corner = m[i].to == 5 || m[i].to == 10 || m[i].to == 23;
        switch (pol) {
            case 0: v = after(m[i], r); break;
            case 1: v = (*g)() / 4294967296.0; break;
            case 2: v = front; break;
            case 3: v = -front; break;
            case 4: v = 4 * m[i].cap + front; break;
            case 5: v = 4 * m[i].cap - front; break;
            case 6: v = 4 * m[i].cap + 2 * m[i].stack + front; break;
            case 7: v = 4 * m[i].cap + 2 * m[i].stack - front; break;
            case 8: v = 8 * m[i].cap + 4 * corner + 2 * m[i].stack - front; break;
            case 9: v = 4 * m[i].cap - danger(m[i]) - front / 100; break;
            case 10: v = 8 * m[i].cap + 4 * corner + 2 * m[i].stack - danger(m[i]) - front / 100; break;
        }
        if (v > bv) bv = v, best = i;
    }
    return best;
}

int main(int c, char **v) {
    int N = atoi(v[1]); double flat = atof(v[2]); long games = atol(v[3]); bool small = c > 4 && !strcmp(v[4], "small");
    auto t0 = chrono::steady_clock::now(); auto sec = [&] { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
    for (int k = 1; k <= 4; k++) { double q = k == 2 ? 6 : k == 4 ? 1 : 4; pr[k] = q * pow(flat, k) * pow(1 - flat, 4 - k); }
    pr[5] = pow(1 - flat, 4);
    for (int n = 0; n < 40; n++) for (int k = 0; k < 5; k++) C[n][k] = k == 0 ? 1 : n == 0 ? 0 : C[n - 1][k - 1] + C[n - 1][k];
    for (int i = 0; i < P; i++) { int k = 0; for (int at = i; at != DONE; k++) at = step1(at, true, at); left_[i] = k; }
    left_[0] = 21;
    for (int k = 0; k <= N; k++) {
        base_[k] = sets.size(); int n = C[29 + k][k]; sets.resize(base_[k] + n);
        vector<int> a(k, 0);
        for (int i = 0; i < n; i++) {
            Set s{(uint8_t)k, {}, 0}; for (int j = 0; j < k; j++) { s.p[j] = a[j]; if (a[j]) s.mask |= 1u << a[j]; }
            sets[base_[k] + rankOf(s, 0)] = s;
            for (int j = k - 1; j >= 0; j--) if (a[j] < 29) { int x = a[j] + 1; for (; j < k; j++) a[j] = x; break; }
        }
        base_[k + 1] = sets.size();
    }
    int S = sets.size(); choice.assign((size_t)S * 24, {0, -1, 0, false}); sentHome.assign((size_t)S * P, -1);
    for (int s = 0; s < S; s++) {
        vector<int> a(sets[s].p, sets[s].p + sets[s].k); int k = a.size();
        for (int r = 1; r <= 5; r++) { int n = 0; for (int i = 0; i < k; i++) {
            int f = a[i]; if (i && a[i - 1] == f) continue;
            auto z = a; int to = go(f, r); if (f == 0) z[i] = to; else for (int &x : z) if (x == f) x = to;
            choice[(s * 6 + r) * 4 + n++] = {key(z), (int8_t)f, (int8_t)to, to != DONE && count(a.begin(), a.end(), to) > 0}; } }
        for (int f : a) if (f) { auto z = a; for (int &x : z) if (x == f) x = 0; sentHome[s * P + f] = key(z); }
    }
    uint64_t states = 0;
    for (int total = 2; total <= 2 * N; total++) for (int k = min(N, total - 1); 2 * k >= total; k--) {
        int l = total - k;
        for (auto [x, y] : {pair{k, l}, pair{l, k}}) {
            Table &t = T[x][y]; if (t.off.size()) continue;
            int nx = base_[x + 1] - base_[x]; t.off.resize(nx + 1);
            for (int a = 0; a < nx; a++) t.off[a + 1] = t.off[a] + C[29 - popcount(sets[base_[x] + a].mask) + y][y];
            t.wide = !small && x + y <= 6; if (t.wide) t.f.assign(t.off[nx], 0.5f); else t.h.assign(t.off[nx], 32768);
            states += t.off[nx];
        }
        double d = 1; int it = 0;
        for (; it < 150 && d > (T[k][l].wide ? 1e-8 : 1e-6); it++) {
            d = sweep(k, l); if (k != l) d = max(d, sweep(l, k));
            if (total >= 7) fprintf(stderr, "%d:%d %d번째 변화 %.2e, %.0f초\n", k, l, it + 1, d, sec());
        }
        fprintf(stderr, "묶음 %d:%d 판 %llu 반복 %d 변화 %.1e %.0f초\n", k, l, (unsigned long long)T[k][l].h.size() + T[k][l].f.size(), it, d, sec());
        if (k == N) { char name[40]; for (auto [x, y] : {pair{k, l}, pair{l, k}}) if (N == 4) { Table &t = T[x][y];
            snprintf(name, 40, "work/four_%d%d.bin", x, y); FILE *f = fopen(name, "wb");
            if (t.wide) fwrite(t.f.data(), 4, t.f.size(), f); else fwrite(t.h.data(), 2, t.h.size(), f); fclose(f); } }
    }
    printf("{\"말\":%d,\"배 확률\":%.2f,\"상태\":%llu,\"먼저 하는 쪽 승률\":%.5f", N, flat, (unsigned long long)states, look(base_[N], base_[N]));
    for (int n = 2; n <= N; n++) { // 상대 말이 모두 집에 있고 내 말 하나만 나가 있을 때, 새 말을 낼 때의 승률 - 나간 말을 옮길 때의 승률
        printf(",\n\"새 말 이득%s\":{", n == N ? "" : (" " + to_string(n)).c_str());
        for (int at = 1; at < DONE; at++) { vector<int> a(n, 0); a[0] = at; int me = key(a); printf("%s\"%d\":[", at > 1 ? "," : "", at);
            for (int r = 1; r <= 5; r++) { Move m[4]; moves(me, base_[n], r, m); printf("%s%.4f", r > 1 ? "," : "", after(m[0], r) - after(m[1], r)); } printf("]"); }
        printf("}");
    }
    if (games) {
        printf(",\n\"방침\":{");
        for (int pol = 0; pol < POL; pol++) {
            vector<long> win(TH, 0); vector<array<double, 24>> st(TH); vector<thread> t;
            for (int w = 0; w < TH; w++) t.emplace_back([&, w] {
                mt19937 g(1000 * pol + w); uniform_real_distribution<double> u; auto &z = st[w]; z.fill(0); Move m[4];
                for (long k = 0; k < games / TH; k++) {
                    int me = base_[N], op = base_[N], who = k & 1;
                    for (;;) {
                        double x = u(g); int r = 1; while (r < 5 && x >= pr[r]) x -= pr[r++];
                        int n = moves(me, op, r, m), ch = choose(who ? 0 : pol, m, n, r, &g);
                        if (!pol) {
                            bool cc = 0, cn = 0, sc = 0, sn = 0; for (int i = 0; i < n; i++) (m[i].cap ? cc : cn) = 1, (m[i].stack ? sc : sn) = 1;
                            z[0]++; if (n > 1) z[1]++;
                            if (cc && cn) z[2]++, z[3] += m[ch].cap;
                            if (sc && sn && !cc) z[4]++, z[5] += m[ch].stack;
                            if (n > 1 && m[0].from == 0 && !cc && !sc) z[6 + r]++, z[12 + r] += ch == 0; // 새 말을 낼 수도, 나간 말을 옮길 수도 있을 때
                        }
                        if (!sets[m[ch].mine].k) { win[w] += !who; break; }
                        if (r >= 4 || m[ch].cap) me = m[ch].mine, op = m[ch].theirs; else { me = m[ch].theirs; op = m[ch].mine; who ^= 1; }
                    }
                } });
            for (auto &x : t) x.join();
            long W = 0; for (long x : win) W += x; long G = games / TH * TH;
            if (!pol) { array<double, 24> z{}; for (auto &s : st) for (int i = 0; i < 24; i++) z[i] += s[i];
                printf("\"_\":{\"한 판 던지기\":%.2f,\"고를 것이 있던 비율\":%.4f,\"잡을 수 있을 때 잡음\":%.4f,\"업을 수 있을 때 업음\":%.4f,\"새 말을 고른 비율\":[", z[0] / G, z[1] / z[0], z[3] / z[2], z[5] / z[4]);
                for (int r = 1; r <= 5; r++) printf("%s%.4f", r > 1 ? "," : "", z[12 + r] / z[6 + r]);
                printf("]},"); }
            printf("%s\"%s\":%.4f", pol ? "," : "", NAMES[pol], (double)W / G);
        }
        printf("}");
    }
    printf("}\n"); fprintf(stderr, "끝 %.0f초\n", sec());
}

// 윷놀이를 끝까지 푼다. 상태마다 '지금 던질 사람이 이길 확률'을 구한다.
// 규칙: 던질 때마다 바로 말을 옮긴다. 윷과 모, 잡기는 한 번 더. 같은 칸의 내 말은 반드시 업는다.
//       모서리와 방에 서면 지름길로 간다. 참먹이를 지나쳐야 난다. 빽도는 없다.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <thread>
#include <vector>
#include <array>
using namespace std;

// 0 집, 1~20 바깥 길(5 모, 10 뒷모, 15 찌모, 20 참먹이), 21~22 모도·모개, 23 방, 24~25 속윷·속모,
// 26~27 뒷모도·뒷모개, 28~29 사려·안찌, 30 난 말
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
int go(int from, int n) {
    int at = from;
    for (int i = 0; i < n; i++) at = step1(at, i == 0, from);
    return at;
}

int N;
vector<array<uint8_t, 3>> sets;           // 정렬된 말 위치
vector<int> idx;                          // 위치 -> 번호
int target[P][6];
double pr[6];
int key(array<uint8_t, 3> a) { sort(a.begin(), a.begin() + N); int k = 0; for (int i = 0; i < N; i++) k = k * P + a[i]; return idx[k]; }

struct Move { int from, to, mine, theirs; bool cap, stack; };
int S;
vector<int> moved;    // [내 말][던진 값][몇 번째 선택] -> 새 번호, 선택은 서로 다른 위치
vector<int8_t> mfrom, mto;
vector<int> sentHome; // [말 묶음][칸] -> 그 칸의 말을 집으로 보낸 번호, 없으면 -1
int moves(int me, int op, int r, Move *out) {
    int n = 0;
    for (int c = 0; c < N; c++) {
        int k = (me * 6 + r) * 3 + c;
        if (mfrom[k] < 0) break;
        int to = mto[k], hit = sentHome[op * P + to];
        bool st = false;
        if (to != DONE) for (int i = 0; i < N; i++) st |= sets[me][i] == to;
        out[n++] = {mfrom[k], to, moved[k], hit >= 0 ? hit : op, hit >= 0, st};
    }
    return n;
}
vector<float> V;
inline double after(const Move &m, int r) { // 옮긴 사람이 이길 확률
    if (m.mine == S - 1) return 1;
    return (r >= 4 || m.cap) ? V[(size_t)m.mine * S + m.theirs] : 1 - V[(size_t)m.theirs * S + m.mine];
}
bool legal(int a, int b) {
    if (a == S - 1 || b == S - 1) return false;
    for (int i = 0; i < N; i++) for (int j = 0; j < N; j++)
        if (sets[a][i] && sets[a][i] != DONE && sets[a][i] == sets[b][j]) return false;
    return true;
}
template <class F> double sweep(F f) {
    vector<thread> t; vector<double> d(TH, 0);
    for (int w = 0; w < TH; w++) t.emplace_back([&, w] { for (int a = S - 1 - w; a >= 0; a -= TH) for (int b = S - 1; b >= 0; b--) if (legal(a, b)) d[w] = max(d[w], f(a, b)); });
    for (auto &x : t) x.join();
    return *max_element(d.begin(), d.end());
}

// 사람이 쓸 만한 방침. 값이 큰 수를 고른다.
const char *NAMES[] = {"최선", "아무렇게나", "앞선 말부터", "뒤의 말부터", "잡기 > 앞선 말", "잡기 > 뒤의 말", "잡기 > 업기 > 앞선 말",
                       "잡기 > 업기 > 뒤의 말", "잡기 > 지름길 > 업기 > 뒤의 말", "잡기 > 덜 잡힐 수", "잡기 > 지름길 > 업기 > 덜 잡힐 수"};
constexpr int POL = 11;
int left_[P]; // 최단 거리로 남은 칸
double danger(const Move &m) { // 옮긴 뒤 상대가 한 번 던져 내 말을 잡을 수 있을 확률
    Move o[3]; double x = 0;
    for (int r = 1; r <= 5; r++) { int n = moves(m.theirs, m.mine, r, o); for (int i = 0; i < n; i++) if (o[i].cap) { x += pr[r]; break; } }
    return x;
}
int choose(int pol, const Move *m, int n, int r, mt19937 *g) {
    int best = 0; double bv = -1e9;
    for (int i = 0; i < n; i++) {
        double front = -left_[m[i].from] / 100.0, v = 0;
        bool corner = m[i].to == 5 || m[i].to == 10 || m[i].to == 23;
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
    N = atoi(v[1]); double flat = atof(v[2]); long games = c > 3 ? atol(v[3]) : 0; // flat: 배가 나올 확률
    for (int k = 1; k <= 4; k++) { double q = k == 1 || k == 3 ? 4 : k == 2 ? 6 : 1; pr[k] = q * pow(flat, k) * pow(1 - flat, 4 - k); }
    pr[5] = pow(1 - flat, 4);
    for (int i = 0; i < P; i++) for (int r = 1; r <= 5; r++) target[i][r] = go(i, r);
    for (int i = 0; i < P; i++) { int k = 0; for (int at = i; at != DONE; k++) at = step1(at, true, at); left_[i] = k; }
    left_[0] = 21;
    int all = 1; for (int i = 0; i < N; i++) all *= P;
    idx.assign(all, -1);
    for (int k = 0; k < all; k++) { array<uint8_t, 3> a{}; int x = k; for (int i = N - 1; i >= 0; i--) a[i] = x % P, x /= P; if (is_sorted(a.begin(), a.begin() + N)) idx[k] = sets.size(), sets.push_back(a); }
    S = sets.size();
    moved.assign((size_t)S * 18, 0); mfrom.assign((size_t)S * 18, -1); mto.assign((size_t)S * 18, 0); sentHome.assign((size_t)S * P, -1);
    for (int s = 0; s < S; s++) {
        for (int r = 1; r <= 5; r++) { int n = 0; for (int i = 0; i < N; i++) {
            int f = sets[s][i]; if (f == DONE || (i && sets[s][i - 1] == f)) continue;
            auto a = sets[s]; int to = target[f][r];
            if (f == 0) a[i] = to; else for (int j = 0; j < N; j++) if (a[j] == f) a[j] = to;
            int k = (s * 6 + r) * 3 + n++; mfrom[k] = f; mto[k] = to; moved[k] = key(a); } }
        for (int i = 0; i < N; i++) { int f = sets[s][i]; if (!f || f == DONE) continue; auto a = sets[s]; for (int j = 0; j < N; j++) if (a[j] == f) a[j] = 0; sentHome[s * P + f] = key(a); }
    }
    V.assign((size_t)S * S, 0.5f);
    int it = 0; double d = 1;
    for (; it < 400 && d > 2e-7; it++) d = sweep([&](int a, int b) {
        Move m[3]; double x = 0;
        for (int r = 1; r <= 5; r++) { int n = moves(a, b, r, m); double best = 0; for (int i = 0; i < n; i++) best = max(best, after(m[i], r)); x += pr[r] * best; }
        double e = fabs(x - V[(size_t)a * S + b]); V[(size_t)a * S + b] = x; return e; });
    printf("{\"말\":%d,\"배 확률\":%.2f,\"상태\":%zu,\"반복\":%d,\"마지막 변화\":%.1e,\"먼저 하는 쪽 승률\":%.5f", N, flat, (size_t)S * S, it, d, V[0]);
    if (string(v[c - 1]) == "save") { FILE *f = fopen("work/value.bin", "wb"); fwrite(V.data(), 4, V.size(), f); fclose(f); }
    if (N > 1) { // 상대 말이 모두 집에 있고 내 말 하나만 나가 있을 때, 새 말을 낼 때의 승률 - 나간 말을 옮길 때의 승률
        printf(",\"새 말 이득\":{");
        for (int at = 1; at < DONE; at++) { array<uint8_t, 3> a{}; a[N - 1] = at; int me = key(a); printf("%s\"%d\":[", at > 1 ? "," : "", at);
            for (int r = 1; r <= 5; r++) { Move m[3]; moves(me, 0, r, m); printf("%s%.4f", r > 1 ? "," : "", after(m[0], r) - after(m[1], r)); } printf("]"); }
        printf("}");
    }
    if (games) {
        printf(",\"방침\":{");
        for (int pol = 0; pol < POL; pol++) { // 방침 대 최선. 절반씩 먼저 한다
            vector<long> win(TH, 0); vector<array<double, 8>> st(TH); vector<thread> t;
            for (int w = 0; w < TH; w++) t.emplace_back([&, w] {
                mt19937 g(1000 * pol + w); uniform_real_distribution<double> u; st[w].fill(0); Move m[3];
                for (long k = 0; k < games / TH; k++) {
                    int me = 0, op = 0, who = k & 1; // who 0: 방침 쪽
                    for (;;) {
                        double x = u(g); int r = 1; while (r < 5 && x >= pr[r]) x -= pr[r++];
                        int n = moves(me, op, r, m), ch = choose(who ? 0 : pol, m, n, r, &g);
                        if (!pol) { // 최선끼리 둘 때 세어 본다
                            bool cc = 0, cn = 0, sc = 0, sn = 0; for (int i = 0; i < n; i++) (m[i].cap ? cc : cn) = 1, (m[i].stack ? sc : sn) = 1;
                            st[w][0]++; if (n > 1) st[w][1]++;
                            if (cc && cn) st[w][2]++, st[w][3] += m[ch].cap;
                            if (sc && sn && !cc) st[w][4]++, st[w][5] += m[ch].stack;
                        }
                        if (m[ch].mine == S - 1) { win[w] += !who; break; }
                        if (r >= 4 || m[ch].cap) me = m[ch].mine, op = m[ch].theirs; else { me = m[ch].theirs; op = m[ch].mine; who ^= 1; }
                    }
                } });
            for (auto &x : t) x.join();
            long W = 0; for (long x : win) W += x; long G = games / TH * TH;
            if (!pol) { array<double, 8> z{}; for (auto &s : st) for (int i = 0; i < 8; i++) z[i] += s[i];
                printf("\"_\":{\"한 판 던지기\":%.2f,\"고를 것이 있던 비율\":%.4f,\"잡을 수 있을 때 잡음\":%.4f,\"업을 수 있을 때 업음\":%.4f},", z[0] / G, z[1] / z[0], z[2] ? z[3] / z[2] : 0, z[4] ? z[5] / z[4] : 0); }
            printf("%s\"%s\":%.4f", pol ? "," : "", NAMES[pol], (double)W / G);
        }
        printf("}");
    }
    printf("}\n");
}

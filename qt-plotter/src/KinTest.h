// Uji arah gerak: dari arah yang terlihat saat jog kanan dan atas, cari setelan mekanik yang benar.
// Rumusnya harus sama dengan esp-plotter/main/kin.h.
#pragma once
#include <cmath>

struct KinCfg {
    int kin = 0;      // 0 = CoreXY, 1 = XY biasa
    int swapXY = 0, invA = 0, invB = 0;
};

// arah: 0 kanan, 1 kanan-atas, 2 atas, 3 kiri-atas, 4 kiri, 5 kiri-bawah, 6 bawah, 7 kanan-bawah
inline int kinDirIndex(double x, double y) {
    const int i = int(std::lround(std::atan2(y, x) / (3.14159265358979323846 / 4)));
    return (i + 8) % 8;
}

// Arah fisik yang terlihat bila firmware memakai setelan 'cur', sedangkan setelan yang benar untuk mesin adalah 'truth'.
inline int kinObserved(const KinCfg& cur, const KinCfg& truth, double x, double y) {
    // perintah (x,y) -> sinyal motor memakai setelan sekarang
    const double u = cur.swapXY ? y : x, v = cur.swapXY ? x : y;
    double a = cur.kin ? u : u + v, b = cur.kin ? v : u - v;
    if (cur.invA) a = -a;
    if (cur.invB) b = -b;
    // sinyal motor -> gerak fisik menurut mesin yang sebenarnya
    if (truth.invA) a = -a;
    if (truth.invB) b = -b;
    const double p = truth.kin ? a : (a + b) / 2, q = truth.kin ? b : (a - b) / 2;
    return truth.swapXY ? kinDirIndex(q, p) : kinDirIndex(p, q);
}

// seenRight / seenUp: arah yang terlihat saat jog kanan / atas. false = tidak ada setelan yang cocok (cek perangkat keras).
inline bool kinSolve(const KinCfg& cur, int seenRight, int seenUp, KinCfg* out) {
    int best = 99;
    for (int n = 0; n < 16; n++) {
        const KinCfg t{(n >> 3) & 1, (n >> 2) & 1, (n >> 1) & 1, n & 1};
        if (kinObserved(cur, t, 1, 0) != seenRight || kinObserved(cur, t, 0, 1) != seenUp) continue;
        const int diff = 4 * (t.kin != cur.kin) + (t.swapXY != cur.swapXY) + (t.invA != cur.invA) + (t.invB != cur.invB);
        if (diff < best) { best = diff; *out = t; }   // pilih yang paling sedikit mengubah setelan
    }
    return best < 99;
}

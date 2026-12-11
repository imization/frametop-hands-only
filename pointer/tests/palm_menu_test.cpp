#include "../helper/palm_menu.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace palm_menu;

static int g_checks = 0;
#define CHECK(c) do { ++g_checks; if (!(c)) { std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); std::abort(); } } while (0)

// A flat open hand's landmarks (MediaPipe's order, only the wrist and knuckles matter here), the
// fingers up (+y), 40 cm ahead of a head at the origin looking down -z. A right hand with the
// palm toward the head has its index finger to the right (+x); the left is the mirror image.
// `turn`: 0 the palm toward the head (+z), 180 away from it, 90 toward the ceiling (rotated about x).
// (renderer/tests/handview_test.cpp checks the same convention against handskin's demo hands.)
static void Open(bool right, double turnDeg, float p[21][3]) {
    const double knuckle[5][3] = {{0, 0, 0}, {0.030, 0.090, 0}, {0.008, 0.095, 0}, {-0.014, 0.090, 0}, {-0.034, 0.080, 0}};
    const int at[5] = {0, 5, 9, 13, 17};
    std::memset(p, 0, 21 * 3 * sizeof(float));
    for (int i = 0; i < 21; ++i) {   // everything else on the middle finger's line: unused
        p[i][1] = 0.12f;
    }
    const double a = turnDeg * M_PI / 180, c = std::cos(a), s = std::sin(a);
    for (int k = 0; k < 5; ++k) {
        double x = knuckle[k][0] * (right ? 1 : -1), y = knuckle[k][1], z = knuckle[k][2];
        const double y2 = y * c - z * s, z2 = y * s + z * c;   // about x
        p[at[k]][0] = float(x), p[at[k]][1] = float(y2 - 0.10), p[at[k]][2] = float(z2 - 0.40);
    }
}

int main() {
    const V head{0, 0, 0};
    // the palm normal follows the way the palm is turned, for both hands
    for (bool right : {false, true}) {
        float toward[21][3], away[21][3], up[21][3];
        Open(right, 0, toward), Open(right, 180, away), Open(right, 90, up);
        const double a = FacingDeg(toward, right, head), b = FacingDeg(away, right, head), c = FacingDeg(up, right, head);
        std::printf("%s hand: palm toward %.0f deg, away %.0f deg, up %.0f deg\n", right ? "right" : "left", a, b, c);
        CHECK(a < 30);
        CHECK(b > 150);
        CHECK(c > 70 && c < 130);
    }

    // a pinch begins: only with the palm toward the head, settled, and out of cooldown
    float toward[21][3], away[21][3];
    Open(true, 0, toward), Open(true, 180, away);
    int64_t t = 1'000'000'000;
    {
        Detector d;
        CHECK(!d.Update(1, toward, true, head, 0, t));              // the first sample only seeds the counter
        t += 30'000'000;
        CHECK(!d.Update(1, toward, true, head, 0, t));
        t += 120'000'000;
        CHECK(d.Update(1, toward, true, head, 1, t));               // palm toward, settled: the menu
        t += 30'000'000;
        CHECK(!d.Update(1, toward, true, head, 1, t));              // the same pinch: once
        t += 200'000'000;
        CHECK(!d.Update(1, toward, true, head, 2, t));              // another pinch inside the cooldown
        t += 1'300'000'000;
        CHECK(!d.Update(1, toward, true, head, 2, t));
        CHECK(d.Update(1, toward, true, head, 3, t + 30'000'000));  // after it
    }
    {
        Detector d;                                                    // palm away: a click, not the menu
        d.Update(1, away, true, head, 0, t);
        for (int i = 1; i <= 10; ++i) CHECK(!d.Update(1, away, true, head, i, t += 150'000'000));
    }
    {
        Detector d;                                                    // turned toward the head only at the pinch
        d.Update(1, away, true, head, 0, t);
        t += 150'000'000;
        CHECK(!d.Update(1, toward, true, head, 1, t));              // not settled yet
        t += 150'000'000;
        CHECK(!d.Update(1, toward, true, head, 1, t));              // settled but no pinch begins
        CHECK(d.Update(1, toward, true, head, 2, t + 20'000'000));
    }
    {
        Detector d;                                                    // a lost hand forgets it faced the head
        d.Update(0, nullptr, false, head, 0, t);
        float left[21][3];
        Open(false, 0, left);
        t += 100'000'000;
        d.Update(0, left, false, head, 0, t);
        t += 150'000'000;
        d.Update(0, nullptr, false, head, 0, t);
        t += 20'000'000;
        CHECK(!d.Update(0, left, false, head, 1, t));               // back and pinching at once: not settled
        t += 150'000'000;
        CHECK(!d.Update(0, left, false, head, 1, t));
    }
    {
        Detector d;                                                    // too far from the head: not a palm to it
        float far[21][3];
        std::memcpy(far, toward, sizeof far);
        for (auto &pt : far) pt[2] -= 2.0f;
        d.Update(1, far, true, head, 0, t);
        t += 200'000'000;
        d.Update(1, far, true, head, 0, t);
        CHECK(!d.Update(1, far, true, head, 1, t += 20'000'000));
    }
    std::printf("palm menu: %d checks, 0 failed\n", g_checks);
    return 0;
}

// The menu gesture: touch the thumb and index fingertips while the palm faces the headset (Meta
// Quest's "palm pinch") and SteamVR's menu toggles. A pinch with the palm turned away stays a
// click on the pointer's ray (fh-input.cpp); this only decides which is which.
//
// Landmarks are MediaPipe's (handcut::Hand::p): 0 wrist, 5 index knuckle, 9 middle knuckle,
// 17 little knuckle, all in the room. The palm's normal is the cross of wrist->index and
// wrist->little knuckles, flipped for the left hand, which points out of the palm for both.
// No OpenVR here (tests use it).
#pragma once

#include "pointer_rotation.h"

#include <cstdint>

namespace palm_menu {

using pointer_pose::Cross;
using pointer_pose::Dot;
using pointer_pose::Length;
using pointer_pose::V;

struct Params {
    double enterDeg = 50;                   // the palm faces the head within this angle...
    double exitDeg = 65;                    // ...and stops facing it past this one (no flicker)
    int64_t settleNs = 100'000'000;         // it must have faced the head this long before the pinch
    int64_t cooldownNs = 1'200'000'000;     // between two menu gestures
    double minRange = 0.10, maxRange = 0.90;   // the palm's distance from the head, m
};

// The palm's centre and the unit normal out of it. False if the landmarks are degenerate.
inline bool Palm(const float p[21][3], bool right, V &centre, V &normal) {
    auto at = [&](int i) { return V{p[i][0], p[i][1], p[i][2]}; };
    const V wrist = at(0), index = at(5), middle = at(9), little = at(17);
    V n = Cross(index - wrist, little - wrist) * (right ? 1.0 : -1.0);
    const double length = Length(n);
    if (!(length > 1e-7) || !std::isfinite(length)) return false;
    normal = n * (1 / length);
    centre = (wrist + index + middle + little) * 0.25;
    return true;
}

// The angle between the palm's normal and the way to the head, degrees; 180 if there's no palm.
inline double FacingDeg(const float p[21][3], bool right, V head) {
    V centre, normal;
    if (!Palm(p, right, centre, normal)) return 180;
    const V to = head - centre;
    const double d = Length(to);
    if (!(d > 1e-6)) return 180;
    return std::acos(std::clamp(Dot(normal, to * (1 / d)), -1.0, 1.0)) * 180 / M_PI;
}

// One per helper: feed it each hand every tick.
class Detector {
public:
    explicit Detector(Params params = {}) : k_(params) {}
    void SetParams(const Params &params) { k_ = params; }

    // `p`: the side's measured hand (null if there's none), `begins`: that side's pinch counter
    // (hands.pinch(side).begins), `head`: the head's position. True once for each pinch that
    // begins with the palm held toward the head.
    bool Update(int side, const float (*p)[3], bool right, V head, uint32_t begins, int64_t now) {
        Side &s = side_[side & 1];
        const bool began = s.seeded && begins != s.begins;
        s.begins = begins;
        s.seeded = true;
        if (!p) return s.facing = false;
        V centre, normal;
        const double range = Palm(p, right, centre, normal) ? Length(head - centre) : -1;
        const bool inRange = range >= k_.minRange && range <= k_.maxRange;
        const double deg = inRange ? FacingDeg(p, right, head) : 180;
        if (!s.facing && deg <= k_.enterDeg) s.facing = true, s.since = now;
        else if (s.facing && deg > k_.exitDeg) s.facing = false;
        if (!began || !s.facing || now - s.since < k_.settleNs) return false;
        if (last_ && now - last_ < k_.cooldownNs) return false;
        last_ = now;
        return true;
    }

private:
    struct Side {
        bool facing = false, seeded = false;
        int64_t since = 0;
        uint32_t begins = 0;
    };
    Params k_;
    Side side_[2];
    int64_t last_ = 0;
};

}  // namespace palm_menu

// Is a hand's physical controller picked up? One verdict per side, with no OpenVR in it (tests use
// it; controllerscan.h feeds it from SteamVR). While a controller is held, its side's hand is not
// tracked for anything: not drawn (handview.cpp), no pointer, clicks or menu gesture (fh-input.cpp).
// The other side is judged alone. Picking it up counts after a moment of use (a bump on the table
// is not), putting it down only after a few seconds without (a held controller's idle blips are
// not): the hand comes back when the controller has been down that long.
#pragma once

#include <cstdint>

namespace controllerhold {

struct Params {
    int64_t pickupNs = 200'000'000;    // in use this long: held
    int64_t putdownNs = 3'000'000'000; // not in use this long: down
};

class Side {
public:
    explicit Side(Params k = {}) : k_(k) {}
    void SetParams(const Params &k) { k_ = k; }

    // `active`: the controller is in use now (SteamVR's user-interaction level). A side with
    // no controller is never active. Call it regularly; returns held().
    bool Update(bool active, int64_t now) {
        if (active != last_) last_ = active, since_ = now;
        if (!held_ && active && now - since_ >= k_.pickupNs) held_ = true;
        else if (held_ && !active && now - since_ >= k_.putdownNs) held_ = false;
        return held_;
    }
    bool held() const { return held_; }
    void Reset() { held_ = last_ = false, since_ = 0; }

private:
    Params k_;
    bool held_ = false, last_ = false;
    int64_t since_ = 0;
};

}  // namespace controllerhold

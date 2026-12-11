// Which of the physical controllers SteamVR has are in use, per hand side, for controllerhold.h.
// "In use" is SteamVR's own activity level for the device (k_EDeviceActivityLevel_UserInteraction:
// it is held or moving, as SteamVR's idle and standby decide). FrameHands' own virtual pointer
// (controller type "fh_pointer") is not a controller here: it follows the tracked hand.
// The device list is read once a second, the activity levels ten times a second.
#pragma once

#include "controllerhold.h"

#include <openvr.h>

#include <cstring>
#include <vector>

namespace controllerhold {

class Scanner {
public:
    // `enabled` false: nothing is ever held. Cheap to call every frame.
    void Update(int64_t now, bool enabled) {
        if (!enabled) {
            side_[0].Reset(), side_[1].Reset();
            return;
        }
        if (now - listedAt_ >= 1'000'000'000) {
            listedAt_ = now;
            List();
        }
        if (now - sampledAt_ < 100'000'000) return;
        sampledAt_ = now;
        bool active[2] = {false, false};
        for (int s = 0; s < 2; ++s)
            for (vr::TrackedDeviceIndex_t i : devices_[s])
                if (vr::VRSystem()->IsTrackedDeviceConnected(i) &&
                    vr::VRSystem()->GetTrackedDeviceActivityLevel(i) == vr::k_EDeviceActivityLevel_UserInteraction)
                    active[s] = true;
        for (int s = 0; s < 2; ++s) side_[s].Update(active[s], now);
    }
    bool held(int side) const { return side_[side & 1].held(); }

private:
    void List() {
        devices_[0].clear(), devices_[1].clear();
        for (vr::TrackedDeviceIndex_t i = 1; i < vr::k_unMaxTrackedDeviceCount; ++i) {
            if (vr::VRSystem()->GetTrackedDeviceClass(i) != vr::TrackedDeviceClass_Controller) continue;
            char type[64] = {};
            vr::VRSystem()->GetStringTrackedDeviceProperty(i, vr::Prop_ControllerType_String, type, sizeof type);
            if (!std::strcmp(type, "fh_pointer")) continue;
            const auto role = vr::VRSystem()->GetControllerRoleForTrackedDeviceIndex(i);
            if (role == vr::TrackedControllerRole_LeftHand) devices_[0].push_back(i);
            else if (role == vr::TrackedControllerRole_RightHand) devices_[1].push_back(i);
        }
    }
    Side side_[2];
    std::vector<vr::TrackedDeviceIndex_t> devices_[2];
    int64_t listedAt_ = INT64_MIN / 2, sampledAt_ = INT64_MIN / 2;
};

}  // namespace controllerhold

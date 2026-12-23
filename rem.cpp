#include "rem.h"
#include <algorithm>
Character::Frame Rem::frame() const {
    switch (current) {
    case Walking: {
        constexpr Frame seq[]{Walk1,Walk2,Walk3,Walk4,Walk5,Walk6};
        return seq[static_cast<int>(elapsed/.12)%6];
    }
    case BackingUp: {
        constexpr Frame seq[]{BackingUp1,BackingUp2,BackingUp3,BackingUp4,BackingUp5,BackingUp6};
        return seq[static_cast<int>(elapsed/.13)%6];
    }
    case JumpPrep: return Jump1;
    case Airborne:
        if (velocity>320) return Jump2;
        if (velocity>70) return Jump3;
        if (velocity>-180) return Jump4;
        return Jump5;
    case Landing: return elapsed<.05 ? Jump6 : Jump7;
    default: return Idle;
    }
}

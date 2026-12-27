#pragma once

#include "base.h"

namespace hexapod {

    //
    // Kinematics of one leg, in the local coordinate system of the leg:
    // origin = leg root, +x = outward, +z = up.
    // Angles in degree: body, thigh, foot.
    //
    // No Arduino dependency, so it can be tested on a PC.
    //
    Point3D forwardKinematics(const float angles[kJointCount]);

    // A target out of reach gives the leg stretched toward the target.
    void inverseKinematics(const Point3D& tip, float angles[kJointCount]);

}

#include "kinematics.h"
#include "config.h"
#include "math_util.h"

#include <cmath>

using namespace hexapod::config;

namespace hexapod {

    namespace {
        const float kHalfPi = kPi / 2;
    }

    Point3D forwardKinematics(const float angles[kJointCount]) {
        float radian[kJointCount];
        for (int i = 0; i < kJointCount; i++)
            radian[i] = kPi * angles[i] / 180;

        const float thigh = radian[JOINT_THIGH];
        const float foot = radian[JOINT_THIGH] + radian[JOINT_FOOT] - kHalfPi;
        const float x = kLegJoint1ToJoint2 + std::cos(thigh) * kLegJoint2ToJoint3 + std::cos(foot) * kLegJoint3ToTip;

        return Point3D(
            kLegRootToJoint1 + std::cos(radian[JOINT_BODY]) * x,
            std::sin(radian[JOINT_BODY]) * x,
            std::sin(thigh) * kLegJoint2ToJoint3 + std::sin(foot) * kLegJoint3ToTip);
    }

    void inverseKinematics(const Point3D& tip, float angles[kJointCount]) {
        float x = tip.x_ - kLegRootToJoint1;
        float y = tip.y_;

        angles[JOINT_BODY] = std::atan2(y, x) * 180 / kPi;

        // triangle joint 2, joint 3, tip in the plane of the leg
        x = std::sqrt(x*x + y*y) - kLegJoint1ToJoint2;
        y = tip.z_;
        const float ar = std::atan2(y, x);
        const float lr2 = x*x + y*y;
        float lr = std::sqrt(lr2);
        if (lr < 1e-3f)     // tip at joint 2: avoid division by zero
            lr = 1e-3f;
        // clamp cosine values: a target out of reach would otherwise
        // make acos() return NaN -> leg is stretched toward the target instead
        const float a1 = std::acos(clamp((lr2 + kLegJoint2ToJoint3*kLegJoint2ToJoint3 - kLegJoint3ToTip*kLegJoint3ToTip)/(2*kLegJoint2ToJoint3*lr), -1, 1));
        const float a2 = std::acos(clamp((lr2 - kLegJoint2ToJoint3*kLegJoint2ToJoint3 + kLegJoint3ToTip*kLegJoint3ToTip)/(2*kLegJoint3ToTip*lr), -1, 1));
        angles[JOINT_THIGH] = (ar + a1) * 180 / kPi;
        angles[JOINT_FOOT] = 90 - ((a1 + a2) * 180 / kPi);
    }

}

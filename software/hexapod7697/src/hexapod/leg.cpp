#include "leg.h"
#include "config.h"
#include "debug.h"
#include "kinematics.h"
#include "math_util.h"

#include <cmath>

using namespace hexapod::config;

namespace hexapod {

    namespace {
        const double k45 = 0.7071;      // sin and cos of 45 degree
    }

    const Leg::Mount Leg::kMounts[kLegCount] = {
        {  kLegMountOtherX,      kLegMountOtherY,  k45,  k45 },    // front right,  45 degree
        {  kLegMountLeftRightX,  0,                1,    0   },    // right,         0 degree
        {  kLegMountOtherX,     -kLegMountOtherY,  k45, -k45 },    // rear right,  -45 degree
        { -kLegMountOtherX,     -kLegMountOtherY, -k45, -k45 },    // rear left,  -135 degree
        { -kLegMountLeftRightX,  0,               -1,    0   },    // left,        180 degree
        { -kLegMountOtherX,      kLegMountOtherY, -k45,  k45 },    // front left,  135 degree
    };

    Leg::Leg(int legIndex):
        mount_(kMounts[legIndex]),
        servos_{{legIndex, JOINT_BODY}, {legIndex, JOINT_THIGH}, {legIndex, JOINT_FOOT}}
    {
    }

    Point3D Leg::toLocal(const Point3D& world) const {
        const float x = world.x_ - mount_.x;
        const float y = world.y_ - mount_.y;
        return Point3D(x * mount_.cos + y * mount_.sin, y * mount_.cos - x * mount_.sin, world.z_);
    }

    Point3D Leg::toWorld(const Point3D& local) const {
        const float x = local.x_ * mount_.cos - local.y_ * mount_.sin;
        const float y = local.x_ * mount_.sin + local.y_ * mount_.cos;
        return Point3D(x + mount_.x, y + mount_.y, local.z_);
    }

    void Leg::moveTip(const Point3D& to) {
        if (!(to == tipPos_))
            setTip(to, toLocal(to));
    }

    void Leg::moveTipLocal(const Point3D& to) {
        if (!(to == tipPosLocal_))
            setTip(toWorld(to), to);
    }

    void Leg::moveRaised(const Point3D& ground, const float angles[kJointCount], float part) {
        float mixed[kJointCount];
        inverseKinematics(toLocal(ground), mixed);
        for (int i = 0; i < kJointCount; i++)
            mixed[i] = mix(mixed[i], angles[i], part);
        moveTipLocal(forwardKinematics(mixed));
    }

    void Leg::off() {
        for (auto& servo : servos_)
            servo.off();
        // NaN is not equal to any position, so the next move is not skipped
        tipPos_ = Point3D(NAN, NAN, NAN);
        tipPosLocal_ = tipPos_;
    }

    void Leg::setTip(const Point3D& world, const Point3D& local) {
        float angles[kJointCount];
        inverseKinematics(local, angles);
        LOG_DEBUG("move: (%f,%f,%f)", angles[0], angles[1], angles[2]);
        for (int i = 0; i < kJointCount; i++)
            servos_[i].setAngle(angles[i]);
        tipPos_ = world;
        tipPosLocal_ = local;
    }

}

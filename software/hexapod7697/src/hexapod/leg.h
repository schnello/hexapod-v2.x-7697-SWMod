#pragma once

#include "base.h"
#include "servo.h"

namespace hexapod {

    //
    // One leg: foot positions in, servo angles out.
    //
    //   world: origin = body center, +x = right, +y = forward, +z = up
    //   local: origin = leg root, +x = outward, see kinematics.h
    //
    class Leg {
    public:
        Leg(int legIndex);

        // move the foot tip, world coordinate system
        void moveTip(const Point3D& to);

        // move the foot tip, local coordinate system
        void moveTipLocal(const Point3D& to);

        // move from the foot position on the ground (world) to the given joint
        // angles, part: 0 = on the ground, 1 = at the angles
        void moveRaised(const Point3D& ground, const float angles[kJointCount], float part);

        // switch the servos off, the next move is always sent
        void off();

        Servo& servo(int jointIndex) { return servos_[jointIndex]; }

    private:
        Point3D toLocal(const Point3D& world) const;
        Point3D toWorld(const Point3D& local) const;
        void setTip(const Point3D& world, const Point3D& local);

    private:
        // where and in which direction the leg is mounted
        struct Mount {
            float x;
            float y;
            double cos;     // direction of the leg, angle CCW from the +x axis
            double sin;
        };
        static const Mount kMounts[kLegCount];

        const Mount& mount_;
        Servo servos_[kJointCount];

        // last position, a move to the same position is not sent again
        Point3D tipPos_;
        Point3D tipPosLocal_;
    };

}

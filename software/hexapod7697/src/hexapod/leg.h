#pragma once

#include "base.h"
#include "servo.h"

#include <functional>

namespace hexapod {

    class Leg {
    public:
        Leg(int legIndex);
        virtual ~Leg();

        // coordinate system translation
        void translateToLocal(const Point3D& world, Point3D& local);
        void translateToWorld(const Point3D& local, Point3D& world);

        void setJointAngle(float angle[3]);

        // world coordinate system (default)
        void moveTip(const Point3D& to);
        const Point3D& getTipPosition(void);

        // local coordinate system version
        void moveTipLocal(const Point3D& to);
        const Point3D& getTipPositionLocal(void);

        // move from the foot position on the ground (world) to the given joint
        // angles, part: 0 = on the ground, 1 = at the angles
        void moveRaised(const Point3D& ground, const float angle[3], float part);

        // switch the servos off, the next move is always sent
        void off(void);

        // 
        Servo* get(int partIndex) {
            return servos_[partIndex];
        }

    private:
        // Local coorinate system
        static void _forwardKinematics(float angle[3], Point3D& out);
        static void _inverseKinematics(const Point3D& to, float angles[3]);
        void _move(const Point3D& to);

    private:
        int index_;
        Servo* servos_[3];
        Point3D mountPosition_;
        std::function<void(const Point3D& src, Point3D& dest)> localConv_;
        std::function<void(const Point3D& src, Point3D& dest)> worldConv_;

        Point3D tipPos_;
        Point3D tipPosLocal_;

    };

}
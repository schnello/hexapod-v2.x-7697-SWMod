#pragma once

namespace hexapod {

    const int kLegCount = 6;
    const int kJointCount = 3;

    // clockwise seen from above
    enum LegIndex {
        LEG_FRONT_RIGHT = 0,
        LEG_RIGHT,
        LEG_REAR_RIGHT,
        LEG_REAR_LEFT,
        LEG_LEFT,
        LEG_FRONT_LEFT
    };

    enum JointIndex {
        JOINT_BODY = 0,
        JOINT_THIGH,
        JOINT_FOOT
    };

    class Point3D {
    public:
        Point3D() = default;
        Point3D(float x, float y, float z): x_{x}, y_{y}, z_{z} {
        }

    public:
        float x_;
        float y_;
        float z_;
    };

    inline Point3D operator-(const Point3D &lhs, const Point3D &rhs) {
        return Point3D(lhs.x_ - rhs.x_, lhs.y_ - rhs.y_, lhs.z_ - rhs.z_);
    }

    inline Point3D operator*(const Point3D &lhs, const float& b) {
        return Point3D(lhs.x_ * b, lhs.y_ * b, lhs.z_ * b);
    }

    inline Point3D& operator +=(Point3D& a, const Point3D& b) {
        a.x_ += b.x_;
        a.y_ += b.y_;
        a.z_ += b.z_;
        return a;
    }

    inline bool operator ==(const Point3D &a, const Point3D &b) {
        return (a.x_ == b.x_) && (a.y_ == b.y_) && (a.z_ == b.z_);
    }

    class Locations {
    public:
        Locations() = default;
        Locations(const Point3D& foreRight, const Point3D& right, const Point3D& hindRight, const Point3D& hindLeft, const Point3D& left, const Point3D& foreLeft):
            points_{foreRight, right, hindRight, hindLeft, left, foreLeft} {
        }

        const Point3D& get(int index) const {
            return points_[index];
        }

        Point3D& at(int index) {
            return points_[index];
        }

        Locations operator-(const Locations &b) const {
            return Locations{
                points_[0] - b.points_[0], points_[1] - b.points_[1], points_[2] - b.points_[2],
                points_[3] - b.points_[3], points_[4] - b.points_[4], points_[5] - b.points_[5],
            };
        }

        Locations operator*(const float& b) const {
            return Locations{
                points_[0] * b, points_[1] * b, points_[2] * b,
                points_[3] * b, points_[4] * b, points_[5] * b,
            };
        }

        Locations& operator +=(const Locations& b) {
            for (int i = 0; i < kLegCount; i++)
                points_[i] += b.points_[i];
            return *this;
        }
    private:
        Point3D points_[kLegCount];
    };
}

#pragma once

namespace hexapod { 

    namespace config {
        // all below definition use unit: mm
        const float kLegMountLeftRightX = 29.87;
        const float kLegMountOtherX = 22.41;
        const float kLegMountOtherY = 55.41;
        
        const float kLegRootToJoint1 = 20.75;
        const float kLegJoint1ToJoint2 = 28.0;
        const float kLegJoint2ToJoint3 = 42.6;
        const float kLegJoint3ToTip = 89.07;


        // timing setting. unit: ms
        const int movementInterval = 5;
        const int movementSwitchDuration = 150;

        // Stand up slowly after power on: start with the body lowered
        // (feet at their standby position), then rise to standby height.
        // 28 mm is close to the limit of the thigh joint (31 mm, pathTool).
        const float kStandUpLower = 28.0;         // mm, body lower than standby at start
        const int kStandUpDuration = 2000;        // ms, rising time
        const int kStandUpSettle = 500;           // ms, servos reach the sitting pose first

        // Real-time gait (stick control), see gait.cpp
        //
        // Reach limits were computed with the leg kinematics and joint
        // limits (pathTool). A lifted foot can hardly move toward the body,
        // so the lift is additionally limited by how far the foot is inside
        // its neutral position (table in gait.cpp).
        const float kGaitHalfStrideMax = 40.0;    // mm, foot offset from neutral at touchdown
        const float kGaitReachMax = 48.0;         // mm, safety clamp for feet on the ground
        const float kGaitLift = 25.0;             // mm, nominal foot lift during swing
        const float kGaitSwingTimeMin = 0.20;     // s, fastest swing of a leg (servo speed)
        // Tripod gait (3 legs on the ground) is off: there the middle leg
        // carries ~59 % of the weight, its thigh servo is at ~76 % of stall
        // torque. Without it at least 4 legs stand on the ground.
        // With tripod: kGaitMaxSpeed 350, kGaitMaxTurn 1.6
        const bool kGaitTripod = false;
        const float kGaitMaxSpeed = 200.0;        // mm/s at full stick (forward / sideways)
        const float kGaitMaxTurn = 1.2;           // rad/s at full stick (~70 deg/s)
        const float kGaitAccel = 800.0;           // mm/s^2, speed ramp
        const float kGaitTurnAccel = 5.0;         // rad/s^2, turn rate ramp
    }

}
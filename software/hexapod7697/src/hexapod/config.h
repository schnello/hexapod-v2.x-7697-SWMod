#pragma once

// 1 = servo test firmware: always starts in the servo test, never walks,
//     ignores the calibration in the flash and does not change it.
// 0 = normal firmware
#ifndef SERVO_TEST_ONLY
#define SERVO_TEST_ONLY 0
#endif

// shown in the setting mode, change it for every release (max. 15 bytes)
#if SERVO_TEST_ONLY
#define FIRMWARE_VERSION "TEST 26-12-28g"
#else
#define FIRMWARE_VERSION "FW 2026-12-28g"
#endif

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


        // The calibration in the flash belongs to one set of servos / servo arms.
        // If the number stored with it differs, it is deleted once at the next
        // start (old values go to the serial log). 2: new servos, 0 degree =
        // same pulse for all joints. Do not change it for normal updates.
        const int kCalibrationVersion = 2;

        // timing setting. unit: ms
        const int movementInterval = 5;
        const int movementSwitchDuration = 150;

        // Setting mode: speed of a servo on the way to its test angle.
        // At power on the legs are assumed to be in the start pose of the normal
        // mode. They are sent there first (at full speed if they are somewhere
        // else, the servos do not report their position), then they move slowly
        // to 0 degree.
        const float kCalibrationSpeed = 90.0;     // degree/s
        const float kCalibrationStartSpeed = 30.0;    // degree/s, from the start pose to 0 degree
        const int kCalibrationStartWait = 1000;   // ms in the start pose
        const int kCalibrationMaxStep = 100;      // ms, longest time step (a blocked loop must not cause a jump)

        // Lying and standing up, see posture.h
        //
        // Reach: horizontal distance joint 1 to foot tip, Z: foot tip above (+)
        // or below (-) the joints. While lying the bottom plate is about 22 mm
        // below the joints, so at kRestZ the feet are about 20 mm above the ground.
        const float kStandReach = kLegJoint1ToJoint2 + kLegJoint2ToJoint3*0.8660f + kLegJoint3ToTip*0.2588f;    // standby
        const float kStandZ = -(kLegJoint3ToTip*0.9659f - kLegJoint2ToJoint3*0.5f);
        const float kRestReach = 155.5;           // mm, stretched: thigh +20, foot +59 degree
        const float kRestZ = -2.4;                // mm
        // Feet are put down here. Closer to the body the thigh joint would get
        // to its limit (75 degree at 110 mm), farther out the load is higher.
        const float kRestFootReach = 115.0;       // mm, thigh +70 degree at kRestFootZ
        const float kRestFootZ = -12.0;           // mm, about 10 mm above the ground
        const float kRestStepLift = 20.0;         // mm, foot lift when stepping to standby
        const int kRestLegDelay = 80;             // ms, legs start one after the other (peak current)
        const int kRestSettle = 500;              // ms, servos reach the stretched pose
        const int kRestPullDuration = 2500;       // ms, feet move inward in the air (peak 45 degree/s)
        const int kStandUpDuration = 3000;        // ms, body rises (peak 30 degree/s)
        const int kRestStepDuration = 1500;       // ms, each of the 3 leg pairs (peak 65 degree/s)

        // Body height, adjusted by the remote (0 = standby). The feet stay where
        // they are, all legs lift or lower the body together. Range: walking
        // is still possible (kReach in gait.cpp ends here).
        const float kHeightMin = -10.0;           // mm, thigh limit when a foot is lifted
        const float kHeightMax = 25.0;            // mm, foot limit when a leg is stretched out
        const float kHeightSpeed = 15.0;          // mm/s

        // Look: the body tilts and turns while the feet stay on the ground.
        // Computed with the leg kinematics: all directions together keep at
        // least 3 degree to every joint limit. Away from the standby height less
        // tilt is possible, see HexapodClass::updateLook().
        const float kLookTilt = 11.0;             // degree, forward/backward and sideways together
        const float kLookTurn = 15.0;             // degree, left/right
        const float kLookSpeed = 40.0;            // degree/s

        // Attack gesture, see gesture.h: way of the body to the rear. More takes
        // load off the middle legs, the limit is the reach of the feet.
        const float kAttackShift = 40.0;          // mm

        // Battery monitor (optional hardware, off by default), see battery.h.
        // Voltages in mV, for a LiPo with 2 cells. If the cells are measured, too,
        // the weaker cell counts: the limits are then twice its voltage.
        const int kBatteryRatio = 4300;           // 1/1000, voltage divider 33k / 10k, start value for the adjustment
        const int kBatteryCellRatio = 2000;       // the same for the middle of the battery, 10k / 10k
        const int kBatteryLow = 7000;             // warning
        const int kBatteryEmpty = 6600;           // lie down, if it stays below for kBatteryEmptyTime
        const int kBatteryOk = 7100;              // the warning ends above this value
        const int kBatteryEmptyTime = 10000;      // ms
        const int kBatteryValidMin = 5000;        // outside of this range: not connected, only shown
        const int kBatteryValidMax = 9000;

        // Real-time gait (stick control), see gait.cpp
        //
        // Reach limits were computed with the leg kinematics and joint
        // limits. A lifted foot can hardly move toward the body, so the lift
        // is additionally limited by the position of the foot (gait.cpp).
        // Stride and reach are for the standby height, at other heights they
        // are shorter (table in gait.cpp).
        const float kGaitHalfStrideMax = 40.0;    // mm, foot offset from neutral at touchdown
        const float kGaitReachMax = 48.0;         // mm, safety clamp for feet on the ground
        const float kGaitLift = 25.0;             // mm, nominal foot lift during swing
        const float kGaitSwingTimeMin = 0.40;     // s, fastest swing of a leg (servo speed: with 0.2 s the
                                                  // joints would need up to 1000 degree/s)
        // Tripod gait (3 legs on the ground) is off: there the middle leg
        // carries ~59 % of the weight, its thigh servo is at ~76 % of stall
        // torque. Without it at least 4 legs stand on the ground.
        // Top speed without tripod: kGaitHalfStrideMax / kGaitSwingTimeMin, so
        // change kGaitMaxSpeed, kGaitMaxTurn and kGaitSwingTimeMin together.
        // Top speed with tripod: twice as much.
        const bool kGaitTripod = false;
        const float kGaitMaxSpeed = 100.0;        // mm/s at full stick (forward / sideways)
        const float kGaitMaxTurn = 0.60;          // rad/s at full stick (~34 deg/s)
        const float kGaitAccel = 320.0;           // mm/s^2, speed ramp
        const float kGaitTurnAccel = 2.0;         // rad/s^2, turn rate ramp
    }

}

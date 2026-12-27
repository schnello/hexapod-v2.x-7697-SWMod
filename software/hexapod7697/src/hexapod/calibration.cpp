#include "calibration.h"
#include "config.h"
#include "debug.h"
#include "math_util.h"

#include "hal/storage.h"

namespace hexapod {

    namespace {
        const char* const kKeyData = "CALI";
        const char* const kKeyVersion = "CALVER";

        // format in the flash
        struct ServoData {
            int16_t offset;
            int16_t scale;
        };
        struct CalibrationData {
            ServoData servos[kLegCount][kJointCount];
        };
        static_assert(sizeof(CalibrationData) == 72, "format of the saved calibration changed");
    }

    void Calibration::init() {
        deleteOld();
#if !SERVO_TEST_ONLY
        load();
#endif
    }

    void Calibration::load() {
        CalibrationData data = CalibrationData();
        uint32_t size = sizeof(data);
        const int status = hal::storageRead(kKeyData, &data, size);

        if (status != 0 || size != sizeof(data)) {
            // nothing saved yet or invalid data: use neutral calibration
            LOG_INFO("No valid calibration in flash (status=%d, size=%d)", status, (int)size);
            data = CalibrationData();
        }

        for (int i = 0; i < kLegCount; i++) {
            for (int j = 0; j < kJointCount; j++)
                servo(i, j).setParameter(data.servos[i][j].offset, data.servos[i][j].scale, false);
        }
    }

    bool Calibration::save() {
        CalibrationData data;
        for (int i = 0; i < kLegCount; i++) {
            for (int j = 0; j < kJointCount; j++) {
                int offset, scale;
                get(i, j, offset, scale);
                data.servos[i][j].offset = (int16_t)offset;
                data.servos[i][j].scale = (int16_t)scale;
            }
        }
        return hal::storageWrite(kKeyData, &data, sizeof(data));
    }

    void Calibration::reset() {
        neutralize("Calibration reset", true);
        save();
    }

    void Calibration::deleteOld() {
        int16_t version = 0;
        uint32_t size = sizeof(version);
        const int status = hal::storageRead(kKeyVersion, &version, size);
        if (status == 0 && size == sizeof(version) && version == config::kCalibrationVersion)
            return;

        load();
        neutralize("Old calibration deleted", false);

        // store the number only after the values were deleted
        version = config::kCalibrationVersion;
        if (!save() || !hal::storageWrite(kKeyVersion, &version, sizeof(version)))
            LOG_INFO("Deleting the old calibration failed");
    }

    // The old values go to the serial log, so they are not lost.
    // update: move the servos
    void Calibration::neutralize(const char* reason, bool update) {
        for (int i = 0; i < kLegCount; i++) {
            for (int j = 0; j < kJointCount; j++) {
                int offset, scale;
                get(i, j, offset, scale);
                LOG_INFO("%s: leg %d joint %d had offset=%d scale=%d", reason, i, j, offset, scale);
                servo(i, j).setParameter(0, 0, update);
            }
        }
    }

    void Calibration::get(int legIndex, int jointIndex, int& offset, int& scale) {
        servo(legIndex, jointIndex).getParameter(offset, scale);
    }

    void Calibration::set(int legIndex, int jointIndex, int offset, int scale) {
        servo(legIndex, jointIndex).setParameter(offset, scale);
    }

    int Calibration::test(int legIndex, int jointIndex, float angle) {
        Servo& s = servo(legIndex, jointIndex);
        target_[legIndex][jointIndex] = angle;
        if (s.getPulse() == 0)      // first move: position unknown
            s.setAngle(angle, true);
        return s.pulseFor(angle, true);
    }

    bool Calibration::process(int elapsed, float speed) {
        if (elapsed > config::kCalibrationMaxStep)
            elapsed = config::kCalibrationMaxStep;
        const float step = speed * elapsed / 1000;
        bool moving = false;

        for (int i = 0; i < kLegCount; i++) {
            for (int j = 0; j < kJointCount; j++) {
                Servo& s = servo(i, j);
                if (s.getPulse() == 0 || s.getAngle() == target_[i][j])
                    continue;
                moving = true;
                s.setAngle(approach(s.getAngle(), target_[i][j], step), true);
            }
        }
        return moving;
    }

}

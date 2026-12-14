#pragma once

#include <aidl/vendor/oplus/hardware/oplusSensor/BnSensorFeature.h>

#include <cstdint>
#include <string>
#include <vector>

namespace oplus::sensorfeature {

// vendor.oplus.hardware.oplusSensor.ISensorFeature/default (V1)
//
// Donor dispatch ported from decompilation (see RE_SUMMARY.md). All donor
// backing stores are OPlus-specific and absent on the A52s
// (/proc/sensor/*, /odm/etc/sensor/sensor_config.json,
// /dev/block/by-name/oplusreserve1, libhwm-* factory libs), so the
// observable behavior here is the donor's own missing-backend behavior:
// empty calibration documents, raw data 0.0f, calibration writes that
// fail cleanly. Filesystem attempts are existence-guarded and never
// fabricate values. setPhoneMode never writes sysrq (see .cpp).
class SensorFeatureService final
    : public aidl::vendor::oplus::hardware::oplusSensor::BnSensorFeature {
 public:
  ndk::ScopedAStatus calibrateSensor(int32_t sensorType, int32_t para,
                                     bool* outResult) override;
  ndk::ScopedAStatus getSensorCalibrationData(int32_t sensorType,
                                              std::string* outResult) override;
  ndk::ScopedAStatus getSensorConfig(std::string* outResult) override;
  ndk::ScopedAStatus getSensorRawData(int32_t sensorType, float* outResult) override;
  ndk::ScopedAStatus saveCalibrationData(int32_t sensorType, int32_t type,
                                         const std::vector<uint8_t>& caliData,
                                         int32_t* outResult) override;
  ndk::ScopedAStatus sensorRawDataEnableDisable(int32_t sensorType, int32_t enable,
                                                 bool* outResult) override;
  ndk::ScopedAStatus sensorReadNodeFile(const std::string& nodeName, int32_t length,
                                        std::string* outResult) override;
  ndk::ScopedAStatus sensorWriteNodeFile(const std::string& nodeName,
                                         const std::string& info,
                                         int32_t* outResult) override;
  ndk::ScopedAStatus setPhoneMode(int8_t type, int8_t on, int32_t* outResult) override;
};

}  // namespace oplus::sensorfeature

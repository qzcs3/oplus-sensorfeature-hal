#pragma once

#include <cstdint>
#include <string>

namespace oplus::sensorfeature {

// Pure decision logic of the donor SensorFeature service, recovered by
// decompiling the donor vendor-oplus-hardware-oplusSensor-V1-service
// (see patches/Decompilation/oplus-sensorfeature/oplus-sensorfeature_V1/
// RE_SUMMARY.md). Filesystem effects live in the Bn wrapper; everything
// here is host-testable.
class SensorFeatureCore {
 public:
  enum class CalibrateAction {
    kOkFalse,          // known type: *result=false, AStatus OK
    kUnsupported,      // unknown type: *result=false, EX_UNSUPPORTED_OPERATION
    kPressureWrite,    // type 6: node write + partition write
    kConsumerIrWrite,  // type 0x1fa2a1f: partition write
  };

  static CalibrateAction ClassifyCalibrate(int32_t sensorType);

  // saveCalibrationData: empty payload is EX_ILLEGAL_STATE with *out=-1.
  static bool SaveDataValid(size_t size) { return size > 0; }

  // sensorWriteNodeFile payload limit (donor: "not support more than 4k file").
  static constexpr size_t kMaxNodePayload = 4096;
  static bool NodePayloadTooLarge(size_t size) { return size > kMaxNodePayload; }

  // getSensorRawData is a hard stub in the donor build: always 0.0f.
  static float RawDataValue(int32_t /*sensorType*/) { return 0.0f; }

  // sensorRawDataEnableDisable always reports false in the donor build.
  static bool RawDataEnabled(int32_t /*sensorType*/, int32_t /*enable*/) {
    return false;
  }

  // setPhoneMode would write 'c' to /proc/sysrq-trigger on (1,1) in the
  // donor; the port never writes sysrq (crash avoidance). The decision is
  // kept explicit so the deviation is visible and testable.
  enum class PhoneModeAction { kNoop, kWouldDump };
  static PhoneModeAction ClassifyPhoneMode(int8_t type, int8_t on) {
    return (type == 1 && on == 1) ? PhoneModeAction::kWouldDump
                                  : PhoneModeAction::kNoop;
  }
};

}  // namespace oplus::sensorfeature

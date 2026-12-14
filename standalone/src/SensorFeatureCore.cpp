#include "SensorFeatureCore.h"

namespace oplus::sensorfeature {

// Donor calibrateSensor switch (decompiled switch tree on sensor_type):
//  - 6 (pressure) and 0x1fa2a1f (consumer IR) perform partition writes.
//  - The known set below lands on "*result=false, AStatus OK".
//  - Everything else is "*result=false, EX_UNSUPPORTED_OPERATION (-7)".
SensorFeatureCore::CalibrateAction SensorFeatureCore::ClassifyCalibrate(
    int32_t sensorType) {
  if (sensorType == 6) {
    return CalibrateAction::kPressureWrite;
  }
  if (sensorType == 0x1fa2a1f) {
    return CalibrateAction::kConsumerIrWrite;
  }
  switch (sensorType) {
    case 1:        // accelerometer
    case 2:        // magnetic field
    case 4:        // gyroscope
    case 5:        // light
    case 8:        // proximity
    case 0x13:
    case 0x10048:  // SAR
    case 0x1005a:  // fake proximity
    case 0x1005b:  // screen light
    case 0x10062:  // back light
    case 0x10067:  // sub-gsensor
    case 0x10068:  // sub-gyroscope
    case 0x10069:  // rear proximity
    case 0x1006a:  // fold hall
    case 0x1fa2639:
    case 0x1fa263a:  // hall effect
    case 0x1fa266c:  // RGB
    case 0x1fa266f:
    case 0x1fa2673:  // spectral
    case 0x1fa267e:
    case 0x1fa269f:
      return CalibrateAction::kOkFalse;
    default:
      return CalibrateAction::kUnsupported;
  }
}

}  // namespace oplus::sensorfeature

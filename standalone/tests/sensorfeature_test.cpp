// Host unit tests for SensorFeatureCore (donor dispatch decisions).
#include <cstdio>

#include "SensorFeatureCore.h"

namespace {

using oplus::sensorfeature::SensorFeatureCore;
using Action = SensorFeatureCore::CalibrateAction;

int failures = 0;

void expect(const char* test, bool ok) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", test);
    ++failures;
  } else {
    std::printf("PASS %s\n", test);
  }
}

void testCalibrateClasses() {
  expect("pressure(6) -> write", SensorFeatureCore::ClassifyCalibrate(6) == Action::kPressureWrite);
  expect("consumerIR -> write",
         SensorFeatureCore::ClassifyCalibrate(0x1fa2a1f) == Action::kConsumerIrWrite);
  for (int32_t t : {1, 2, 4, 5, 8, 0x13, 0x10048, 0x1005a, 0x1005b, 0x10062, 0x10067,
                    0x10068, 0x10069, 0x1006a, 0x1fa2639, 0x1fa263a, 0x1fa266c,
                    0x1fa266f, 0x1fa2673, 0x1fa267e, 0x1fa269f}) {
    if (SensorFeatureCore::ClassifyCalibrate(t) != Action::kOkFalse) {
      std::fprintf(stderr, "FAIL known type %#x not ok-false\n", t);
      ++failures;
    }
  }
  std::printf("PASS known calibrate types -> ok-false\n");
  for (int32_t t : {0, 3, 7, 9, 0x12, 0x10049, 0x1fa266d, -1}) {
    if (SensorFeatureCore::ClassifyCalibrate(t) != Action::kUnsupported) {
      std::fprintf(stderr, "FAIL unknown type %#x not unsupported\n", t);
      ++failures;
    }
  }
  std::printf("PASS unknown calibrate types -> unsupported\n");
}

void testSaveAndNodes() {
  expect("empty cali data invalid", !SensorFeatureCore::SaveDataValid(0));
  expect("nonempty cali data valid", SensorFeatureCore::SaveDataValid(4));
  expect("4096 payload ok", !SensorFeatureCore::NodePayloadTooLarge(4096));
  expect("4097 payload too large", SensorFeatureCore::NodePayloadTooLarge(4097));
}

void testStubs() {
  expect("raw data always 0", SensorFeatureCore::RawDataValue(8) == 0.0f &&
                                   SensorFeatureCore::RawDataValue(1) == 0.0f);
  expect("raw enable always false",
         !SensorFeatureCore::RawDataEnabled(1, 1) && !SensorFeatureCore::RawDataEnabled(1, 0));
  expect("phone mode (1,1) would dump (suppressed by Bn layer)",
         SensorFeatureCore::ClassifyPhoneMode(1, 1) ==
             SensorFeatureCore::PhoneModeAction::kWouldDump);
  expect("phone mode (0,1) noop",
         SensorFeatureCore::ClassifyPhoneMode(0, 1) ==
             SensorFeatureCore::PhoneModeAction::kNoop);
  expect("phone mode (1,0) noop",
         SensorFeatureCore::ClassifyPhoneMode(1, 0) ==
             SensorFeatureCore::PhoneModeAction::kNoop);
}

}  // namespace

int main() {
  testCalibrateClasses();
  testSaveAndNodes();
  testStubs();
  if (failures != 0) {
    std::fprintf(stderr, "%d test(s) failed\n", failures);
    return 1;
  }
  std::printf("all SensorFeatureCore tests passed\n");
  return 0;
}

#include "SensorFeatureService.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <string>

#include "SensorFeatureCore.h"

#define LOG_TAG "SensorFeature"
#include <log/log.h>

namespace oplus::sensorfeature {
namespace {

constexpr const char* kSensorConfigPath = "/odm/etc/sensor/sensor_config.json";
constexpr const char* kPressureOffsetNode = "/proc/sensor/pressure_cali/offset";
constexpr const char* kReservePartition = "/dev/block/by-name/oplusreserve1";

bool Exists(const std::string& path) {
  struct stat st {};
  return ::stat(path.c_str(), &st) == 0;
}

std::string ReadFileUpTo(const std::string& path, size_t maxBytes) {
  FILE* file = ::fopen(path.c_str(), "re");
  if (file == nullptr) {
    return {};
  }
  std::string content;
  char buffer[4096];
  size_t count = 0;
  while (content.size() < maxBytes &&
         (count = ::fread(buffer, 1, sizeof(buffer), file)) > 0) {
    content.append(buffer, count);
  }
  ::fclose(file);
  if (content.size() > maxBytes) {
    content.resize(maxBytes);
  }
  return content;
}

bool WriteTextFile(const std::string& path, const std::string& content) {
  const int fd = ::open(path.c_str(), O_WRONLY | O_CLOEXEC);
  if (fd < 0) {
    return false;
  }
  const ssize_t written = ::write(fd, content.data(), content.size());
  ::close(fd);
  return written == static_cast<ssize_t>(content.size());
}

// Donor writeInterface(): writes `size` bytes to the reserve partition and
// returns the byte count, or -1 on failure. The partition does not exist
// on the A52s, so this is the donor's own failure path (count -1 -> the
// calibrate bool becomes false). Existence-guarded: no open attempt (and
// thus no AVC) when absent.
int32_t WriteReservePartition(const uint32_t value) {
  if (!Exists(kReservePartition)) {
    return -1;
  }
  const int fd = ::open(kReservePartition, O_RDWR | O_CLOEXEC);
  if (fd < 0) {
    return -1;
  }
  const ssize_t written = ::pwrite(fd, &value, sizeof(value), 0);
  ::close(fd);
  return written == static_cast<ssize_t>(sizeof(value)) ? static_cast<int32_t>(sizeof(value))
                                                        : -1;
}

bool HasAllowedPrefix(const std::string& path) {
  return path.rfind("/proc/sensor/", 0) == 0 || path.rfind("/sys/", 0) == 0;
}

}  // namespace

ndk::ScopedAStatus SensorFeatureService::calibrateSensor(int32_t sensorType,
                                                         int32_t para,
                                                         bool* outResult) {
  ALOGI("%s calibrateSensor sensor_type=%d, para=%d", "calibrateSensor", sensorType,
        para);
  using Action = SensorFeatureCore::CalibrateAction;
  switch (SensorFeatureCore::ClassifyCalibrate(sensorType)) {
    case Action::kUnsupported:
      *outResult = false;
      return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    case Action::kOkFalse:
      *outResult = false;
      return ndk::ScopedAStatus::ok();
    case Action::kPressureWrite: {
      ALOGI("%s calidata size : %lu", "caliPressureSensor", 4UL);
      const int32_t value = para < 2 ? 1 : para;
      if (Exists(kPressureOffsetNode)) {
        WriteTextFile(kPressureOffsetNode, std::to_string(value));
      }
      const int32_t count = WriteReservePartition(static_cast<uint32_t>(value));
      ALOGI("%s calidata count : %d", "caliPressureSensor", count);
      *outResult = count >= 0;
      return ndk::ScopedAStatus::ok();
    }
    case Action::kConsumerIrWrite: {
      ALOGI("%s calidata size : %lu", "caliConsumerIr", 4UL);
      const int32_t count = WriteReservePartition(static_cast<uint32_t>(para));
      ALOGI("%s calidata count : %d", "caliConsumerIr", count);
      *outResult = count >= 0;
      return ndk::ScopedAStatus::ok();
    }
  }
  *outResult = false;
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::getSensorCalibrationData(
    int32_t sensorType, std::string* outResult) {
  ALOGI("%s getSensorCalibrationData sensor_type=%d", "getSensorCalibrationData",
        sensorType);
  // Every donor getter reads /proc/sensor/* nodes or libhwm-* factory
  // libraries, none of which exist on the A52s; the donor's result for a
  // missing backend is the empty string. No values are fabricated.
  *outResult = "";
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::getSensorConfig(std::string* outResult) {
  ALOGI("%s try to open %s", "getSensorConfig", kSensorConfigPath);
  std::string content = ReadFileUpTo(kSensorConfigPath, 1024 * 1024);
  if (content.empty()) {
    ALOGI("%s Failed to read configuration file %s", "getSensorConfig",
          kSensorConfigPath);
    *outResult = "";
    return ndk::ScopedAStatus::ok();
  }
  // Donor parses the JSON and re-dumps it ("rootNode is invalid" -> empty).
  // Kept simple: a non-object document is treated as invalid like the donor.
  const size_t first = content.find_first_not_of(" \t\r\n");
  if (first == std::string::npos || content[first] != '{') {
    ALOGI("%s rootNode is invalid", "getSensorConfig");
    *outResult = "";
    return ndk::ScopedAStatus::ok();
  }
  ALOGI("%s sensorConfig = %s", "getSensorConfig", content.c_str());
  *outResult = content;
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::getSensorRawData(int32_t sensorType,
                                                          float* outResult) {
  // Donor build hardcodes 0.0f here.
  *outResult = SensorFeatureCore::RawDataValue(sensorType);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::saveCalibrationData(
    int32_t sensorType, int32_t type, const std::vector<uint8_t>& caliData,
    int32_t* outResult) {
  if (!SensorFeatureCore::SaveDataValid(caliData.size())) {
    ALOGE("invalid cali_data");
    *outResult = -1;
    // Donor returns exception code -4 here (EX_NULL_POINTER in the Binder
    // enum, despite the illegal-state flavor of the check).
    return ndk::ScopedAStatus::fromExceptionCode(static_cast<binder_exception_t>(-4));
  }
  ALOGI("%s sensor_type = %d, type = %d, cali_data length = %lu",
        "saveCalibrationData", sensorType, type,
        static_cast<unsigned long>(caliData.size()));
  // Donor persists through writeInterface() to the reserve partition and
  // returns its byte count (-1 when the partition/write fails -> always
  // -1 on the A52s, where the partition does not exist).
  uint32_t value = 0;
  const size_t n = caliData.size() < sizeof(value) ? caliData.size() : sizeof(value);
  for (size_t i = 0; i < n; ++i) {
    value |= static_cast<uint32_t>(caliData[i]) << (8 * i);
  }
  *outResult = WriteReservePartition(value);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::sensorRawDataEnableDisable(
    int32_t sensorType, int32_t enable, bool* outResult) {
  ALOGI("%s sensor_type=%d, para=%d", "sensorRawDataEnableDisable", sensorType, enable);
  *outResult = SensorFeatureCore::RawDataEnabled(sensorType, enable);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::sensorReadNodeFile(
    const std::string& nodeName, int32_t length, std::string* outResult) {
  ALOGI("node_name=%s length=%d", nodeName.c_str(), length);
  // Donor resolves the name through a node table to a /proc/sensor path;
  // that table is not recoverable from stripped immediates and every donor
  // node is absent on the A52s. Absolute paths under the donor node roots
  // are read directly; anything else (or a missing file) is the donor's
  // "not support this node" failure: empty result + EX_ILLEGAL_ARGUMENT.
  if (!HasAllowedPrefix(nodeName) || !Exists(nodeName)) {
    ALOGI("sensorReadNodeFile not support this node");
    *outResult = "";
    return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
  }
  const size_t maxBytes = length > 0 ? static_cast<size_t>(length) : 4096;
  ALOGI("sensorReadNodeFile filePath=%s", nodeName.c_str());
  *outResult = ReadFileUpTo(nodeName, maxBytes);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::sensorWriteNodeFile(
    const std::string& nodeName, const std::string& info, int32_t* outResult) {
  ALOGI("node_name=%s ,data = %s", nodeName.c_str(), info.c_str());
  if (SensorFeatureCore::NodePayloadTooLarge(info.size())) {
    ALOGI("sensorWriteNodeFile not support more than 4k file");
    *outResult = -1;
    return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
  }
  if (!HasAllowedPrefix(nodeName) || !Exists(nodeName)) {
    ALOGI("sensorWriteNodeFile not support this node");
    *outResult = -1;
    return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
  }
  ALOGI("sensorWriteNodeFile filePath=%s ", nodeName.c_str());
  *outResult = WriteTextFile(nodeName, info) ? 0 : -1;
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SensorFeatureService::setPhoneMode(int8_t type, int8_t on,
                                                      int32_t* outResult) {
  ALOGI("setPhoneMode: type=%d, on=%d", static_cast<int>(type), static_cast<int>(on));
  if (SensorFeatureCore::ClassifyPhoneMode(type, on) ==
      SensorFeatureCore::PhoneModeAction::kWouldDump) {
    // Donor writes a dump message to /dev/kmsg and 'c' to
    // /proc/sysrq-trigger here (factory crashdump). Deliberately NOT
    // reproduced: it would panic/dump the A52s kernel on an engineering
    // call. The donor's return value (0) is preserved.
    ALOGW("setPhoneMode (1,1) would trigger sysrq dump on donor; skipped");
  }
  *outResult = 0;
  return ndk::ScopedAStatus::ok();
}

}  // namespace oplus::sensorfeature

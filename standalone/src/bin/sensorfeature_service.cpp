// vendor.oplus.hardware.oplusSensor.ISensorFeature/default entry point.
//
// Donor main(): setThreadPoolMaxThreadCount(0), addService, on failure log
// an error, joinThreadPool(), return 0.
#define LOG_TAG "vendor.oplus.hardware.oplusSensor-V1-service"

#include <aidl/vendor/oplus/hardware/oplusSensor/ISensorFeature.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <log/log.h>

#include <memory>
#include <string>

#include "SensorFeatureService.h"

int main() {
  ABinderProcess_setThreadPoolMaxThreadCount(0);

  std::shared_ptr<oplus::sensorfeature::SensorFeatureService> service =
      ::ndk::SharedRefBase::make<oplus::sensorfeature::SensorFeatureService>();

  const std::string instance =
      std::string(::aidl::vendor::oplus::hardware::oplusSensor::ISensorFeature::descriptor) +
      "/default";
  const binder_status_t status =
      AServiceManager_addService(service->asBinder().get(), instance.c_str());
  if (status != STATUS_OK) {
    ALOGE("Error while registering oplusSensor vendor service: %d", status);
    return 1;
  }

  ABinderProcess_joinThreadPool();
  return 0;
}

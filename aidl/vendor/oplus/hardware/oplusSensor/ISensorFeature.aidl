// vendor.oplus.hardware.oplusSensor.ISensorFeature — donor version 1.
//
// Identity (proven from the shipped artifacts):
//   descriptor  vendor.oplus.hardware.oplusSensor.ISensorFeature
//   version     1   (donor VINTF manifest_oplusSensor_aidl.xml <version>1</version>;
//                    BnSensorFeature::getInterfaceVersion() in
//                    vendor.oplus.hardware.oplusSensor-V1-ndk.so returns 1)
//   hash        11597a0080b32caa5e6b8494d84965bb46d77eb6
//               (target-system_ext vendor.oplus.hardware.oplusSensor-V1-java.jar)
//
// Transaction order is declaration order and was read from the V1 Java
// stub's TRANSACTION_* constants:
//   1 calibrateSensor   2 getSensorCalibrationData   3 getSensorConfig
//   4 getSensorRawData   5 saveCalibrationData   6 sensorRawDataEnableDisable
//   7 sensorReadNodeFile   8 sensorWriteNodeFile   9 setPhoneMode
//
// Signatures cross-checked against the donor NDK BpSensorFeature mangled
// names (e.g. sensorReadNodeFile(const string&, int, string*) — a single
// string out-parameter, not bool+string as an earlier reconstruction
// guessed).

package vendor.oplus.hardware.oplusSensor;

@VintfStability
interface ISensorFeature {
    /** Factory calibration of one sensor. Returns success. */
    boolean calibrateSensor(int sensorType, int para);

    /** Calibration data of one sensor as JSON text (empty when absent). */
    String getSensorCalibrationData(int sensorType);

    /** Contents of /odm/etc/sensor/sensor_config.json (empty when absent). */
    String getSensorConfig();

    /** One raw sample of a sensor (donor build always returns 0.0f). */
    float getSensorRawData(int sensorType);

    /** Persists calibration bytes; returns bytes written or -1. */
    int saveCalibrationData(int sensorType, int type, in byte[] caliData);

    /** Enables/disables the raw stream; returns false on the donor. */
    boolean sensorRawDataEnableDisable(int sensorType, int enable);

    /** Reads a sensor node file (at most `length` bytes). */
    String sensorReadNodeFile(String nodeName, int length);

    /** Writes `info` to a sensor node; returns 0 on success, -1 otherwise. */
    int sensorWriteNodeFile(String nodeName, String info);

    /** Phone mode hook (donor dumps sensor state via sysrq; see port notes). */
    int setPhoneMode(byte type, byte on);
}

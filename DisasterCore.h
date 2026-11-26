#ifndef DISASTER_CORE_H
#define DISASTER_CORE_H

#include <algorithm>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <sstream>
#include <vector>

namespace DisasterCore {
namespace Sensors {

// Unit I: inline risk-indexing utilities and overloaded functions.
inline double clampRisk(double value) {
    return std::max(0.0, std::min(100.0, value));
}

inline double computeHazardIndex(double rainfallRate, double slopeAngle) {
    return clampRisk((rainfallRate * 0.55) + (slopeAngle * 0.45));
}

inline double computeHazardIndex(double soilSaturation, double vibrationFrequency,
                                 double riverLevel) {
    return clampRisk((soilSaturation * 0.40) +
                     (vibrationFrequency * 0.30) + (riverLevel * 0.30));
}

class TelemetryBuffer {
private:
    double* values;
    std::size_t capacity;
    std::size_t count;
public:
    explicit TelemetryBuffer(std::size_t size = 5);
    TelemetryBuffer(const TelemetryBuffer& other); // deep copy constructor
    TelemetryBuffer& operator=(const TelemetryBuffer& other);
    ~TelemetryBuffer();
    void add(double value);
    double at(std::size_t index) const;
    std::size_t size() const;
};

class SensorStation {
private:
    int stationId;
    std::string region;
    double hazardIndex;
    static int activeStations;
    friend class TelemetryAuditor;
public:
    SensorStation(int id = 0, const std::string& area = "Unknown");
    SensorStation(const SensorStation& other);
    ~SensorStation();
    void setHazardIndex(double value);
    double getHazardIndex() const;
    double& hazardReference(); // return by reference for direct telemetry state update
    int getStationId() const;
    const std::string& getRegion() const;
    static int getActiveStations();
    friend std::ostream& operator<<(std::ostream& out, const SensorStation& station);
    friend std::istream& operator>>(std::istream& in, SensorStation& station);
    friend bool operator>(const SensorStation& left, const SensorStation& right);
};

SensorStation& updateStationHazard(SensorStation& station, double value); // call + return by reference

class TelemetryAuditor {
public:
    static void inspect(const SensorStation& station);
};

class SensorCluster {
private:
    std::vector<int> stationIds;
public:
    SensorCluster() = default;
    explicit SensorCluster(const std::vector<int>& ids);
    SensorCluster operator+(const SensorCluster& other) const;
    const std::vector<int>& getStationIds() const;
};

// Unit III: common virtual root used to solve the diamond inheritance problem.
class DisasterTelemetryDevice {
protected:
    std::string deviceCode;
public:
    explicit DisasterTelemetryDevice(const std::string& code = "DEVICE-0");
    virtual ~DisasterTelemetryDevice();
    std::string getDeviceCode() const;
};

class PowerSubsystem {
private:
    double batteryHealth;
public:
    PowerSubsystem();
    double getBatteryHealth() const;
};

class BaseSensorNode : public virtual DisasterTelemetryDevice {
protected:
    TelemetryBuffer buffer;
    PowerSubsystem powerSubsystem; // containership: independent subsystem object
public:
    BaseSensorNode(const std::string& code, std::size_t bufferSize = 5);
    virtual ~BaseSensorNode();
    virtual void readTelemetry() = 0;
    virtual double evaluateThreshold() const = 0;
};

class SolarPoweredNode : virtual public DisasterTelemetryDevice {
protected:
    double batteryPercentage;
public:
    SolarPoweredNode();
    void chargeFromSolar(double amount);
};

class WirelessLoRaTransceiver : virtual public DisasterTelemetryDevice {
protected:
    bool networkConnected;
public:
    WirelessLoRaTransceiver();
    void connectNetwork();
};

class AutonomousHybridProbe : public BaseSensorNode,
                              public SolarPoweredNode,
                              public WirelessLoRaTransceiver {
private:
    double rainfallRate;
    double slopeAngle;
    double soilSaturation;
    double vibrationFrequency;
    double riverLevel;
public:
    explicit AutonomousHybridProbe(const std::string& code);
    void readTelemetry() override;
    double evaluateThreshold() const override;
};

} // namespace Sensors

namespace Alerts {

class EarlyWarningSiren {
private:
    int sirenId;
    static int globalAlertLevel;
public:
    explicit EarlyWarningSiren(int id = 1);
    void trigger(int level, const std::string& region) const;
    static int getGlobalAlertLevel();
};

} // namespace Alerts
} // namespace DisasterCore

// Unit IV: custom exceptions.
class SensorFailureException : public std::exception {
public:
    const char* what() const noexcept override;
};
class TelemetryChecksumMismatch : public std::exception {
public:
    const char* what() const noexcept override;
};
class ThresholdOverflowException : public std::exception {
public:
    const char* what() const noexcept override;
};

struct IncidentRecord {
    int stationId;
    double hazardIndex;
    int alertLevel;
    char region[40];
};

void saveIncidentTransactional(const IncidentRecord& record, const std::string& filename);
void displayIncidentLog(const std::string& filename);
std::ostream& operator<<(std::ostream& out, const IncidentRecord& record);
std::ostream& alertTable(std::ostream& out);

struct EvacuationPriority {
    bool operator()(const IncidentRecord& a, const IncidentRecord& b) const;
};

#endif

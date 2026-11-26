#include "DisasterCore.h"
#include <cstring>

namespace DisasterCore {
namespace Sensors {

TelemetryBuffer::TelemetryBuffer(std::size_t size)
    : values(new double[size]()), capacity(size), count(0) {}

TelemetryBuffer::TelemetryBuffer(const TelemetryBuffer& other)
    : values(new double[other.capacity]()), capacity(other.capacity), count(other.count) {
    for (std::size_t i = 0; i < count; ++i) values[i] = other.values[i];
}

TelemetryBuffer& TelemetryBuffer::operator=(const TelemetryBuffer& other) {
    if (this != &other) {
        double* copy = new double[other.capacity]();
        for (std::size_t i = 0; i < other.count; ++i) copy[i] = other.values[i];
        delete[] values;
        values = copy;
        capacity = other.capacity;
        count = other.count;
    }
    return *this;
}

TelemetryBuffer::~TelemetryBuffer() { delete[] values; }

void TelemetryBuffer::add(double value) {
    if (count < capacity) values[count++] = value;
}

double TelemetryBuffer::at(std::size_t index) const {
    if (index >= count) throw SensorFailureException();
    return values[index];
}

std::size_t TelemetryBuffer::size() const { return count; }

int SensorStation::activeStations = 0;
SensorStation::SensorStation(int id, const std::string& area)
    : stationId(id), region(area), hazardIndex(0.0) { ++activeStations; }
SensorStation::SensorStation(const SensorStation& other)
    : stationId(other.stationId), region(other.region), hazardIndex(other.hazardIndex) { ++activeStations; }
SensorStation::~SensorStation() { --activeStations; }
void SensorStation::setHazardIndex(double value) {
    if (value < 0.0 || value > 100.0) throw ThresholdOverflowException();
    hazardIndex = value;
}
double SensorStation::getHazardIndex() const { return hazardIndex; }
double& SensorStation::hazardReference() { return hazardIndex; }
SensorStation& updateStationHazard(SensorStation& station, double value) {
    station.hazardReference() = value;
    return station;
}
int SensorStation::getStationId() const { return stationId; }
const std::string& SensorStation::getRegion() const { return region; }
int SensorStation::getActiveStations() { return activeStations; }
bool operator>(const SensorStation& left, const SensorStation& right) {
    return left.hazardIndex > right.hazardIndex;
}
std::ostream& operator<<(std::ostream& out, const SensorStation& station) {
    out << station.stationId << ' ' << std::quoted(station.region) << ' ' << station.hazardIndex;
    return out;
}
std::istream& operator>>(std::istream& in, SensorStation& station) {
    in >> station.stationId >> std::quoted(station.region) >> station.hazardIndex;
    return in;
}
void TelemetryAuditor::inspect(const SensorStation& station) {
    std::cout << "[AUDIT] Raw private metric for station " << station.stationId
              << " = " << station.hazardIndex << "\n";
}

SensorCluster::SensorCluster(const std::vector<int>& ids) : stationIds(ids) {}
SensorCluster SensorCluster::operator+(const SensorCluster& other) const {
    std::vector<int> combined = stationIds;
    combined.insert(combined.end(), other.stationIds.begin(), other.stationIds.end());
    return SensorCluster(combined);
}
const std::vector<int>& SensorCluster::getStationIds() const { return stationIds; }

PowerSubsystem::PowerSubsystem() : batteryHealth(100.0) {}
double PowerSubsystem::getBatteryHealth() const { return batteryHealth; }

DisasterTelemetryDevice::DisasterTelemetryDevice(const std::string& code) : deviceCode(code) {}
DisasterTelemetryDevice::~DisasterTelemetryDevice() {}
std::string DisasterTelemetryDevice::getDeviceCode() const { return deviceCode; }
BaseSensorNode::BaseSensorNode(const std::string& code, std::size_t bufferSize)
    : DisasterTelemetryDevice(code), buffer(bufferSize) {}
BaseSensorNode::~BaseSensorNode() {}
SolarPoweredNode::SolarPoweredNode() : batteryPercentage(75.0) {}
void SolarPoweredNode::chargeFromSolar(double amount) {
    batteryPercentage = std::min(100.0, batteryPercentage + amount);
}
WirelessLoRaTransceiver::WirelessLoRaTransceiver() : networkConnected(false) {}
void WirelessLoRaTransceiver::connectNetwork() { networkConnected = true; }

AutonomousHybridProbe::AutonomousHybridProbe(const std::string& code)
    : DisasterTelemetryDevice(code), BaseSensorNode(code), SolarPoweredNode(),
      WirelessLoRaTransceiver(), rainfallRate(0), slopeAngle(0), soilSaturation(0),
      vibrationFrequency(0), riverLevel(0) {}

void AutonomousHybridProbe::readTelemetry() {
    std::cout << "Enter rainfall rate (0-100): ";
    if (!(std::cin >> rainfallRate)) throw SensorFailureException();
    std::cout << "Enter slope angle (0-100): ";
    if (!(std::cin >> slopeAngle)) throw SensorFailureException();
    std::cout << "Enter soil saturation (0-100): ";
    if (!(std::cin >> soilSaturation)) throw SensorFailureException();
    std::cout << "Enter vibration frequency (0-100): ";
    if (!(std::cin >> vibrationFrequency)) throw SensorFailureException();
    std::cout << "Enter river level (0-100): ";
    if (!(std::cin >> riverLevel)) throw SensorFailureException();
    const double values[] = {rainfallRate, slopeAngle, soilSaturation,
                             vibrationFrequency, riverLevel};
    for (double value : values) {
        if (value < 0 || value > 100) throw ThresholdOverflowException();
        buffer.add(value);
    }
    connectNetwork();
}

double AutonomousHybridProbe::evaluateThreshold() const {
    // Average the two overloaded hazard calculations to combine both risk models.
    const double rainfallRisk = computeHazardIndex(rainfallRate, slopeAngle);
    const double groundWaterRisk = computeHazardIndex(soilSaturation, vibrationFrequency, riverLevel);
    return (rainfallRisk + groundWaterRisk) / 2.0;
}

} // namespace Sensors
namespace Alerts {
int EarlyWarningSiren::globalAlertLevel = 0;
EarlyWarningSiren::EarlyWarningSiren(int id) : sirenId(id) {}
void EarlyWarningSiren::trigger(int level, const std::string& region) const {
    if (level > globalAlertLevel) globalAlertLevel = level;
    const char* label = level == 3 ? "CRITICAL" : level == 2 ? "HIGH" : level == 1 ? "MODERATE" : "LOW";
    std::cout << "\n!!! SIREN " << sirenId << " | " << label
              << " ALERT for " << region << " !!!\n";
}
int EarlyWarningSiren::getGlobalAlertLevel() { return globalAlertLevel; }
} // namespace Alerts
} // namespace DisasterCore

const char* SensorFailureException::what() const noexcept { return "Sensor input/read failure detected."; }
const char* TelemetryChecksumMismatch::what() const noexcept { return "Telemetry checksum verification failed."; }
const char* ThresholdOverflowException::what() const noexcept { return "Telemetry value or hazard index is outside the valid 0-100 range."; }

void saveIncidentTransactional(const IncidentRecord& record, const std::string& filename) {
    std::fstream file(filename.c_str(), std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        std::ofstream create(filename.c_str(), std::ios::out | std::ios::binary);
        create.close();
        file.open(filename.c_str(), std::ios::in | std::ios::out | std::ios::binary);
    }
    if (!file) throw SensorFailureException();
    file.seekp(0, std::ios::end);
    const std::streampos oldPosition = file.tellp();
    file.write(reinterpret_cast<const char*>(&record), sizeof(record));
    if (!file) {
        file.clear();
        file.seekp(oldPosition);
        file.flush();
        throw SensorFailureException();
    }
    file.flush();
    if (!file) {
        file.clear();
        file.seekp(oldPosition);
        file.close();
        std::fstream rollback(filename.c_str(), std::ios::in | std::ios::out | std::ios::binary);
        rollback.seekp(oldPosition);
        rollback.close();
        throw SensorFailureException();
    }
    // seekg is used to verify that the just-written record can be read back.
    file.seekg(oldPosition);
    IncidentRecord verification{};
    file.read(reinterpret_cast<char*>(&verification), sizeof(verification));
    if (!file || verification.stationId != record.stationId ||
        verification.hazardIndex != record.hazardIndex) {
        file.clear();
        file.seekp(oldPosition);
        file.close();
        std::fstream rollback(filename.c_str(), std::ios::in | std::ios::out | std::ios::binary);
        rollback.seekp(oldPosition);
        rollback.close();
        throw TelemetryChecksumMismatch();
    }
}

void displayIncidentLog(const std::string& filename) {
    std::ifstream file(filename.c_str(), std::ios::in | std::ios::binary);
    if (!file) { std::cout << "No incident history found.\n"; return; }
    IncidentRecord record{};
    std::cout << "\n--- PERSISTED INCIDENT HISTORY ---\n";
    while (file.read(reinterpret_cast<char*>(&record), sizeof(record))) std::cout << record;
    if (!file.eof()) throw SensorFailureException();
}

std::ostream& operator<<(std::ostream& out, const IncidentRecord& record) {
    out << "Station: " << record.stationId << " | Region: " << record.region
        << " | Hazard: " << std::fixed << std::setprecision(2) << record.hazardIndex
        << " | Alert level: " << record.alertLevel << '\n';
    return out;
}
std::ostream& alertTable(std::ostream& out) {
    out << "\n================ EARLY WARNING DISPATCH ================\n"
        << std::left << std::setw(12) << "STATION" << std::setw(18) << "REGION"
        << std::setw(12) << "HAZARD" << "LEVEL\n"
        << "--------------------------------------------------------\n";
    return out;
}
bool EvacuationPriority::operator()(const IncidentRecord& a, const IncidentRecord& b) const {
    return a.hazardIndex > b.hazardIndex;
}

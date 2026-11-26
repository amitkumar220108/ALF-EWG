#include "DisasterCore.h"
#include <cstring>
#include <limits>

using namespace DisasterCore::Sensors;
using namespace DisasterCore::Alerts;

int classifyAlert(double hazard) {
    if (hazard >= 75.0) return 3;
    if (hazard >= 50.0) return 2;
    if (hazard >= 25.0) return 1;
    return 0;
}

int main() {
    const std::string logFile = "incident_history.dat";
    std::vector<IncidentRecord> incidents;
    std::map<std::string, int> regionalAlerts;
    SensorStation station(101, "Himalayan North Zone");
    EarlyWarningSiren siren(1);

    std::cout << "\n===============================================\n";
    std::cout << "  AUTONOMOUS LANDSLIDE & FLASH-FLOOD GRID\n";
    std::cout << "===============================================\n";

    try {
        AutonomousHybridProbe probe("HYBRID-PROBE-101");
        std::cout << "Device connected: " << probe.getDeviceCode() << "\n";
        std::cout << "Active sensor stations: " << SensorStation::getActiveStations() << "\n\n";

        // Base-class pointer vector demonstrates runtime polymorphic dispatch.
        std::vector<BaseSensorNode*> sensorSweep;
        sensorSweep.push_back(&probe);
        for (BaseSensorNode* node : sensorSweep) {
            node->readTelemetry();
        }
        double hazard = 0.0;
        for (BaseSensorNode* node : sensorSweep) {
            hazard = node->evaluateThreshold();
        }
        updateStationHazard(station, hazard); // call-by-reference + returned reference
        TelemetryAuditor::inspect(station);

        const int level = classifyAlert(hazard);
        siren.trigger(level, station.getRegion());
        regionalAlerts[station.getRegion()] = level;

        IncidentRecord current{};
        current.stationId = station.getStationId();
        current.hazardIndex = hazard;
        current.alertLevel = level;
        std::strncpy(current.region, station.getRegion().c_str(), sizeof(current.region) - 1);
        incidents.push_back(current);

        // Unit II: binary + combines sensor clusters into one regional cluster.
        SensorCluster western(std::vector<int>{101, 102});
        SensorCluster eastern(std::vector<int>{103, 104});
        SensorCluster regional = western + eastern;
        std::cout << "\nRegional cluster contains " << regional.getStationIds().size()
                  << " station IDs (operator + demonstration).\n";

        // Unit II: relational operator > prioritizes higher hazard stations.
        SensorStation comparisonStation(102, "Himalayan South Zone");
        comparisonStation.setHazardIndex(62.0);
        std::cout << "Current station hazard is "
                  << (station > comparisonStation
                      ? "higher" : "not higher")
                  << " than comparison station.\n";

        // Unit II: stream insertion/extraction operators.
        std::cout << "\nStation state (operator <<): " << station << "\n";
        std::stringstream stationStream;
        stationStream << station;
        SensorStation restoredStation;
        stationStream >> restoredStation;
        std::cout << "Station state restored through operator >>: " << restoredStation << "\n";

        // Unit IV: custom functor sorts the evacuation/response priority list.
        std::sort(incidents.begin(), incidents.end(), EvacuationPriority());
        std::for_each(incidents.begin(), incidents.end(), [](const IncidentRecord& item) {
            std::cout << alertTable << std::setw(12) << item.stationId
                      << std::setw(18) << item.region << std::setw(12)
                      << std::fixed << std::setprecision(2) << item.hazardIndex
                      << item.alertLevel << "\n";
        });

        saveIncidentTransactional(current, logFile);
        std::cout << "\nIncident saved to binary file: " << logFile << "\n";
        displayIncidentLog(logFile);

        std::cout << "\nGlobal emergency alert level: "
                  << EarlyWarningSiren::getGlobalAlertLevel() << "\n";
        std::cout << "Regional alert records: " << regionalAlerts.size() << "\n";

    } catch (const SensorFailureException& error) {
        std::cerr << "Sensor failure: " << error.what() << "\n";
    } catch (const TelemetryChecksumMismatch& error) {
        std::cerr << "Persistence error: " << error.what() << "\n";
    } catch (const ThresholdOverflowException& error) {
        std::cerr << "Invalid telemetry: " << error.what() << "\n";
    } catch (const std::exception& error) {
        std::cerr << "Unexpected error: " << error.what() << "\n";
    }

    return 0;
}

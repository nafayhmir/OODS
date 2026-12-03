#ifndef STATIONMANAGER_H
#define STATIONMANAGER_H

#include "ChargingStation.h"
#include <string>
#include <unordered_map>
#include <vector>

class StationManager {
public:
    bool loadFromFile(const std::string& filename);
    void addStation(const ChargingStation& s);

    ChargingStation* findById(const std::string& id);
    std::vector<ChargingStation> findByCity(const std::string& city) const;

    // Pass -1 for maxPrice, 0 for minKW, and "" for connector or status to ignore that filter.
    std::vector<ChargingStation> filter(double maxPrice, int minKW,
                                        const std::string& connector,
                                        const std::string& status) const;

    void printList(const std::vector<ChargingStation>& list) const;
    int count() const { return (int)stations.size(); }

private:
    std::vector<ChargingStation> stations;
    std::unordered_map<std::string, int> idIndex;   // lowercase ID -> position in stations
};

#endif

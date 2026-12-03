#include "StationManager.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

// Lowercase copy of a string, used so searches don't care about case.
static std::string toLower(std::string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
    return s;
}

bool StationManager::loadFromFile(const std::string& filename) {
    std::ifstream fin(filename.c_str());
    if (!fin) {
        std::cout << "Could not open " << filename << "\n";
        return false;
    }

    std::string line;
    getline(fin, line);   // first line is the header, skip it
    int lineNo = 1;

    while (getline(fin, line)) {
        lineNo++;
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::stringstream ss(line);
        std::string id, city, connector, kwText, priceText, status;
        getline(ss, id, ',');
        getline(ss, city, ',');
        getline(ss, connector, ',');
        getline(ss, kwText, ',');
        getline(ss, priceText, ',');
        getline(ss, status, ',');

        // Windows files end lines with \r, which would stick to the last field
        if (!status.empty() && status[status.size() - 1] == '\r') {
            status.erase(status.size() - 1);
        }

        try {
            ChargingStation s(id, city, connector, std::stoi(kwText), std::stod(priceText), status);
            addStation(s);
        } catch (...) {
            std::cout << "Skipping bad line " << lineNo << ": " << line << "\n";
        }
    }
    return true;
}

void StationManager::addStation(const ChargingStation& s) {
    std::string key = toLower(s.getId());
    if (idIndex.count(key) > 0) {
        std::cout << "Duplicate station ID " << s.getId() << ", skipped\n";
        return;
    }
    stations.push_back(s);
    idIndex[key] = (int)stations.size() - 1;
}

ChargingStation* StationManager::findById(const std::string& id) {
    std::unordered_map<std::string, int>::iterator it = idIndex.find(toLower(id));
    if (it == idIndex.end()) {
        return NULL;
    }
    return &stations[it->second];
}

std::vector<ChargingStation> StationManager::findByCity(const std::string& city) const {
    std::vector<ChargingStation> result;
    std::string wanted = toLower(city);
    for (size_t i = 0; i < stations.size(); i++) {
        if (toLower(stations[i].getCity()) == wanted) {
            result.push_back(stations[i]);
        }
    }
    return result;
}

std::vector<ChargingStation> StationManager::filter(double maxPrice, int minKW,
                                                    const std::string& connector,
                                                    const std::string& status) const {
    std::vector<ChargingStation> result;
    for (size_t i = 0; i < stations.size(); i++) {
        const ChargingStation& s = stations[i];

        if (maxPrice >= 0 && s.getPrice() > maxPrice) continue;
        if (minKW > 0 && s.getPowerKW() < minKW) continue;
        if (connector != "" && toLower(s.getConnector()) != toLower(connector)) continue;
        if (status != "" && toLower(s.getStatus()) != toLower(status)) continue;

        result.push_back(s);
    }

    // Sort by price, cheapest first. Simple bubble sort is fine for 35 stations.
    for (size_t i = 0; i < result.size(); i++) {
        for (size_t j = 0; j + 1 < result.size() - i; j++) {
            if (result[j].getPrice() > result[j + 1].getPrice()) {
                ChargingStation tmp = result[j];
                result[j] = result[j + 1];
                result[j + 1] = tmp;
            }
        }
    }
    return result;
}

void StationManager::printList(const std::vector<ChargingStation>& list) const {
    if (list.empty()) {
        std::cout << "No stations found.\n";
        return;
    }

    std::cout << std::left << std::setw(7) << "ID"
              << std::setw(20) << "City"
              << std::setw(10) << "Connector"
              << std::right << std::setw(6) << "kW"
              << std::setw(10) << "PKR/kWh"
              << "   " << std::left << "Status\n";
    std::cout << std::string(68, '-') << "\n";

    for (size_t i = 0; i < list.size(); i++) {
        const ChargingStation& s = list[i];
        std::cout << std::left << std::setw(7) << s.getId()
                  << std::setw(20) << s.getCity()
                  << std::setw(10) << s.getConnector()
                  << std::right << std::setw(6) << s.getPowerKW()
                  << std::setw(10) << std::fixed << std::setprecision(2) << s.getPrice()
                  << "   " << std::left << s.getStatus() << "\n";
    }
    std::cout << std::defaultfloat;
}

#ifndef CHARGINGSTATION_H
#define CHARGINGSTATION_H

#include <string>

// One charging station.
// connector is CCS2, Type2 or CHAdeMO.
// status is Available, Occupied or Offline.
class ChargingStation {
public:
    ChargingStation() : powerKW(0), price(0) {}

    ChargingStation(std::string id, std::string city, std::string connector,
                    int powerKW, double price, std::string status)
        : id(id), city(city), connector(connector),
          powerKW(powerKW), price(price), status(status) {}

    std::string getId() const { return id; }
    std::string getCity() const { return city; }
    std::string getConnector() const { return connector; }
    int getPowerKW() const { return powerKW; }
    double getPrice() const { return price; }
    std::string getStatus() const { return status; }

private:
    std::string id;
    std::string city;
    std::string connector;
    int powerKW;
    double price;     // PKR per kWh
    std::string status;
};

#endif

#include "StationManager.h"
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\n";
        exit(0);   // input ended
    }
    return s;
}

double readNumber(const string& prompt, double defaultValue) {
    string s = readLine(prompt);
    if (s == "") {
        return defaultValue;
    }
    try {
        return stod(s);
    } catch (...) {
        cout << "That is not a number, so the filter is ignored.\n";
        return defaultValue;
    }
}

void showMenu() {
    cout << "\n===== EV Charging Station Finder =====\n";
    cout << "1. Search station by ID\n";
    cout << "2. Search stations by city\n";
    cout << "3. Filter stations\n";
    cout << "4. Show all stations\n";
    cout << "0. Exit\n";
}

void filterStations(StationManager& mgr) {
    cout << "Leave any question blank to skip it.\n";
    double maxPrice = readNumber("Max price in PKR/kWh: ", -1);
    int minKW = (int)readNumber("Min charging power in kW: ", 0);
    string connector = readLine("Connector (CCS2, Type2, CHAdeMO): ");
    string status = readLine("Status (Available, Occupied, Offline): ");

    vector<ChargingStation> results = mgr.filter(maxPrice, minKW, connector, status);
    cout << results.size() << " station(s) found.\n";
    mgr.printList(results);
}

int main() {
    StationManager mgr;
    if (!mgr.loadFromFile("data/stations.csv")) {
        return 1;
    }
    cout << "Loaded " << mgr.count() << " stations.\n";

    int choice = -1;
    while (choice != 0) {
        showMenu();
        string text = readLine("Choose: ");
        try {
            choice = stoi(text);
        } catch (...) {
            choice = -1;
        }

        if (choice == 1) {
            string id = readLine("Station ID (e.g. S01): ");
            ChargingStation* s = mgr.findById(id);
            if (s == NULL) {
                cout << "No station with ID " << id << "\n";
            } else {
                vector<ChargingStation> one;
                one.push_back(*s);
                mgr.printList(one);
            }
        } else if (choice == 2) {
            string city = readLine("City name: ");
            mgr.printList(mgr.findByCity(city));
        } else if (choice == 3) {
            filterStations(mgr);
        } else if (choice == 4) {
            mgr.printList(mgr.filter(-1, 0, "", ""));
        } else if (choice == 0) {
            cout << "Goodbye.\n";
        } else {
            cout << "Please choose a number from the menu.\n";
        }
    }
    return 0;
}

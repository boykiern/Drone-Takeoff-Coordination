#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
using namespace std;

class Drone {
private:
    int id;
    int assignedZone;
    vector<mutex>& zoneReferences; // Reference to all shared zones
    mutex& consoleMutex;           // Ensures console messages don't overlap

public:
    Drone(int id, int assignedZone, vector<mutex>& zoneReferences, mutex& consoleMutex)
        : id(id), assignedZone(assignedZone), zoneReferences(zoneReferences), consoleMutex(consoleMutex)
    {}

    // Function that simulates the drone's behavior
    void operator()() {
        int currentZone = assignedZone;
        int neighborZone = (assignedZone + 1) % zoneReferences.size(); // circular neighboring zone
        mutex& currentZoneMutex = zoneReferences[currentZone];
        mutex& neighborZoneMutex = zoneReferences[neighborZone];

        {
            lock_guard<mutex> lockConsole(consoleMutex);
            cout << "Drone " << id << " waiting to take off...\n";
        }

        // Attempt to lock both zones to ensure safe takeoff
        lock(currentZoneMutex, neighborZoneMutex);
        unique_lock<mutex> lockCurrent(currentZoneMutex, adopt_lock);
        unique_lock<mutex> lockNeighbor(neighborZoneMutex, adopt_lock);

        {
            lock_guard<mutex> lockConsole(consoleMutex);
            cout << "Drone " << id << " taking off...\n";
        }

        // Simulate 5 seconds to reach takeoff height
        this_thread::sleep_for(chrono::seconds(5));

        {
            lock_guard<mutex> lockConsole(consoleMutex);
            cout << "Drone " << id << " reached 10m altitude\n";
        }
    }
};

int main() {
    vector<mutex> airZones(5); // 5 zones with mutexes to prevent collisions
    mutex consoleMutex;         // Prevent overlapping console messages

    vector<thread> droneThreads;
    for (int i = 0; i < 5; ++i) {
        droneThreads.emplace_back(Drone(i, i, airZones, consoleMutex));
    }

    for (thread& t : droneThreads) {
        if (t.joinable()) {
            t.join();
        }
    }
    return 0;
}

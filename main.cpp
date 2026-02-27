#include <iostream>
#include <fstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <string>

using  namespace std;

mutex mtx[8];

int getDroneData(float *latitude, float *longitude, float *altitude) {
    static int counter = 0;
    int droneId = counter % 8;
    counter++;

    *latitude  = 45.0f + (float)droneId * 0.1f + (rand() % 100) / 1000.0f;
    *longitude = 9.0f  + (float)droneId * 0.1f + (rand() % 100) / 1000.0f;
    *altitude  = 100.0f + (float)droneId * 10.0f + (rand() % 50);

    if (rand() % 20 == 0) return -1;

    return droneId;
}

struct Drone {
    float latitude  = 0.0f;
    float longitude = 0.0f;
    float altitude  = 0.0f;
    bool valid = false;
};

bool running = true;

Drone drones[8];


void WriterThread() {
    while (running) {
        float lat, lon, alt;
        int droneId = getDroneData(&lat, &lon, &alt);

        if (droneId >= 0) {
            mtx[droneId].lock();

            drones[droneId].latitude = lat;
            drones[droneId].longitude = lon;
            drones[droneId].altitude = alt;
            drones[droneId].valid = true;

            mtx[droneId].unlock();
        }
    }
}

void ReaderThread(int droneId, string baseName) {
    string filename = baseName + to_string(droneId) + ".csv";

    ofstream file(filename);
    file << "latitude,longitude,altitude" << endl;

    while (running) {
        this_thread::sleep_for(chrono::milliseconds(1000));

        Drone drone;

        mtx[droneId].lock();
        drone = drones[droneId];
        mtx[droneId].unlock();

        if (drone.valid) {
            file << drone.latitude << "," << drone.longitude << "," << drone.altitude << endl;
            file.flush();
        }
    }

    file.close();
}


int main() {
    string baseName;
    cout << "Please enter name of your drone base:" << endl;
    cin >> baseName;
    cin.ignore();

    thread writer(WriterThread);
    thread readers[8];

    for (int i = 0; i < 8; i++) {
        readers[i] = thread(ReaderThread, i, baseName);
    }

    std::cout << "Premi INVIO per terminare...\n";
    std::cin.get();
    running = false;

    writer.join();
    for (auto & reader : readers) {
        reader.join();
    }
}
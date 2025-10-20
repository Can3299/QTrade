#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <csignal>
#include <unistd.h>  // Fork
#include "./include/log.hpp"

using namespace std;

const int checkDelay = 5;  // Seconds


void isAlive(const string programPath) {
    pid_t pid = fork();

    if (pid == 0) {
        // Start First Progress
        system(programPath.c_str());
    } else {
        while (true) {
            if (kill(pid, 0) == 0) {  // Main Progress Is Alive

            } else {
                // New Progress
                pid = fork();
                
                if (pid == 0) {
                    // Main Progress
                    system(programPath.c_str());
                }
            }
            this_thread::sleep_for(chrono::seconds(checkDelay));
        }
    }   
}

int main() {
    const string programPath = "./TradingBot.run";

    thread t1(isAlive, ref(programPath));
}
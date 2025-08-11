#pragma once
#include <chrono>
#include <vector>
#include <string>
#include <iomanip>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif
#include <numeric>
#include <algorithm>
#include <iostream>


class PerformanceMonitor
{
private:
    std::vector<std::chrono::microseconds> responseTimes;
    std::chrono::high_resolution_clock::time_point requestStartTime;
    std::string logFile;
    bool enabled;

public:
    PerformanceMonitor();

    void startRequest();
    void endRequest(const std::string& request, const std::string& approach = "unknown");
    double getCurrentCpuUsage();
    void printSummary();
};

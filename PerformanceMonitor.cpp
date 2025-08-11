#define _CRT_SECURE_NO_WARNINGS  // Add this at the top
#include "PerformanceMonitor.h"

PerformanceMonitor::PerformanceMonitor() : enabled(false) {
    // Create log file in shared directory
    char* userProfile = getenv("USERPROFILE");
    if (userProfile) {
        logFile = std::string(userProfile) + "\\Documents\\BankingApp\\performance_log.csv";
    }
    else {
        logFile = ".\\BankingApp\\performance_log.csv";
    }

    // Check if performance monitoring is enabled
    std::string flagFile = std::string(userProfile ? userProfile : ".") + "\\Documents\\BankingApp\\enable_performance_log.flag";
    enabled = std::ifstream(flagFile).good();

    if (enabled) {
        // Initialize CSV file with headers
        std::ofstream log(logFile, std::ios::app);
        if (log.tellp() == 0) { // File is empty, add headers
            log << "Timestamp,Request,ResponseTime_ms,CPU_Usage_%,Approach\n";
        }
        log.close();
    }
}

void PerformanceMonitor::startRequest() {
    if (enabled) {
        requestStartTime = std::chrono::high_resolution_clock::now();
    }
}

void PerformanceMonitor::endRequest(const std::string& request, const std::string& approach) {
    if (!enabled) return;

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - requestStartTime);
    responseTimes.push_back(duration);

    // Get current CPU usage (simplified version)
    double cpuUsage = getCurrentCpuUsage();

    // Log to CSV
    std::ofstream log(logFile, std::ios::app);
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    // Use safer time formatting
    struct tm timeInfo;
    if (localtime_s(&timeInfo, &time_t) == 0) {
        log << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S") << ","
            << "\"" << request << "\","
            << (duration.count() / 1000.0) << ","
            << cpuUsage << ","
            << approach << "\n";
    }
    else {
        log << "Invalid Time" << ","
            << "\"" << request << "\","
            << (duration.count() / 1000.0) << ","
            << cpuUsage << ","
            << approach << "\n";
    }
    log.close();
}

double PerformanceMonitor::getCurrentCpuUsage() {
#ifdef _WIN32
    static ULARGE_INTEGER lastCPU, lastSysCPU, lastUserCPU;
    static int numProcessors;
    static HANDLE self = GetCurrentProcess();
    static bool first = true;

    if (first) {
        SYSTEM_INFO sysInfo;
        FILETIME ftime, fsys, fuser;

        GetSystemInfo(&sysInfo);
        numProcessors = sysInfo.dwNumberOfProcessors;

        GetSystemTimeAsFileTime(&ftime);
        memcpy(&lastCPU, &ftime, sizeof(FILETIME));

        GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);
        memcpy(&lastSysCPU, &fsys, sizeof(FILETIME));
        memcpy(&lastUserCPU, &fuser, sizeof(FILETIME));
        first = false;
        return 0.0;
    }

    FILETIME ftime, fsys, fuser;
    ULARGE_INTEGER now, sys, user;

    GetSystemTimeAsFileTime(&ftime);
    memcpy(&now, &ftime, sizeof(FILETIME));

    GetProcessTimes(self, &ftime, &ftime, &fsys, &fuser);
    memcpy(&sys, &fsys, sizeof(FILETIME));
    memcpy(&user, &fuser, sizeof(FILETIME));

    double percent = (double)(sys.QuadPart - lastSysCPU.QuadPart) +
        (user.QuadPart - lastUserCPU.QuadPart);
    percent /= (now.QuadPart - lastCPU.QuadPart);
    percent /= numProcessors;
    lastCPU = now;
    lastUserCPU = user;
    lastSysCPU = sys;

    return percent * 100.0;
#else
    return 0.0; // Simplified for non-Windows
#endif
}

void PerformanceMonitor::printSummary() {
    if (!enabled || responseTimes.empty()) {
        if (enabled) {
            std::cout << "\n=== Performance Summary ===" << std::endl;
            std::cout << "No requests processed yet." << std::endl;
            std::cout << "Performance log: " << logFile << std::endl;
        }
        return;
    }

    std::vector<double> times;
    for (const auto& t : responseTimes) {
        times.push_back(t.count() / 1000.0); // Convert to milliseconds
    }

    std::sort(times.begin(), times.end());

    double avg = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
    double min = times.front();
    double max = times.back();
    double p95 = times[static_cast<size_t>(times.size() * 0.95)];

    std::cout << "\n=== Performance Summary ===" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Requests processed: " << times.size() << std::endl;
    std::cout << "Average response time: " << avg << "ms" << std::endl;
    std::cout << "Min response time: " << min << "ms" << std::endl;
    std::cout << "Max response time: " << max << "ms" << std::endl;
    std::cout << "95th percentile: " << p95 << "ms" << std::endl;
    std::cout << "Performance log: " << logFile << std::endl;
}
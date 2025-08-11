#include <iostream>
#include "BankServer.h"
#include "PerformanceMonitor.h"

/*int main()
{
    BankServer server;

    std::cout << "=== Bank Server Startup ===" << std::endl;
    std::cout << "Choose server mode:" << std::endl;
    std::cout << "1. Polling mode (simpleStart) - for performance comparison" << std::endl;
    std::cout << "2. Event-driven mode (start) - for performance comparison" << std::endl;
    std::cout << "3. Default event-driven mode" << std::endl;
    std::cout << "\nEnter choice (1-3): ";

    int choice;
    std::cin >> choice;

    std::cout << "\nPerformance logging is " <<
        (std::ifstream(server.getSharedDir() + "\\enable_performance_log.flag").good() ?
            "ENABLED" : "DISABLED") << std::endl;
    std::cout << "To enable logging, create 'enable_performance_log.flag' in: "
        << server.getSharedDir() << std::endl << std::endl;

    switch (choice) {
    case 1:
        std::cout << "Starting server in POLLING mode..." << std::endl;
        std::cout << "Performance will be logged as 'polling' approach." << std::endl;
        server.simpleStart();
        break;

    case 2:
        std::cout << "Starting server in EVENT-DRIVEN mode..." << std::endl;
        std::cout << "Performance will be logged as 'event-driven' approach." << std::endl;
        server.start();
        break;

    case 3:
    default:
        std::cout << "Starting server in default event-driven mode..." << std::endl;
        server.start();
        break;
    }

    // Print summary when server shuts down
    server.getPerfMonitor().printSummary();

    return 0;
}*/


int main()
{
    BankServer server;

    server.simpleStart();

    return 0;
}
#include "BankServer.h"
#include <future>
#include <atomic>
#include <csignal>

std::atomic<bool> g_running(true);

std::string 
BankServer::getSharedDir() const {
    return fileDb.getSharedDir();
}

// If you need access to the FileDb object itself
const FileDbManagement&
BankServer::getFileDb() const {
    return fileDb;
}

PerformanceMonitor& 
BankServer::getPerfMonitor() 
{
    return perfMonitor;
}

void 
signalHandler(int signal) {
    std::cout << "\nShutdown signal received. Stopping server..." << std::endl;
    g_running = false;
}

TransactionType 
parseCommandType(const std::string& command) 
{
    if (command == "CREATE_ACCOUNT") return TransactionType::CREATE_ACCOUNT;
    if (command == "DEPOSIT") return TransactionType::DEPOSIT;
    if (command == "WITHDRAW") return TransactionType::WITHDRAW;
    if (command == "GET_ACCOUNT") return TransactionType::GET_ACCOUNT;
    if (command == "LIST_ACCOUNTS") return TransactionType::LIST_ACCOUNTS;
    if (command == "DELETE_ACCOUNT") return TransactionType::DELETE_ACCOUNT;
    if (command == "LOGIN") return TransactionType::LOGIN;
    return TransactionType::UNKNOWN;
}

bool 
isValidAccountNumber(const std::string& accountNum)
{
    return !accountNum.empty() && accountNum.length() <= 20;
}

bool 
isValidAmount(double amount)
{
    return amount > 0 && amount <= 1000000;
}

// JSON-like string builder with proper escaping
std::string 
escapeJson(const std::string& str) 
{
    std::string escaped;
    for (char c : str) {
        switch (c) {
        case '"': escaped += "\\\""; break;
        case '\\': escaped += "\\\\"; break;
        case '\n': escaped += "\\n"; break;
        case '\r': escaped += "\\r"; break;
        case '\t': escaped += "\\t"; break;
        default: escaped += c; break;
        }
    }
    return escaped;
}

std::string 
buildResponse(bool success, const std::string& message, const std::string& data = "") 
{
    std::string response = "{";
    response += "\"success\":" + std::string(success ? "true" : "false");
    response += ",\"message\":\"" + escapeJson(message) + "\"";
    if (!data.empty()) {
        response += ",\"data\":" + data;
    }
    response += "}";
    return response;
}

std::string 
buildAccountData(const Account& account) 
{
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << account.balance;

    std::string data = "{";
    data += "\"accountNumber\":\"" + escapeJson(account.accountNumber) + "\",";
    data += "\"ownerName\":\"" + escapeJson(account.ownerName) + "\",";
    data += "\"balance\":" + ss.str();
    data += "}";
    return data;
}


BankServer::BankServer() 
{
    // Get directories from fileDb
    std::string sharedDir = fileDb.getSharedDir();
    REQUEST_FILE = sharedDir + "\\bank_request.txt";
    RESPONSE_FILE = sharedDir + "\\bank_response.txt";
}

// Get current timestamp as string
std::string 
BankServer::getCurrentTimestamp() 
{
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);

    #ifdef _WIN32
        // Use the safer localtime_s for Windows/Visual Studio
        struct tm timeInfo;
        if (localtime_s(&timeInfo, &time_t) == 0) {
            std::stringstream ss;
            ss << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S");
            return ss.str();
        }
        else {
            return "Invalid Time";
        }
    #else
        // Use localtime for other platforms
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    #endif
}

// Save account to file
bool 
BankServer::saveAccountToFile(const Account& account) 
{
    try {
        std::string filename = fileDb.getAccountsDir() + "\\" + account.accountNumber + ".txt";

        // Build account data string
        std::stringstream content;
        content << "ACCOUNT_NUMBER=" << account.accountNumber << std::endl;
        content << "OWNER_NAME=" << account.ownerName << std::endl;
        content << std::fixed << std::setprecision(2);
        content << "BALANCE=" << account.balance << std::endl;
        content << "CREATED=" << getCurrentTimestamp() << std::endl;

        // Use fileDb to save the content
        return fileDb.saveTextFile(filename, content.str());
    }
    catch (const std::exception& e) {
        std::cerr << "Error saving account " << account.accountNumber << ": " << e.what() << std::endl;
        return false;
    }
}

// Load account from file
bool 
BankServer::loadAccountFromFile(const std::string& filename) 
{
    try 
    {
        std::string content;
        if (!fileDb.loadTextFile(filename, content)) 
        {
            return false;
        }

        Account account;
        std::stringstream ss(content);
        std::string line;

        while (std::getline(ss, line)) 
        {
            size_t pos = line.find('=');
            if (pos == std::string::npos) continue;

            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);

            if (key == "ACCOUNT_NUMBER") {
                account.accountNumber = value;
            }
            else if (key == "OWNER_NAME") {
                account.ownerName = value;
            }
            else if (key == "BALANCE") {
                account.balance = std::stod(value);
            }
            // We can ignore CREATED timestamp for now
        }

        // Validate that retrieval of all required data
        if (!account.accountNumber.empty() && !account.ownerName.empty()) 
        {
            accounts[account.accountNumber] = account;
            return true;
        }

        return false;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error loading account from " << filename << ": " << e.what() << std::endl;
        return false;
    }
}

// Load all accounts from the accounts directory
void 
BankServer::loadAllAccounts()
{
    try 
    {
        // Use fileDb to get list of account files
        std::vector<std::string> accountFiles = fileDb.listFilesInDirectory(fileDb.getAccountsDir(), ".txt");

        if (accountFiles.empty()) 
        {
            std::cout << "No account files found. Accounts directory will be created when first account is added." << std::endl;
            return;
        }

        int loadedCount = 0;
        for (const std::string& filename : accountFiles) 
        {
            if (loadAccountFromFile(filename))
                loadedCount++;
        }

        std::cout << "Loaded " << loadedCount << " accounts from disk." << std::endl;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error loading accounts: " << e.what() << std::endl;
    }
}

// Delete account file
bool 
BankServer::deleteAccountFile(const std::string& accountNumber) 
{
    try 
    {
        std::string filename = fileDb.getAccountsDir() + "\\" + accountNumber + ".txt";
        return fileDb.deleteFile(filename);
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error deleting account file: " << e.what() << std::endl;
        return false;
    }
}

// Parse simple command format: COMMAND|param1|param2|param3
std::vector<std::string> 
parseCommand(const std::string& line) 
{
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;

    while (std::getline(ss, part, '|'))
        parts.push_back(part);

    return parts;
}

std::string 
BankServer::handleCreateAccount(const std::vector<std::string>& parts)
{
    if (parts.size() < 4)
        return buildResponse(false, "Invalid CREATE_ACCOUNT parameters");

    std::string accountNum = parts[1];
    std::string ownerName = parts[2];
    std::string pin = (parts.size() >= 5) ? parts[4] : "";

    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    if (ownerName.empty())
        return buildResponse(false, "Owner name cannot be empty");

    double initialBalance;
    try {
        initialBalance = std::stod(parts[3]);
    }
    catch (const std::exception&) {
        return buildResponse(false, "Invalid initial balance format");
    }

    if (initialBalance < 0)
        return buildResponse(false, "Initial balance cannot be negative");

    if (accounts.find(accountNum) != accounts.end())
        return buildResponse(false, "Account already exists");

    // Create and save account
    Account newAccount(accountNum, ownerName, initialBalance, pin);
    accounts[accountNum] = newAccount;

    if (!saveAccountToFile(newAccount)) {
        accounts.erase(accountNum);
        return buildResponse(false, "Failed to save account to disk");
    }

    return buildResponse(true, "Account created successfully", buildAccountData(newAccount));
}

std::string 
BankServer::handleDeposit(const std::vector<std::string>& parts)
{
    if (parts.size() < 3)
        return buildResponse(false, "Invalid DEPOSIT parameters");

    std::string accountNum = parts[1];
    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    double amount;
    try {
        amount = std::stod(parts[2]);
    }
    catch (const std::exception&) {
        return buildResponse(false, "Invalid amount format");
    }

    auto it = accounts.find(accountNum);
    if (it == accounts.end())
        return buildResponse(false, "Account not found");

    if (!isValidAmount(amount))
        return buildResponse(false, "Invalid deposit amount");

    // Update balance
    it->second.balance += amount;

    if (!saveAccountToFile(it->second)) {
        it->second.balance -= amount; // Rollback
        return buildResponse(false, "Failed to save account changes");
    }

    return buildResponse(true, "Deposit successful", buildAccountData(it->second));
}

std::string 
BankServer::handleWithdraw(const std::vector<std::string>& parts)
{
    if (parts.size() < 3)
        return buildResponse(false, "Invalid WITHDRAW parameters");

    std::string accountNum = parts[1];
    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    double amount;
    try 
    {
        amount = std::stod(parts[2]);
    }
    catch (const std::exception&) {
        return buildResponse(false, "Invalid amount format");
    }

    auto it = accounts.find(accountNum);
    if (it == accounts.end())
        return buildResponse(false, "Account not found");
    if (!isValidAmount(amount))
        return buildResponse(false, "Invalid withdrawal amount");
    if (amount > it->second.balance)
        return buildResponse(false, "Insufficient funds");

    // Update balance
    it->second.balance -= amount;

    if (!saveAccountToFile(it->second)) {
        it->second.balance += amount; // Rollback
        return buildResponse(false, "Failed to save account changes");
    }

    return buildResponse(true, "Withdrawal successful", buildAccountData(it->second));
}

std::string 
BankServer::handleGetAccount(const std::vector<std::string>& parts)
{
    if (parts.size() < 2)
        return buildResponse(false, "Invalid GET_ACCOUNT parameters");

    std::string accountNum = parts[1];
    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    auto it = accounts.find(accountNum);
    if (it == accounts.end())
        return buildResponse(false, "Account not found");

    return buildResponse(true, "Account found", buildAccountData(it->second));
}

std::string
BankServer::handleLogin(const std::vector<std::string>& parts)
{
    if (parts.size() < 3)
        return buildResponse(false, "Invalid LOGIN parameters");

    std::string accountNum = parts[1];
    std::string pin = parts[2];

    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    auto it = accounts.find(accountNum);
    if (it == accounts.end())
        return buildResponse(false, "Account not found");

    // Simple PIN check (in real app, use proper hashing)
    if (!it->second.hashedPin.empty() && it->second.hashedPin != pin)
        return buildResponse(false, "Invalid PIN");

    it->second.isLoggedIn = true;
    return buildResponse(true, "Login successful", buildAccountData(it->second));
}

std::string 
BankServer::handleListAccounts(const std::vector<std::string>& parts)
{
    std::string accountsList = "[";
    bool first = true;
    for (const auto& pair : accounts) 
    {
        if (!first) accountsList += ",";
        accountsList += buildAccountData(pair.second);
        first = false;
    }
    accountsList += "]";

    return buildResponse(true, "Found " + std::to_string(accounts.size()) + " accounts", accountsList);
}

std::string 
BankServer::handleDeleteAccount(const std::vector<std::string>& parts)
{
    if (parts.size() < 2)
        return buildResponse(false, "Invalid DELETE_ACCOUNT parameters");

    std::string accountNum = parts[1];
    if (!isValidAccountNumber(accountNum))
        return buildResponse(false, "Invalid account number");

    auto it = accounts.find(accountNum);
    if (it == accounts.end())
        return buildResponse(false, "Account not found");

    if (!deleteAccountFile(accountNum))
        return buildResponse(false, "Failed to delete account file");

    accounts.erase(it);
    return buildResponse(true, "Account deleted successfully");
}

std::string 
BankServer::processRequest(const std::string& request)
{
    auto parts = parseCommand(request);
    if (parts.empty())
        return buildResponse(false, "Empty request");

    TransactionType cmdType = parseCommandType(parts[0]);

    try 
    {
        switch (cmdType) 
        {
            case TransactionType::CREATE_ACCOUNT:
                return handleCreateAccount(parts);

            case TransactionType::DEPOSIT:
                return handleDeposit(parts);

            case TransactionType::WITHDRAW:
                return handleWithdraw(parts);

            case TransactionType::GET_ACCOUNT:
                return handleGetAccount(parts);

            case TransactionType::LOGIN:
                return handleLogin(parts);

            case TransactionType::LIST_ACCOUNTS:
                return handleListAccounts(parts);

            case TransactionType::DELETE_ACCOUNT:
                return handleDeleteAccount(parts);

            case TransactionType::UNKNOWN:
            default:
                return buildResponse(false, "Unknown command: " + parts[0]);
        }
    }
    catch (const std::exception& e) 
    {
        return buildResponse(false, "Server error: " + std::string(e.what()));
    }
}

void 
BankServer::simpleStart() 
{
    currentApproach = "polling";  // Set the approach


    std::cout << "=== Simple Banking Server (File-Based Communication) ===" << std::endl;
    std::cout << "Shared directory: " << fileDb.getSharedDir() << std::endl;
    std::cout << "Accounts directory: " << fileDb.getAccountsDir() << std::endl;
    std::cout << "Watching for requests in: " << REQUEST_FILE << std::endl;
    std::cout << "Responses will be written to: " << RESPONSE_FILE << std::endl;

    // Load existing accounts from disk
    loadAllAccounts();

    std::cout << "Press Ctrl+C to stop server." << std::endl;
    std::cout << "Total accounts loaded: " << accounts.size() << std::endl << std::endl;

    // Clean up any existing communication files
    std::remove(REQUEST_FILE.c_str());
    std::remove(RESPONSE_FILE.c_str());

    // Main server loop
    while (true) 
    {
        try 
        {
            // Check if request file exists
            std::ifstream requestFile(REQUEST_FILE);
            if (requestFile.is_open()) {
                std::string request;
                std::getline(requestFile, request);
                requestFile.close();

                if (!request.empty()) {
                    std::cout << "Processing request: " << request << std::endl;

                    // Process the request
                    std::string response = processRequest(request);

                    // Write response with error handling
                    std::ofstream responseFile(RESPONSE_FILE);
                    if (responseFile.is_open()) 
                    {
                        responseFile << response;
                        responseFile.flush(); // Ensure data is written immediately
                        responseFile.close();

                        std::cout << "Response: " << response << std::endl << std::endl;
                    }
                    else
                        std::cerr << "Error: Could not write response file!" << std::endl;

                    // Clean up request file
                    std::remove(REQUEST_FILE.c_str());
                }
            }
        }
        catch (const std::exception& e) 
        {
            std::cerr << "Server error: " << e.what() << std::endl;
        }

        // Sleep for a bit to avoid busy waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void BankServer::processRequestFile()
{
    try
    {
        std::ifstream requestFile(REQUEST_FILE);
        if (requestFile.is_open()) {
            std::string request;
            std::getline(requestFile, request);
            requestFile.close();

            if (!request.empty()) {
                std::cout << "Processing request: " << request << std::endl;

                // START PERFORMANCE MONITORING
                perfMonitor.startRequest();

                // Process the request
                std::string response = processRequest(request);

                // Write response with error handling
                std::ofstream responseFile(RESPONSE_FILE);
                if (responseFile.is_open())
                {
                    responseFile << response;
                    responseFile.flush();
                    responseFile.close();

                    std::cout << "Response: " << response << std::endl << std::endl;
                }
                else
                    std::cerr << "Error: Could not write response file!" << std::endl;

                // END PERFORMANCE MONITORING
                perfMonitor.endRequest(request, "event-driven"); // or "polling" for old version

                // Clean up request file
                std::remove(REQUEST_FILE.c_str());
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Server error processing request: " << e.what() << std::endl;
    }
}


#ifdef _WIN32
// Windows-specific file monitoring using ReadDirectoryChangesW
void 
BankServer::startFileMonitoring()
{
    std::string sharedDir = fileDb.getSharedDir();

    // Convert to wide string for Windows API
    std::wstring widePath(sharedDir.begin(), sharedDir.end());

    HANDLE hDir = CreateFileW(
        widePath.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (hDir == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to open directory for monitoring: " << GetLastError() << std::endl;
        return;
    }

    std::cout << "File monitoring started for directory: " << sharedDir << std::endl;

    char buffer[1024];
    DWORD bytesReturned;
    OVERLAPPED overlapped = {};
    overlapped.hEvent = CreateEvent(NULL, FALSE, FALSE, NULL);

    while (g_running) {
        BOOL result = ReadDirectoryChangesW(
            hDir,
            buffer,
            sizeof(buffer),
            FALSE, // Don't monitor subdirectories
            FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_CREATION,
            &bytesReturned,
            &overlapped,
            NULL
        );

        if (!result) {
            std::cerr << "ReadDirectoryChangesW failed: " << GetLastError() << std::endl;
            break;
        }

        // Wait for notification with timeout
        DWORD waitResult = WaitForSingleObject(overlapped.hEvent, 1000); // 1 second timeout

        if (waitResult == WAIT_OBJECT_0) {
            // Get the result
            if (!GetOverlappedResult(hDir, &overlapped, &bytesReturned, FALSE)) {
                std::cerr << "GetOverlappedResult failed: " << GetLastError() << std::endl;
                continue;
            }

            // Process the notification
            FILE_NOTIFY_INFORMATION* pNotify = (FILE_NOTIFY_INFORMATION*)buffer;

            while (pNotify) {
                // Convert filename to string
                std::wstring wFileName(pNotify->FileName, pNotify->FileNameLength / sizeof(WCHAR));
                std::string fileName(wFileName.begin(), wFileName.end());

                // Check if this is our request file
                if (fileName == "bank_request.txt" &&
                    (pNotify->Action == FILE_ACTION_ADDED || pNotify->Action == FILE_ACTION_MODIFIED)) {

                    std::cout << "Request file detected, processing..." << std::endl;

                    // Give the file system a moment to complete the write
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));

                    processRequestFile();
                }

                // Move to next notification
                if (pNotify->NextEntryOffset == 0) break;
                pNotify = (FILE_NOTIFY_INFORMATION*)((char*)pNotify + pNotify->NextEntryOffset);
            }
        }
        else if (waitResult == WAIT_TIMEOUT) {
            // Timeout is normal, just continue the loop
            continue;
        }
        else {
            std::cerr << "WaitForSingleObject failed: " << GetLastError() << std::endl;
            break;
        }
    }

    CloseHandle(overlapped.hEvent);
    CloseHandle(hDir);
    std::cout << "File monitoring stopped." << std::endl;
}

#else
// Linux/Unix implementation using inotify
#include <sys/inotify.h>
#include <unistd.h>

void BankServer::startFileMonitoring()
{
    std::string sharedDir = fileDb.getSharedDir();

    int inotifyFd = inotify_init1(IN_NONBLOCK);
    if (inotifyFd == -1) {
        std::cerr << "Failed to initialize inotify" << std::endl;
        return;
    }

    int watchDescriptor = inotify_add_watch(inotifyFd, sharedDir.c_str(), IN_CREATE | IN_MODIFY);
    if (watchDescriptor == -1) {
        std::cerr << "Failed to add watch for directory: " << sharedDir << std::endl;
        close(inotifyFd);
        return;
    }

    std::cout << "File monitoring started for directory: " << sharedDir << std::endl;

    char buffer[4096];

    while (g_running) {
        ssize_t length = read(inotifyFd, buffer, sizeof(buffer));

        if (length == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No events available, sleep briefly
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            else {
                std::cerr << "Error reading inotify events" << std::endl;
                break;
            }
        }

        // Process events
        ssize_t i = 0;
        while (i < length) {
            struct inotify_event* event = (struct inotify_event*)&buffer[i];

            if (event->len > 0) {
                std::string fileName = event->name;

                if (fileName == "bank_request.txt" &&
                    (event->mask & (IN_CREATE | IN_MODIFY))) {

                    std::cout << "Request file detected, processing..." << std::endl;

                    // Give the file system a moment to complete the write
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));

                    processRequestFile();
                }
            }

            i += sizeof(struct inotify_event) + event->len;
        }
    }

    inotify_rm_watch(inotifyFd, watchDescriptor);
    close(inotifyFd);
    std::cout << "File monitoring stopped." << std::endl;
}
#endif

void
BankServer::start()
{
    currentApproach = "event-driven";

    std::cout << "=== Simple Banking Server (Efficient File-Based Communication) ===" << std::endl;
    std::cout << "Shared directory: " << fileDb.getSharedDir() << std::endl;
    std::cout << "Accounts directory: " << fileDb.getAccountsDir() << std::endl;
    std::cout << "Watching for requests in: " << REQUEST_FILE << std::endl;
    std::cout << "Responses will be written to: " << RESPONSE_FILE << std::endl;

    // Setup signal handlers for graceful shutdown
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    // Load existing accounts from disk
    loadAllAccounts();

    std::cout << "Press Ctrl+C to stop server." << std::endl;
    std::cout << "Total accounts loaded: " << accounts.size() << std::endl << std::endl;

    // Clean up any existing communication files
    std::remove(REQUEST_FILE.c_str());
    std::remove(RESPONSE_FILE.c_str());

    // Start file monitoring in a separate thread using std::async
    std::future<void> monitoringTask = std::async(std::launch::async, [this]() {
        startFileMonitoring();
        });

    std::cout << "Server started with efficient file monitoring." << std::endl;
    std::cout << "CPU usage should be minimal when idle." << std::endl;

    // Main thread can do other work or just wait
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "Shutting down server..." << std::endl;

    // Wait for monitoring thread to finish
    monitoringTask.wait();

    std::cout << "Server shutdown complete." << std::endl;
}
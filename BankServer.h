#pragma once
#include <string>
#include <map>
#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>
#include <vector>
#include <iomanip>
#include <fstream>
#include "FileDbManagement.h"
#include "PerformanceMonitor.h"

struct Account 
{
    std::string accountNumber;
    std::string ownerName;
    double balance;
    std::string hashedPin;
    std::string createdDate;
    bool isLoggedIn;

    Account() : balance(0.0) {}
    Account(const std::string& num, const std::string& name, double bal, const std::string& pin = "")
        : accountNumber(num), ownerName(name), balance(bal), hashedPin(pin), isLoggedIn(false) {
    }
};

enum class TransactionType
{
    CREATE_ACCOUNT,
    DEPOSIT,
    WITHDRAW,
    GET_ACCOUNT,
    LIST_ACCOUNTS,
    DELETE_ACCOUNT,
    LOGIN,
    UNKNOWN
};

struct Transaction 
{
    std::string accountNumber;
    TransactionType type;
    double amount;
    double balanceAfter;
    std::string timestamp;

    Transaction(const std::string& account, TransactionType t, double amt, double balance)
        : accountNumber(account), type(t), amount(amt), balanceAfter(balance) {
    }
};

class BankServer
{
    private:
        FileDbManagement fileDb;
        std::map<std::string, Account> accounts;
        std::string REQUEST_FILE;
        std::string RESPONSE_FILE;
        std::string currentApproach = "unknown";
        PerformanceMonitor perfMonitor;

        // Account management
        bool saveAccountToFile(const Account& account);
        bool loadAccountFromFile(const std::string& filename);
        void loadAllAccounts();
        bool deleteAccountFile(const std::string& accountNumber);
        std::string getCurrentTimestamp();

        std::string handleCreateAccount(const std::vector<std::string>& parts);
        std::string handleDeposit(const std::vector<std::string>& parts);
        std::string handleWithdraw(const std::vector<std::string>& parts);
        std::string handleGetAccount(const std::vector<std::string>& parts);
        std::string handleLogin(const std::vector<std::string>& parts);
        std::string handleListAccounts(const std::vector<std::string>& parts);
        std::string handleDeleteAccount(const std::vector<std::string>& parts);

        std::string processRequest(const std::string& request);

    public:
        BankServer();
        std::string getSharedDir() const;

        // If you need access to the FileDb object itself
        const FileDbManagement& getFileDb() const;
        PerformanceMonitor& getPerfMonitor();

        void startFileMonitoring();
        void processRequestFile();

        void simpleStart();
        void start();
};
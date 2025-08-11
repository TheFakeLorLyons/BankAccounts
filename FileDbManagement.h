#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#include <direct.h>
#else
#include <sys/stat.h>
#include <dirent.h>
#endif

class FileDbManagement
{
    private:
        std::string SHARED_DIR;
        std::string ACCOUNTS_DIR;

        std::string getDocumentsPath();

    public:
        FileDbManagement();

        bool createDirectory(const std::string& path);
        bool directoryExists(const std::string& path);
        bool saveTextFile(const std::string& filename, const std::string& content);
        bool loadTextFile(const std::string& filename, std::string& content);
        bool deleteFile(const std::string& filename);
        std::vector<std::string> listFilesInDirectory(const std::string& directory, const std::string& extension = ".txt");

        std::string getSharedDir() const { return SHARED_DIR; }
        std::string getAccountsDir() const { return ACCOUNTS_DIR; }
};
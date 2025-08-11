#include "FileDbManagement.h"
#include <errno.h>

FileDbManagement::FileDbManagement() 
{
    SHARED_DIR = getDocumentsPath();
    ACCOUNTS_DIR = SHARED_DIR + "\\accounts";

    // Create the directories
    createDirectory(SHARED_DIR);
    createDirectory(ACCOUNTS_DIR);
}

// Get Documents folder path
std::string 
FileDbManagement::getDocumentsPath() 
{
    #ifdef _WIN32
        PWSTR path;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &path))) 
        {
            std::wstring wpath(path);
            std::string result(wpath.begin(), wpath.end());
            CoTaskMemFree(path);
            return result + "\\BankingApp";
        }
    #endif
        // Fallback
        return "./BankingApp";
}

// Create directory if it doesn't exist
bool 
FileDbManagement::createDirectory(const std::string& path) 
{
    try 
    {
        #ifdef _WIN32
                return _mkdir(path.c_str()) == 0 || errno == EEXIST;
        #else
                return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
        #endif
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error creating directory " << path << ": " << e.what() << std::endl;
        return false;
    }
}

// Check if directory exists
bool 
FileDbManagement::directoryExists(const std::string& path) 
{
    #ifdef _WIN32
        DWORD attributes = GetFileAttributesA(path.c_str());
        return (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY));
    #else
        struct stat info;
        return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
    #endif
}

// Save text content to file
bool 
FileDbManagement::saveTextFile(const std::string& filename, const std::string& content) 
{
    try 
    {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Could not open file for writing: " << filename << std::endl;
            return false;
        }

        file << content;
        file.close();
        return true;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error saving file " << filename << ": " << e.what() << std::endl;
        return false;
    }
}

// Load text content from file
bool 
FileDbManagement::loadTextFile(const std::string& filename, std::string& content) 
{
    try 
    {
        std::ifstream file(filename);
        if (!file.is_open())
            return false;

        // Read entire file into string
        std::string line;
        content.clear();
        while (std::getline(file, line))
            content += line + "\n";

        file.close();
        return true;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error loading file " << filename << ": " << e.what() << std::endl;
        return false;
    }
}

// Delete file
bool 
FileDbManagement::deleteFile(const std::string& filename) 
{
    try 
    {
        return std::remove(filename.c_str()) == 0;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error deleting file " << filename << ": " << e.what() << std::endl;
        return false;
    }
}

// List files in directory with given extension
std::vector<std::string> 
FileDbManagement::listFilesInDirectory(const std::string& directory, const std::string& extension)
{
    std::vector<std::string> files;

    try 
    {
        if (!directoryExists(directory)) 
            return files;

        #ifdef _WIN32
                WIN32_FIND_DATAA findData;
                std::string searchPath = directory + "\\*" + extension;
                HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);

                if (hFind != INVALID_HANDLE_VALUE) {
                    do {
                        if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                            files.push_back(directory + "\\" + std::string(findData.cFileName));
                        }
                    } while (FindNextFileA(hFind, &findData));
                    FindClose(hFind);
                }
        #else
                DIR* dir = opendir(directory.c_str());
                if (dir) {
                    struct dirent* entry;
                    while ((entry = readdir(dir)) != nullptr) {
                        std::string filename = entry->d_name;
                        if (filename.length() > extension.length() &&
                            filename.substr(filename.length() - extension.length()) == extension) {
                            files.push_back(directory + "/" + filename);
                        }
                    }
                    closedir(dir);
                }
        #endif
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error listing files in directory " << directory << ": " << e.what() << std::endl;
    }

    return files;
}
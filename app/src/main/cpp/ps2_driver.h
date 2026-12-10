#pragma once
#include <string>
#include <vector>
class PS2Driver {
public:
    static const char* kDriverDir;
    std::vector<std::string> listDrivers();
    std::string pickDriverForGpu(const std::string& gpuName);
    bool loadDriver(const std::string& zipPath);
    std::string getActiveDriver() const;
private:
    std::string activeDriver;
};

#pragma once

#include <string>
#include <fstream>
#include <chrono>
#include <mutex>

class Logger {
public:
    explicit Logger(const std::string& filename);
    ~Logger();
    void event(char type, const std::string& message);
    void info(const std::string& message);
    void error(const std::string& message);
private:
    std::chrono::steady_clock::time_point startTime;
    std::ofstream outputFile; 
    std::mutex writeMutex; 
    
    std::string colorForType(char type);
    std::string timeStamp();
    void write(const std::string& color, const std::string& message);
};
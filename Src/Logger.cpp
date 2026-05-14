#include "Logger.h"
#include <iostream>
#include <stdexcept>
#include <iomanip>
#include <sstream>

Logger::Logger(const std::string& fileName): 
    startTime(std::chrono::steady_clock::now()),
    outputFile(fileName) {
    if (!outputFile) {
        throw std::runtime_error("failed to open log file: " + fileName);
    }
}

Logger::~Logger() {
    if (outputFile.is_open()) {
        outputFile.close();
    }
}

void Logger::event(char type, const std::string& message) {
    write(colorForType(type), message);
}

void Logger::info(const std::string& message) {
    write("\033[36m", message);
}

void Logger::error(const std::string& message) {
    write("\033[31m", message);
}

std::string Logger::colorForType(char type) {
    if (type == 'R') {
        return "\033[32m";
    } else if (type == 'W') {
        return "\033[33m";
    }
    return "\033[0m";
}

void Logger::write(const std::string& color, const std::string& message) {
    std::lock_guard<std::mutex> lock(writeMutex);
    std::string line = timeStamp() + message;
    std::cout << color << line << "\033[0m\n";
    outputFile << line << '\n';
}

std::string Logger::timeStamp() {
    auto now = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();
    std::ostringstream stream;
    stream << '[' << std::fixed << std::setprecision(3) << elapsedMs / 1000.0 << "s] ";
    return stream.str();
}
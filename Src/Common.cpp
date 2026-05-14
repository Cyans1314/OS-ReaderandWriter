#include "Common.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>

std::string modeName(Mode mode) {
    return mode == Mode::ReaderPriority ? "reader priority" : "writer priority";
}

std::string trim(const std::string& input) {
    size_t begin = 0;
    while (begin < input.size() && std::isspace(static_cast<unsigned char>(input[begin]))) {
        ++begin;
    }
    size_t end = input.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
        --end;
    }
    return input.substr(begin, end - begin);
}

std::string toUpper(std::string input) {
    std::transform(input.begin(), input.end(), input.begin(), ::toupper);
    return input;
}

Mode askMode() {
    while(true) {
        std::cout << "Choose priority mode [R/W]: ";
        
        std::string input;
        std::cin >> input;

        input = toUpper(trim(input));
        if (input == "R") {  
            return Mode::ReaderPriority;
        } else if (input == "W") {
            return Mode::WriterPriority;
        } else {
            std::cout <<  "Invalid input. Please input R or W" << std::endl;
        }
    }
}

static bool openDataFile(std::ifstream& inputFile, std::string& datapath) {
    datapath = DATA_PATH;  
    inputFile.open(datapath);
    return inputFile.is_open();
}

static std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream stream(line);
    std::string part;
    while (std::getline(stream, part, ',')) {
        parts.push_back(trim(part));
    }
    return parts;
}

static int parseInt(const std::string& str, int lineNumber, const std::string& fieldName) {
    try {
        size_t pos;
        int value = std::stoi(str, &pos);
        if (pos != str.size()) {
            throw std::invalid_argument("extra characters");
        }
        return value;
    } catch (const std::exception& e) {
        throw std::runtime_error("invalid integer for " + fieldName + " at line " + std::to_string(lineNumber) + ": " + e.what());
    }
}

std::vector<Task> readTasks(std::string& datapath) {
    std::ifstream inputFile;
    if (!openDataFile(inputFile, datapath)) {
        throw std::runtime_error("failed to open data file: " + datapath);
    }
    std::string line;
    if (!std::getline(inputFile, line)) {
        throw std::runtime_error("data file is empty: " + datapath);
    }
    if (trim(line) != "id,type,arrive,duration") {
        throw std::runtime_error("invalid CSV header. Expected: id,type,arrive,duration");
    }

    std::vector<Task> tasks;
    int lineNumber = 1;  
    while (std::getline(inputFile, line)) {
        ++lineNumber;
        if (trim(line).empty()) continue;
        std::vector<std::string> parts = splitCsvLine(line);
        if (parts.size() != 4) {
            throw std::runtime_error("invalid CSV format at line " + std::to_string(lineNumber));
        }
        Task task;
        task.id = parseInt(parts[0], lineNumber, "id");
        if (parts[1].size() != 1 || (parts[1][0] != 'R' && parts[1][0] != 'W')) {
            throw std::runtime_error("invalid type at line " + std::to_string(lineNumber) + ", expected R or W");
        }
        task.type = parts[1][0];
        task.arrive = parseInt(parts[2], lineNumber, "arrive");
        task.duration = parseInt(parts[3], lineNumber, "duration");

        if (task.arrive < 0) {
            throw std::runtime_error("arrive must be greater than or equal to 0 at line " + std::to_string(lineNumber));
        }
        if (task.duration <= 0) {
            throw std::runtime_error("duration must be greater than 0 at line " + std::to_string(lineNumber));
        }
        tasks.push_back(task);
    }

    if (tasks.empty()) {
        throw std::runtime_error("data file has no task rows: " + datapath);
    }

    std::sort(tasks.begin(), tasks.end(), [](const Task& left, const Task& right) {
        if (left.arrive != right.arrive) {
            return left.arrive < right.arrive;
        }
        return left.id < right.id;
    });
    return tasks;
}

std::string logFileName(Mode mode) {
    return mode == Mode::ReaderPriority ? "readerPriority.log" : "writerPriority.log";
}
#pragma once

#include <string>
#include <vector>

const std::string DATA_PATH = "Data/sample.csv";
const int TIME_UNIT_MS = 300;
constexpr int MAX_READER_COUNT = 10;

struct Task {
    int id;
    char type;
    int arrive;
    int duration;
};

enum class Mode {
    ReaderPriority,
    WriterPriority
};

std::string modeName(Mode mode);
std::string trim(const std::string& input);
std::string toUpper(std::string input);
Mode askMode();
std::vector<Task> readTasks(std::string& datapath);
std::string logFileName(Mode mode);
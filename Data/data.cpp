#include <iostream>
#include <fstream>
#include <string> 
#include <vector>
#include <algorithm>
#include <random>
#include <stdexcept>

struct Task {
    int id;
    char type;
    int arrive;
    int duration;
};

struct Options {
    int taskCount = 0, maxArrive = 100, 
        minDuration = 1, maxDuration = 10, 
        readerRate = 60;
    std::string outputPath = "data/sample.csv";
    unsigned int seed = std::random_device{}();
};

int askTaskCount() {
    int taskCount = 0;
    std::cout << "Please input n: ";
    std::cin >> taskCount;
    if (!std::cin || taskCount <= 0) {
        throw std::invalid_argument("n must be a positive integer");
    }
    return taskCount;
}

std::vector<Task> generateTasks(const Options& options) {
    std::vector<Task> tasks;
    std::mt19937 rng(options.seed);
    std::uniform_int_distribution<int> arriveDist(0, options.maxArrive);
    std::uniform_int_distribution<int> durationDist(options.minDuration, options.maxDuration);
    std::uniform_int_distribution<int> rateDist(1, 100);

    for (int i = 1; i <= options.taskCount; ++i) {
        Task task;
        task.id = i;
        task.type = rateDist(rng) <= options.readerRate ? 'R' : 'W';
        task.arrive = arriveDist(rng);
        task.duration = durationDist(rng);
        tasks.push_back(task);
    }

    std::sort(tasks.begin(), tasks.end(), [](const Task& left, const Task& right) {
        if (left.arrive != right.arrive) {
            return left.arrive < right.arrive;
        }
        return left.id < right.id;
    });

    for (int index = 0; index < static_cast<int>(tasks.size()); ++index) {
        tasks[index].id = index + 1;
    }

    return tasks;
}

void writeCsv(const std::string& outputPath, const std::vector<Task>& tasks) {
    std::ofstream outputFile(outputPath);
    if (!outputFile) {
        throw std::runtime_error("failed to open output file: " + outputPath);
    }

    outputFile << "id,type,arrive,duration\n";
    for (const auto& task : tasks) {
        outputFile  << task.id << ','
                    << task.type << ','
                    << task.arrive << ','
                    << task.duration << '\n';
    }
}

int main() {
    try {
        Options options;
        options.taskCount = askTaskCount();
        std::vector<Task> tasks = generateTasks(options);

        writeCsv(options.outputPath, tasks);

        std::cout << "Generated " << tasks.size()
                << " tasks: " << options.outputPath << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
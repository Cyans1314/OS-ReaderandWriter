#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include "Common.h"
#include "Logger.h"
#include "ReaderWriter.h"
#include <thread>

void runTask(const Task& task, ReaderWriter& controller, Logger& logger) {
    std::this_thread::sleep_for(std::chrono::milliseconds(task.arrive * TIME_UNIT_MS));
    
    if (task.type == 'R') {
        logger.event('R', "Reader-" + std::to_string(task.id) + " arrives.");
        controller.enterRead(task);
        std::this_thread::sleep_for(std::chrono::milliseconds(task.duration * TIME_UNIT_MS));
        controller.leaveRead(task);
    } else {
        logger.event('W', "Writer-" + std::to_string(task.id) + " arrives.");
        controller.enterWrite(task);
        std::this_thread::sleep_for(std::chrono::milliseconds(task.duration * TIME_UNIT_MS));
        controller.leaveWrite(task);
    }
}

int main() {
    try {
        Mode mode = askMode();
        std::string dataPath;
        std::vector<Task> tasks = readTasks(dataPath);
        
        Logger logger(logFileName(mode));
        logger.info("Mode: " + modeName(mode));
        logger.info("Data file: " + dataPath);
        logger.info("Total tasks: " + std::to_string(tasks.size()));

        ReaderWriter controller(mode, logger);
        
        std::vector<std::thread> threads;
        threads.reserve(tasks.size());

        for (const Task& task: tasks) {
            threads.emplace_back(runTask, task, std::ref(controller), std::ref(logger));
        }

        for (std::thread& thread : threads) {
            thread.join();
        }

        logger.info("All tasks finished. Log saved to " + logFileName(mode));
    } catch (const std::exception& error) { 
        std::cerr << "\033[31mError: " << error.what() << "\033[0m\n";
        return 1;
    }

    return 0;
}
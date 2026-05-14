#pragma once

#include <vector>
#include <mutex>
#include "Common.h"
#include "Logger.h"
#include <stdexcept>
#include <chrono>
#include <functional>
#include <condition_variable>
#include <atomic>

class ReaderWriter {
public:
    ReaderWriter(Mode mode, Logger& logger);
    
    void enterRead(const Task& task);
    void leaveRead(const Task& task);

    void enterWrite(const Task& task);
    void leaveWrite(const Task& task);

private:
    Mode mode;
    Logger& logger;

    void enterReadReaderPriority(const Task& task);
    void leaveReadReaderPriority(const Task& task);
    void enterWriteReaderPriority(const Task& task);
    void leaveWriteReaderPriority(const Task& task);

    void enterReadWriterPriority(const Task& task);
    void leaveReadWriterPriority(const Task& task);
    void enterWriteWriterPriority(const Task& task);
    void leaveWriteWriterPriority(const Task& task);

    class SemaphoreSet {
    public:
        explicit SemaphoreSet(std::vector<int> initialCounts);
        
        void swait(const std::vector<int>& decrease, const std::function<void()>& onFirstBlock = {});
        void ssignal(const std::vector<int>& increase);
        int countAt(size_t index) const;

    private:
        bool canSubtract(const std::vector<int>& decrease) const;

        mutable std::mutex mutex_;
        std::condition_variable condition_;
        std::vector<int> counts_;
    };

    SemaphoreSet readerPool_; 
    SemaphoreSet rmutex_; 
    SemaphoreSet wmutex_; 
    SemaphoreSet resource_; 

    int readcountWp_ = 0;
    SemaphoreSet readTry_;
    int writecountWp_ = 0;

    std::atomic<int> readerPriorityWriterWaiters_{0};
};
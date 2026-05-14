#include "ReaderWriter.h"
#include <vector>

ReaderWriter::ReaderWriter(Mode mode, Logger& logger)
    : mode(mode),
    logger(logger),
    readerPool_(std::vector<int>{MAX_READER_COUNT}),
    rmutex_(std::vector<int>{1}),
    wmutex_(std::vector<int>{1}),
    resource_(std::vector<int>{1}),
    readTry_(std::vector<int>{1}){} 

ReaderWriter::SemaphoreSet::SemaphoreSet(std::vector<int> initialCounts)
    : counts_(std::move(initialCounts)) {}    

void ReaderWriter::SemaphoreSet::swait(const std::vector<int>& decrease, const std::function<void()>& onFirstBlock) {
    std::unique_lock<std::mutex> lock(mutex_);
    bool logged = false;
    while (!canSubtract(decrease)) {
        if (onFirstBlock && !logged) {
            lock.unlock();
            onFirstBlock();
            lock.lock();
            logged = true;
        }
        condition_.wait(lock);
    }

    for (size_t i = 0; i < counts_.size(); ++i) {
        counts_[i] -= decrease[i];
    }
}

void ReaderWriter::SemaphoreSet::ssignal(const std::vector<int>& increase) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (size_t i = 0; i < counts_.size(); ++i) {
        counts_[i] += increase[i];
    }
    condition_.notify_all();
}

int ReaderWriter::SemaphoreSet::countAt(size_t index) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counts_.at(index);
}

bool ReaderWriter::SemaphoreSet::canSubtract(const std::vector<int>& decrease) const {
    for (size_t i = 0; i < counts_.size(); ++i) {
        if (counts_[i] < decrease[i]) {
            return false;
        }
    }
    return true;
}

void ReaderWriter::enterRead(const Task& task) {
    if (mode == Mode::ReaderPriority) {
        enterReadReaderPriority(task);
    } else {
        enterReadWriterPriority(task);
    }
}

void ReaderWriter::leaveRead(const Task& task) {
    if (mode == Mode::ReaderPriority) {
        leaveReadReaderPriority(task);
    } else {
        leaveReadWriterPriority(task);
    }
}

void ReaderWriter::enterWrite(const Task& task) {
    if (mode == Mode::ReaderPriority) {
        enterWriteReaderPriority(task);
    } else {
        enterWriteWriterPriority(task);
    }
}

void ReaderWriter::leaveWrite(const Task& task) {
    if (mode == Mode::ReaderPriority) {
        leaveWriteReaderPriority(task);
    } else {
        leaveWriteWriterPriority(task);
    }
}

void ReaderWriter::enterReadReaderPriority(const Task& task) {
    readerPool_.swait(
        {1},
        [&]() {
            logger.event('R', "Reader-" + std::to_string(task.id) + " waits.");
        });

    const int readers = MAX_READER_COUNT - readerPool_.countAt(0);
    logger.event(
        'R',
        "Reader-" + std::to_string(task.id) + " starts reading. activeReaders=" + std::to_string(readers) + ", activeWriters=0");
}

void ReaderWriter::leaveReadReaderPriority(const Task& task) {
    readerPool_.ssignal({1});
    const int readers = MAX_READER_COUNT - readerPool_.countAt(0);
    logger.event(
        'R',
        "Reader-" + std::to_string(task.id) + " finishes reading. activeReaders=" + std::to_string(readers) + ", activeWriters=0");
}

void ReaderWriter::enterWriteReaderPriority(const Task& task) {
    readerPriorityWriterWaiters_++;
    readerPool_.swait(
        {MAX_READER_COUNT},
        [&]() {
            logger.event('W', "Writer-" + std::to_string(task.id) + " waits.");
        });
    readerPriorityWriterWaiters_--;
    logger.event(
        'W',
        "Writer-" + std::to_string(task.id) + " starts writing. activeReaders=0, activeWriters=1");
}

void ReaderWriter::leaveWriteReaderPriority(const Task& task) {
    const int waitingWriters = readerPriorityWriterWaiters_.load();
    readerPool_.ssignal({MAX_READER_COUNT});
    logger.event(
        'W',
        "Writer-" + std::to_string(task.id) + " finishes writing. activeReaders=0, activeWriters=0, waitingWriters=" + std::to_string(waitingWriters));
}

void ReaderWriter::enterReadWriterPriority(const Task& task) {
    readTry_.swait(
        {1},
        [&]() {
            logger.event('R', "Reader-" + std::to_string(task.id) + " waits.");
        });

    rmutex_.swait({1});
    readcountWp_++;
    const int readers = readcountWp_;
    const bool first = readers == 1;
    rmutex_.ssignal({1});

    if (first) {
        resource_.swait(
            {1},
            [&]() {
                logger.event('R', "Reader-" + std::to_string(task.id) + " waits.");
            });
    }

    readTry_.ssignal({1});

    logger.event(
        'R',
        "Reader-" + std::to_string(task.id) + " starts reading. activeReaders=" + std::to_string(readers) + ", activeWriters=0");
}

void ReaderWriter::leaveReadWriterPriority(const Task& task) {
    rmutex_.swait({1});
    readcountWp_--;
    const int readers = readcountWp_;
    if (readcountWp_ == 0) {
        resource_.ssignal({1});
    }
    rmutex_.ssignal({1});

    logger.event(
        'R',
        "Reader-" + std::to_string(task.id) + " finishes reading. activeReaders=" + std::to_string(readers) + ", activeWriters=0");
}


void ReaderWriter::enterWriteWriterPriority(const Task& task) {
    wmutex_.swait({1});
    writecountWp_++;
    const bool firstWriter = writecountWp_ == 1;
    if (firstWriter) {
        readTry_.swait(
            {1},
            [&]() {
                logger.event('W', "Writer-" + std::to_string(task.id) + " waits.");
            });
    }
    wmutex_.ssignal({1});

    resource_.swait(
        {1},
        [&]() {
            logger.event('W', "Writer-" + std::to_string(task.id) + " waits.");
        });

    logger.event(
        'W',
        "Writer-" + std::to_string(task.id) + " starts writing. activeReaders=0, activeWriters=1");
}


void ReaderWriter::leaveWriteWriterPriority(const Task& task) {
    resource_.ssignal({1});

    wmutex_.swait({1});
    const int waitingWriters = writecountWp_ > 0 ? writecountWp_ - 1 : 0;
    writecountWp_--;
    if (writecountWp_ == 0) {
        readTry_.ssignal({1});
    }
    wmutex_.ssignal({1});

    logger.event(
        'W',
        "Writer-" + std::to_string(task.id) + " finishes writing. activeReaders=0, activeWriters=0, waitingWriters=" + std::to_string(waitingWriters));
}
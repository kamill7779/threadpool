//
// Created by vscode on 2026/2/1.
//

#ifndef THREADPOOL_H
#define THREADPOOL_H
#include <vector>
#include <queue>
#include <memory>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>

class Task {
public:
    virtual ~Task() = default;

    virtual void run() = 0;
};

enum class PoolMode {
    MODE_FIXED,
    MODE_THREAD,
};

class Thread {
public:
    void start();
    using ThreadFunc = std::function<void()>;

    Thread(const ThreadFunc &func);
    ~Thread();
private:
    ThreadFunc func_;
};

class ThreadPool {
public:
    ThreadPool();
    ~ThreadPool();

    void setMode(PoolMode);
    void setTaskQueueThreshHold(int);
    void submitTask(std::shared_ptr<Task> sp);
    void start(int);

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
private:
    void threadFunc();
private:
    std::vector<std::unique_ptr<Thread>> threads_;
    std::size_t initThreadSize_ = 0;

    std::queue<std::shared_ptr<Task>> taskQueue_;
    std::atomic_uint taskSize_ = 0;
    int taskQueueThreshHold_ = 100;

    std::mutex taskQueueMtx_;
    std::condition_variable notFull_;
    std::condition_variable notEmpty_;

    PoolMode poolMode_ = PoolMode::MODE_FIXED;
};
#endif 
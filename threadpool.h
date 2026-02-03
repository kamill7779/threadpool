//
// Created by vscode on 2026/2/1.
//

#ifndef THREADPOOL_H
#define THREADPOOL_H
#include <queue>
#include <memory>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <unordered_map>

class Task;

class Semaphore {
public:
    Semaphore(int limit = 0) : limit_(limit){}
    ~Semaphore() = default; 

    void wait(){
        std::unique_lock<std::mutex> lock(mtx_);
        cond_.wait(lock,[&]()->bool{return limit_> 0;});
        limit_ --;
    }

    void post(){
        std::unique_lock<std::mutex> lock(mtx_);
        limit_++;
        cond_.notify_all();
    }
private:
    int limit_;
    std::mutex mtx_;
    std::condition_variable cond_;
};

class Any {
public:
    Any() = default;
    ~Any() = default;

    Any(const Any&) = delete;
    Any& operator= (const Any&) = delete;
    Any(Any&&) = default;
    Any& operator= (Any&&) = default;

    template<typename T>
    Any(T data) : base_(std::make_unique<Derive<T>>(data)){}

    template<typename T>
    T cast_(){
        Derive<T> *pd = dynamic_cast<Derive<T>*>(base_.get());
        if(pd == nullptr){
            throw "type mismatch";
        }
        return pd->data_;
    }

private:
    class Base{
    public:
        virtual ~Base() = default;
    };

    template<typename T>
    class Derive : public Base{
    public:
        Derive(T data) : data_(data){}
        T data_;
    };

private:
    std::unique_ptr<Base> base_;
};

class Result {
public:
    Result();
    ~Result() = default;
    Result(std::shared_ptr<Task> task,bool isValid);

    void setVal(Any);
    Any get();

private:
    Any any_;
    Semaphore sem_;
    std::shared_ptr<Task> task_;
    std::atomic_bool isValid_;
};

class Task {
public:
    Task();
    virtual ~Task() = default;

    virtual Any run() = 0;
    void exec();
    void setResult(Result* res);
private:
    Result* result_; // avoid circular ref - analyse its lifetime
};

enum class PoolMode {
    MODE_FIXED,
    MODE_CACHED,
};

class Thread {
public:
    void start();
    using ThreadFunc = std::function<void(int)>;
    int getId() const;

    Thread(const ThreadFunc &func);
    ~Thread();
private:
    ThreadFunc func_;
    static int generateId_;
    int threadId_;
};

class ThreadPool {
public:
    ThreadPool();
    ~ThreadPool();

    void setMode(PoolMode);
    void setTaskQueueThreshHold(int);
    Result submitTask(std::shared_ptr<Task> sp);
    void start(int);

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
private:
    void threadFunc(int);
private:
    std::unordered_map<int, std::unique_ptr<Thread>> threads_;
    std::size_t initThreadSize_ = 0;
    std::size_t threadSizeThreshHold_;
    std::atomic_int curThreadSize_ = 0;

    std::queue<std::shared_ptr<Task>> taskQueue_;
    std::atomic_uint taskSize_ = 0;
    int taskQueueThreshHold_;

    std::mutex taskQueueMtx_;
    std::condition_variable notFull_;
    std::condition_variable notEmpty_;
    std::condition_variable exitCond_;

    PoolMode poolMode_ = PoolMode::MODE_FIXED;
    bool isPoolRunning_ = false;
    std::atomic_uint idleThreadSize_;

    bool checkRunningState() const;
    void setThreadSizeThreshHold(int size);
};
#endif 

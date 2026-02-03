//
// Created by vscode on 2026/2/1.
//

#include "threadpool.h"
#include <functional>
#include <iostream>
#include <ostream>
#include <thread>

constexpr int TASK_MAX_THRESHHOLD = 4;

ThreadPool::ThreadPool()
    : initThreadSize_(0)
    ,taskSize_(0)
    ,taskQueueThreshHold_(TASK_MAX_THRESHHOLD)
    ,poolMode_(PoolMode::MODE_FIXED) {

}

ThreadPool::~ThreadPool() {

}

void ThreadPool:: setMode(PoolMode mode) {
    poolMode_ = mode;
}

void ThreadPool:: setTaskQueueThreshHold(int size) {
    taskQueueThreshHold_ = size;
}

void ThreadPool:: submitTask(std::shared_ptr<Task> sp) {
    // find a thread to run the Task / wait in Q
    std::unique_lock<std::mutex> lock(taskQueueMtx_);
    // the lock use of producer, we need to add a timeout 
    if(!notFull_.wait_for(lock,std::chrono::seconds(1),[&]() -> bool {return taskQueue_.size() < taskQueueThreshHold_;})){
        std::cerr << "Task queue is full, submission is fail.";
    }
    taskQueue_.emplace(sp);
    taskSize_ ++;
    // notify comsumer to awake and do 
    notEmpty_.notify_all();
}

void ThreadPool:: start(int initThreadSize = 4) {
    initThreadSize_ = initThreadSize;

    for (int i = 0; i < initThreadSize_; i++) {
        auto ptr = std::make_unique<Thread>(std::bind(&ThreadPool::threadFunc, this));
        threads_.emplace_back(std::move(ptr));
    }

    for (int i = 0; i < initThreadSize_; i++) {
        threads_[i]-> start();
    }
}

void ThreadPool::threadFunc() {
    // get task for task queue and allocate to threads
    for(;;){

        std::shared_ptr<Task> task;

        //considering where to release the lock ?
        {
            std::unique_lock<std::mutex> lock(taskQueueMtx_);
            // task queue consumer : wait on notEmpty
            std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"]try to get a task" << std::endl;
            notEmpty_.wait(lock, [&]()->bool{return taskQueue_.size() > 0;});
            std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"]success getting a task" << std::endl;
            task = taskQueue_.front();
            taskQueue_.pop();
            taskSize_--;

            if(taskQueue_.size()>0) notEmpty_.notify_all();

            notFull_.notify_all();
        }

        if(task != nullptr){
            task->run();
        }
    }
}

void Thread::start() {
    std::thread t(func_);
    t.detach();
}

Thread::Thread(const ThreadFunc &func) : func_(func) {}

Thread::~Thread() {

}
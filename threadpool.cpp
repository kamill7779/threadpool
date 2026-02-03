//
// Created by vscode on 2026/2/1.
//

#include "threadpool.h"
#include <functional>
#include <iostream>
#include <ostream>
#include <thread>

constexpr int TASK_MAX_THRESHHOLD = 4;

Result::Result(std::shared_ptr<Task> task,bool isValid):isValid_(isValid),task_(task){
    task_->setResult(this);
}

Any Result::get(){
    if(!isValid_){
        return "";
    }

    sem_.wait();
    return std::move(any_);
}

void Result::setVal(Any any){
    this->any_ = std::move(any);
    sem_.post();
}

Task::Task() : result_(nullptr){}

void Task::exec(){
    if(result_ != nullptr){
        result_->setVal(run());
    }
}

void Task::setResult(Result* res){
    result_ = res;
}

Thread::Thread(const ThreadFunc &func) : func_(func) {}

Thread::~Thread() {

}

void Thread::start() {
    std::thread t(func_);
    t.detach();
}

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

Result ThreadPool:: submitTask(std::shared_ptr<Task> sp) {
    // find a thread to run the Task / wait in Q
    std::unique_lock<std::mutex> lock(taskQueueMtx_);
    // the lock use of producer, we need to add a timeout 
    if(!notFull_.wait_for(lock,std::chrono::seconds(1),[&]() -> bool {return taskQueue_.size() < taskQueueThreshHold_;})){
        std::cerr << "Task queue is full, submission is fail.";
        return Result(sp,false);
    }
    taskQueue_.emplace(sp);
    taskSize_ ++;
    // notify comsumer to awake and do 
    notEmpty_.notify_all();

    // why not task->getResult()?
    return Result(sp,true);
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
            // task->run();
            task->exec();
        }
    }
}

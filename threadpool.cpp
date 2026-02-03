//
// Created by vscode on 2026/2/1.
//

#include "threadpool.h"
#include <functional>
#include <iostream>
#include <ostream>
#include <thread>

constexpr int TASK_MAX_THRESHHOLD = 1024;
constexpr int THREAD_MAX_THRESHHOLD = 10;
constexpr int THREAD_MAX_IDLE_SEC = 10;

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

int Thread::generateId_ = 0;

Thread::Thread(const ThreadFunc &func) : func_(func),threadId_(generateId_++) {}

Thread::~Thread() {

}

void Thread::start() {
    std::thread t(func_,threadId_);
    t.detach();
}

int Thread::getId() const {
    return threadId_;
}

ThreadPool::ThreadPool()
    : initThreadSize_(0)
    ,taskSize_(0)
    ,taskQueueThreshHold_(TASK_MAX_THRESHHOLD)
    ,poolMode_(PoolMode::MODE_FIXED)
    ,isPoolRunning_(false)
    ,idleThreadSize_(0)
    ,threadSizeThreshHold_(THREAD_MAX_THRESHHOLD)
    ,curThreadSize_(0) {

}

ThreadPool::~ThreadPool() {
    isPoolRunning_ = false;

    // waiting for all threads returning
    std::unique_lock<std::mutex> lock(taskQueueMtx_);
    notEmpty_.notify_all();
    exitCond_.wait(lock,[&]()->bool{return threads_.size()==0;});
}

void ThreadPool:: setMode(PoolMode mode) {
    if(checkRunningState()) return;
    poolMode_ = mode;
}

void ThreadPool:: setTaskQueueThreshHold(int size) {
    taskQueueThreshHold_ = size;
}

void ThreadPool::setThreadSizeThreshHold(int size){
    if(checkRunningState()) return;
    if(poolMode_ == PoolMode::MODE_CACHED){
        threadSizeThreshHold_ = size;
    }
}

Result ThreadPool:: submitTask(std::shared_ptr<Task> sp) {
    // find a thread to run the Task / wait in Q
    std::unique_lock<std::mutex> lock(taskQueueMtx_);
    // the lock use of producer, we need to add a timeout 
    if(!notFull_.wait_for(lock,std::chrono::seconds(1),[&]() -> bool {return taskQueue_.size() < taskQueueThreshHold_;})){
        std::cerr << "Task queue is full, submission is fail."<<std::endl;
        return Result(sp,false);
    }
    taskQueue_.emplace(sp);
    taskSize_ ++;
    // notify comsumer to awake and do 
    notEmpty_.notify_all();

    // cached mode : for small and fast tasks
    if(poolMode_ == PoolMode::MODE_CACHED && taskSize_ > idleThreadSize_ && curThreadSize_ < threadSizeThreshHold_){
        std::cout << "create new threads"<<std::endl;
        auto ptr = std::make_unique<Thread>(std::bind(&ThreadPool::threadFunc, this,std::placeholders::_1));
        int threadId = ptr->getId();
        threads_.emplace(threadId,std::move(ptr));
        threads_[threadId]->start();
        curThreadSize_++;
        idleThreadSize_++;
    }
    // why not task->getResult()?
    return Result(sp,true);
}

void ThreadPool:: start(int initThreadSize = std::thread::hardware_concurrency()) {
    isPoolRunning_ = true;
    initThreadSize_ = initThreadSize;
    curThreadSize_ = initThreadSize;

    for (int i = 0; i < initThreadSize_; i++) {
        auto ptr = std::make_unique<Thread>(std::bind(&ThreadPool::threadFunc, this,std::placeholders::_1));
        int threadId = ptr->getId();
        threads_.emplace(threadId,std::move(ptr));
    }

    for (auto &kv : threads_) {                                                                                                                                             
          kv.second->start();                                                                                                                                                 
          idleThreadSize_++;                                                                                                                                                  
    }     
}

void ThreadPool::threadFunc(int threadId) {
    auto lastTime = std::chrono::high_resolution_clock().now();
    
    // get task for task queue and allocate to threads
    while(isPoolRunning_){
        std::shared_ptr<Task> task;
        //considering where to release the lock ?
        {
            std::unique_lock<std::mutex> lock(taskQueueMtx_);
            // task queue consumer : wait on notEmpty
            std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"] try to get a task" << std::endl;
        
            while(isPoolRunning_ && taskQueue_.size()==0){
                if(poolMode_ == PoolMode::MODE_CACHED){
                    if(std::cv_status::timeout == notEmpty_.wait_for(lock,std::chrono::seconds(1))){
                        auto now = std::chrono::high_resolution_clock().now();
                        auto dur = std::chrono::duration_cast<std::chrono::seconds>(now-lastTime);
                        if(dur.count()>=THREAD_MAX_IDLE_SEC && curThreadSize_ > initThreadSize_){
                            // thread id => thread object =>delete
                            threads_.erase(threadId);
                            curThreadSize_--;
                            idleThreadSize_--;
                            std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"] idle exit" << std::endl;
                            return;
                        }
                    }
                }else notEmpty_.wait(lock);
            }

            if(!isPoolRunning_){
                    break;
            }

            std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"]success getting a task" << std::endl;
            
            idleThreadSize_--;
            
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
        lastTime = std::chrono::high_resolution_clock::now();
        idleThreadSize_++;
    }
    threads_.erase(threadId);
    std::cout << "[ThreadPool "<< std::this_thread::get_id() <<"] destroying" << std::endl;
    exitCond_.notify_all();
}

bool ThreadPool::checkRunningState() const{
    return isPoolRunning_;
}

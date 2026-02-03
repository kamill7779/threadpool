// Minimal build check for threadpool library.
#include "threadpool.h"

#include <iostream>
#include <bits/this_thread_sleep.h>
#include <thread>
#include <memory>

#include "threadpool.h"

class MyTask : public Task
{
public:
    void run(){
        std::cout<<"[MyTask " << std::this_thread::get_id() <<" doing something ...]"<< std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
};

int main() {
    ThreadPool pool;
    pool.start(4);
    
    const int TASK_SIZE_ = 10;
    for(int i=0;i<TASK_SIZE_;i++) pool.submitTask(std::make_shared<MyTask>());

    getchar();
    // std::this_thread::sleep_for(std::chrono::seconds(5));
}
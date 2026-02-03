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
    MyTask(int begin, int end):begin_(begin),end_(end){}
    Any run(){
        std::this_thread::sleep_for(std::chrono::seconds(3));
        std::cout<<"[MyTask " << std::this_thread::get_id() <<" doing something ...]"<< std::endl;
        int sum = 0;
        for(int i = begin_;i<=end_;i++) sum+=i;
        return sum;
    }
private:
    int begin_;
    int end_;
};

int main() {

    {
        ThreadPool pool;
        pool.setMode(PoolMode::MODE_CACHED);
        pool.start(4);
        
        Result res1 = pool.submitTask(std::make_shared<MyTask>(1,100000));
        Result res2 = pool.submitTask(std::make_shared<MyTask>(100000,200000));
        Result res3 = pool.submitTask(std::make_shared<MyTask>(200000,300000));
        Result res4 = pool.submitTask(std::make_shared<MyTask>(200000,300000));                                                                                                     
        Result res5 = pool.submitTask(std::make_shared<MyTask>(200000,300000));                                                                                                     
        Result res6 = pool.submitTask(std::make_shared<MyTask>(200000,300000));
        int sum1 = res1.get().cast_<int>();
        int sum2 = res2.get().cast_<int>();
        int sum3 = res3.get().cast_<int>();
        

        std::cout << (sum1+sum2+sum3) << std::endl;
    }
    getchar();
    // std::this_thread::sleep_for(std::chrono::seconds(5));
}
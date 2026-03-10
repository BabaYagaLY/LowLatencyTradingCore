#pragma once
#include<pthread.h>
#include<sched.h>

inline void pin_thread(int core_id)//pin_thread = 把线程“钉”在某个 CPU 核心上，core_id：绑定到第几个 CPU 核
{
    cpu_set_t cpuset;//表示一组 CPU 核
    CPU_ZERO(&cpuset);//把 CPU 集合清空
    CPU_SET(core_id,&cpuset);//把指定 CPU 加入集合

    pthread_setaffinity_np(pthread_self(),sizeof(cpu_set_t),&cpuset);//设置线程 CPU 亲和性
    //pthread_self()：获取当前线程
    //sizeof(cpu_set_t)：CPU集合大小
    //允许运行的 CPU 集合
}
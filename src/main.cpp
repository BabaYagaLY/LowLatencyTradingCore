#include "core/RingBuffer.hpp"
#include "network/UDPServer.hpp"
#include "engine/MatchingEngine.hpp"
#include<memory>
#include<iostream>

int main(){
    const int ENGINE_COUNT=4;

    std::vector<std::unique_ptr<RingBuffer<NetOrder,1024*1024>>> buffers;//每个撮合引擎对应的 RingBuffer
    std::vector<std::unique_ptr<MatchingEngine>> engines;//每个 engine 处理一个 buffer

    //auto ringBuffer=std::make_unique<RingBuffer<NetOrder,1024*1024>>();//创建一个 RingBuffer 实例，大小为 1024*1024
    //make_unique 是 C++14 引入的一个函数模板，用于创建一个类型为 T 的对象，并返回一个指向该对象的 std::unique_ptr<T> 智能指针。
    //这里创建了一个 RingBuffer<NetOrder,1024*1024> 类型的对象，并将其包装在 std::unique_ptr 中，以确保资源的自动管理和释放。

    //注意：这里不能将ringBuffer放在栈上

    for(int i=0;i<ENGINE_COUNT;i++)
    {
        auto buffer=std::make_unique<RingBuffer<NetOrder,1024*1024>>();
        //std::make_unique 是 C++14 引入的一个模板函数，用来在堆上创建一个对象并立即用 std::unique_ptr 管理它，
        //std::make_unique相当于int, std::unique_ptr相当于int*
        /*
        RingBuffer
        ├── buffer_[1024*1024]
        ├── head_
        └── tail_
        */
        auto engine=std::make_unique<MatchingEngine>(*buffer,i+1);//MatchingEngine 从这个 RingBuffer 读取订单

        engine->start();

        buffers.push_back(std::move(buffer));//保存buffer指针，原变量消失
        engines.push_back(std::move(engine));//保村engine指针
    }

    OrderRouter router(buffers);//决定订单进入哪个 engine

    UDPServer server(9000,router);

    server.start();

    std::cout<<"Running...\n";

    std::this_thread::sleep_for(std::chrono::seconds(60));

    server.stop();

    for(auto& e:engines)
    {
        e->stop();
    }

    return 0;
}
#include"engine/MatchingEngine.hpp"
#include"core/CPU.hpp"
#include<mutex>
#include<iostream>
#include<algorithm>

MatchingEngine::MatchingEngine(RingBuffer<NetOrder,1024*1024>& buffer,int cpu_id)
    :ringBuffer_(buffer),running_(false),cpu_id_(cpu_id)
    {latency_buffer_ = std::make_unique<uint64_t[]>(MAX_SAMPLES);}

void MatchingEngine::start(){
    running_=true;
    engine_thread_=std::thread([this](){
        pin_thread(cpu_id_);//让当前线程固定在1号cpu运行
        processLoop();
    });
    //启动一个新线程，执行 MatchingEngine::processLoop 成员函数，this 指针作为参数传递给 processLoop 函数。
    //这里的&的意思是获取 MatchingEngine::processLoop 函数的地址，不加&也可以，因为函数名本身就代表函数的地址。

    stats_thread_=std::thread(&MatchingEngine::statsLoop,this);

}

void MatchingEngine::stop(){
    running_=false;
    if(engine_thread_.joinable())//检查线程是否可加入，避免在未启动线程时调用 join 导致错误。
        engine_thread_.join(); //等待线程结束，确保资源正确释放。 
        
    if(stats_thread_.joinable())//检查线程是否可加入，避免在未启动线程时调用 join 导致错误。
        stats_thread_.join(); //等待线程结束，确保资源正确释放。 
    
}

/*
 * 处理线程：
 * 1. 从 RingBuffer 取订单
 * 2. 转换为 Order
 * 3. 交给 OrderBook
 */
void MatchingEngine::processLoop(){
    NetOrder net;//定义一个NetOrder结构体对象net,用于存储从RingBuffer中读取的订单数据。NetOrder是一个自定义的结构体，包含订单相关的信息。
    while(running_){
        if(running_&&ringBuffer_.pop(net)){//当引擎正在运行且成功从RingBuffer中读取到订单数量时，继续处理订单。
            Order order;
            order.order_id=net.order;
            order.side=net.side==0?Side::Buy:Side::Sell;//根据net.side的值（0或1）设置order.side为Side::Buy或Side::Sell。
            order.type=net.type==0?OrderType::Limit:OrderType::Market;//根据net.type的值（0或1）设置order.type为OrderType::Limit或OrderType::Market。
            order.price=net.price;
            order.quantity=net.quantity;
            order.timestamp=net.timestamp;

            orderBook_.addOrder(order);//将订单添加到订单簿中，orderBook_是一个OrderBook类的实例，负责维护订单数据结构并提供匹配功能。
            processed_count_++;//处理订单数量加1，用于性能监控和调优

            uint64_t now =
            std::chrono::duration_cast<
            std::chrono::microseconds>(
            std::chrono::high_resolution_clock::now()
            .time_since_epoch())
            .count();
            uint64_t latency=now-net.timestamp;//每笔订单的处理延迟

            size_t index=latency_index_.fetch_add(1,std::memory_order_relaxed);//多个线程获取 index 不会重复
            if(index<MAX_SAMPLES)
            {
                latency_buffer_[index]=latency;//将每一个订单的处理延迟存入
            }
        }
    }
}

void MatchingEngine::statsLoop(){
    while(running_){
        uint64_t last=processed_count_.load();//以原子方式加载processed_count_的值，获取当前已处理的订单数量。

        std::this_thread::sleep_for(std::chrono::seconds(1));//让当前线程休眠1秒钟，模拟统计周期。

        uint64_t now=processed_count_.load();//再次以原子方式加载processed_count_的值，获取当前已处理的订单数量。
        uint64_t tps=now-last;//这段时间（1s）处理的订单数量

        size_t sample_count=latency_index_.exchange(0);//取出 latency_index_，并把它重置为 0
        if(sample_count>MAX_SAMPLES)
        {
            sample_count=MAX_SAMPLES;
        }
        if(sample_count>0)
        {
            std::vector<uint64_t> temp(latency_buffer_.get(),latency_buffer_.get()+sample_count);//把 buffer 拷贝到 vector
            std::sort(temp.begin(),temp.end());
            uint64_t avg=0;
            for(auto v:temp)
            {
                avg+=v;
            }
            avg/=temp.size();

            uint64_t p50=temp[sample_count*0.50];
            uint64_t p99=temp[sample_count*0.99];
            uint64_t max=temp.back();

            std::cout << "TPS: " << tps
                      << " | Avg: " << avg << " us"
                      << " | P50: " << p50 << " us"
                      << " | P99: " << p99 << " us"
                      << " | Max: " << max << " us\n";
        }
        else
        {
            std::cout<<"Processed orders per second: "<<tps<<"orders/sec\n";
            //计算并输出每秒处理的订单数量（TPS），通过比较当前订单数量和上次统计时的订单数量来计算。;
        }
    }
}

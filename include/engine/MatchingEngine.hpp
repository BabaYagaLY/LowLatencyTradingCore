#pragma once

#include<vector>
#include<thread>
#include"core/NetOrder.hpp"
#include"core/RingBuffer.hpp"
#include"engine/OrderBook.hpp"

class MatchingEngine{
    public:
        MatchingEngine(RingBuffer<NetOrder,1024*1024>& buffer,int cpu_id);

        void start();
        void stop();

    private:
        void processLoop();//核心处理循环，从 RingBuffer 中读取订单，进行匹配，并更新订单簿。
        void statsLoop();//统计循环，定期输出匹配引擎的性能指标，如订单处理速率、订单簿深度等。

        int cpu_id_;

        static constexpr size_t MAX_SAMPLES = 2'000'000;
        std::unique_ptr<uint64_t[]> latency_buffer_;
        std::atomic<size_t> latency_index_{0};//原子变量，保证操作不会被打断


        RingBuffer<NetOrder, 1024*1024>& ringBuffer_;
        OrderBook orderBook_;

        std::thread engine_thread_;
        std::thread stats_thread_;//统计线程，定期输出匹配引擎的性能指标，如订单处理速率、订单簿深度等。

        std::atomic<bool> running_;//原子布尔变量，表示匹配引擎是否正在运行。
        std::atomic<uint64_t> processed_count_{0};//原子变量，统计已处理的订单数量，用于性能监控和调优。
};
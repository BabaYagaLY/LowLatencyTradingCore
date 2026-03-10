#pragma once
#include<boost/asio.hpp>
#include<thread>
#include<atomic>
#include"core/RingBuffer.hpp"
#include"core/NetOrder.hpp"
#include "router/OrderRouter.hpp"

class UDPServer{
    public:
        UDPServer(unsigned short port,OrderRouter& router);//构造函数，接受一个端口号和一个 router 引用作为参数。
        void start();
        void stop();

    private:
        void receiveLoop();//UDP服务器的主循环函数，负责接收数据并将其写入RingBuffer
        
        boost::asio::io_context io_;//Boost.Asio 的 I/O 上下文对象，管理异步操作的生命周期。
        boost::asio::ip::udp::socket socket_;//UDP套接字，用于接收数据。
        std::thread recv_thread_;//接收数据的线程

        //RingBuffer<NetOrder,1024*1024>& ringBuffer_;
        OrderRouter& router_;



        bool running_;//原子布尔变量，表示服务器是否正在运行。
};

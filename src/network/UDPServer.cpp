#include "network/UDPServer.hpp"
#include "core/CPU.hpp"
#include<iostream>

using boost::asio::ip::udp;//使用 boost::asio::ip::udp 命名空间中的类型和函数，简化代码中的命名。

UDPServer::UDPServer(unsigned short port,OrderRouter& router)//构造函数，接受一个 RingBuffer 引用作为参数。
    :socket_(io_,boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(),port)),
    router_(router),
    running_(false)
{}

void UDPServer::start(){
    running_=true;
    recv_thread_=std::thread([this](){
        pin_thread(5);////让当前线程固定在0号cpu运行
        receiveLoop();
    });
    //启动一个新线程，执行 UDPServer::receiveLoop 成员函数，this 指针作为参数传递给 receiveLoop 函数。
}

void UDPServer::stop(){
    running_=false;
    socket_.close();
    if(recv_thread_.joinable())//检查线程是否可加入，避免在未启动线程时调用 join 导致错误。
        recv_thread_.join(); //等待线程结束，确保资源正确释放。
}

/*
 * 核心接收循环
 *
 * 1. 从 UDP 收包
 * 2. 转成 NetOrder
 * 3. 推入 RingBuffer
 */

void UDPServer::receiveLoop(){//UDP服务器的主循环函数，负责接收数据并将其写入RingBuffer
    udp::endpoint sender;//定义一个 udp::endpoint 对象 sender，用于存储发送者的端点信息（IP地址和端口号）。
    NetOrder order;//定义一个 NetOrder 结构体对象 order，用于存储接收到的数据。NetOrder 是一个自定义的结构体，包含订单相关的信息
    while(running_){

        boost::system::error_code ec;
        size_t len=socket_.receive_from(boost::asio::buffer(&order,sizeof(order)),sender,0,ec);
        //从UDP套接字接收数据，存储在 order 结构中，并获取发送者的端点信息。接收过程中可能会发生错误，错误信息存储在 ec 中。
        //sender存储发送者的IP地址和端口号，len 存储接收到的数据长度。sizeof(data))确保接收的数据大小与 NetOrder 结构的大小匹配。

        if(!ec&&len==sizeof(order)){//成功接收数据且数据长度正确
            router_.route(order);
        }
        else if(ec){
            std::cerr<<"UDP Error: "<<ec.message()<<"\n";
        }
    }
}
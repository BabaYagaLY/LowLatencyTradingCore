#include<boost/asio.hpp>
#include<iostream>
#include<thread>
#include<atomic>
#include<chrono>
#include<random>
#include"core/NetOrder.hpp"

using boost::asio::ip::udp;

static uint64_t now_us() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::high_resolution_clock::now().time_since_epoch()
    ).count();
}

//全局计数器
std::atomic<uint64_t> sent_count{0};

/*
 * 简单的高吞吐 UDP 压测客户端
 *
 * 功能：
 * 1. 向指定 IP:PORT 持续发送订单
 * 2. 支持多线程
 * 3. 统计发送速率（TPS）
 */

 //发送线程函数
 void sender_thread(const std::string& host,unsigned short port){
    boost::asio::io_context io;
    udp::socket socket(io);
    socket.open(udp::v4());
    static std::atomic<uint64_t> order_id{0};

    udp::endpoint endpoint(boost::asio::ip::make_address(host),port);//目标地址,
    //使用 boost::asio::ip::make_address 将字符串形式的 IP 地址转换为 boost::asio::ip::address 对象，
    //并与端口号一起构造一个 udp::endpoint 对象。

    //每个线程独立数据数引擎（避免锁）
    thread_local std::mt19937_64 rng(std::random_device{}());//线程局部随机数生成器，使用 std::random_device 进行随机种子初始化。
    //这里的 thread_local 关键字确保每个线程都有自己的独立 rng 实例，避免了多线程环境下的竞争条件，提高了性能。

    //随机分布
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int> type_dist(0, 9);
    std::uniform_real_distribution<double> price_dist(95.0, 105.0);
    std::uniform_int_distribution<int> qty_dist(1, 1000);

    while(true){
        NetOrder order;
        order.order = order_id.fetch_add(1);;
        order.side=side_dist(rng);
        order.type=(type_dist(rng)<8)?0:1;//80% Limit, 20% Market
        order.price=price_dist(rng);
        order.quantity=qty_dist(rng);

        order.timestamp=now_us();

        socket.send_to(boost::asio::buffer(&order,sizeof(order)),endpoint);
        sent_count++;
    }
 }

 int main(){
    std::string host="127.0.0.1";
    unsigned short port=9000;

    int thread_count=std::thread::hardware_concurrency();//获取系统支持的并发线程数，作为发送线程的数量。
    std::vector<std::thread> threads;//创建一个 std::vector 来存储发送线程的 std::thread 对象。
    for(int i=0;i<thread_count;i++){
        std::thread(sender_thread,host,port).detach();
        //创建并启动发送线程，调用 sender_thread 函数，并传递 host 和 port 作为参数。使用 detach() 将线程分离，使其在后台运行。
    }

    //每秒打印发送速率
    while(true){
        uint64_t last=sent_count.load();
        std::this_thread::sleep_for(std::chrono::seconds(1));//主线程每秒钟休眠一次，等待发送线程发送数据。
        uint64_t now=sent_count.load();//每秒钟获取当前发送的订单数量，并计算发送速率（TPS）。
        std::cout<<"TPS: "<<(now-last)<<"orders/sec\n";
    }
    return 0;
 }

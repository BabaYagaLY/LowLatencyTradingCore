#pragma once
#include<atomic>
#include<cstddef>
#include<array>
#include<type_traits>

template<typename T, size_t Capacity>//模板类 RingBuffer，接受一个类型 T 和一个大小 Capacity 作为模板参数。
class RingBuffer{
    //位运算增量计算，避免使用模运算符，提高性能。
    static_assert((Capacity & (Capacity-1))==0, "Capacity must be a power of 2");//编译时检查 Capacity 是否为 2 的幂次方，如果不是则产生编译错误。

public:
    RingBuffer():head_(0),tail_(0){}//构造函数，初始化 head_ 和 tail_ 为 0。

    //push-生产者调用，将数据写入环形缓冲区
    bool push(const T& item){
        size_t head=head_.load(std::memory_order_relaxed);//以 relaxed 内存顺序加载 head_ 的值，在relase操作之前允许编译器和 CPU 进行优化。

        size_t next=increment(head);//计算下一个head位置
        
        if(next==tail_.load(std::memory_order_acquire))//如果下一个 head 位置等于 tail 位置，说明缓冲区已满，无法写入新数据。
        {//确保
            return false;
        }
        buffer_[head]=item;//将 item 写入当前 head 位置的缓冲区。

        head_.store(next,std::memory_order_release);//以 release 内存顺序存储 next 到 head_，确保之前的写入操作对其他线程可见。
        //step1:确保store 之前的所有写不能被重排到它之后。释放出去：要写的快写，都写完了我再执行
        return true;
    }

    //pop-消费者调用，从环形缓冲区读取数据
    bool pop(T& item){
        size_t tail=tail_.load(std::memory_order_relaxed);
        if(tail==head_.load(std::memory_order_acquire))//如果 tail 位置等于 head 位置，说明缓冲区为空，无法读取数据。
        //step2:确保load 之后的所有读写不能被提前到它之前。拿回来：所有操作在我执行完后再进行
        {
            return false;
        }
        item=buffer_[tail];

        size_t next=increment(tail);//计算下一个tail位置

        tail_.store(next,std::memory_order_release);//以 release 内存顺序存储 next 到 tail_，确保之前的读取操作对其他线程可见。
        return true;
    }

    bool empty() const{
        return head_.load(std::memory_order_acquire)==tail_.load(std::memory_order_acquire);
        //检查 head_ 和 tail_ 是否相等，如果相等则缓冲区为空。
    }

private:
    //使用&运算代替%提高性能
    static constexpr size_t increment(size_t index){
        return (index+1)&(Capacity-1);
    }  
private:
    // alignas(64)确保 buffer_、head_ 和 tail_ 分别对齐到 64 字节边界，以优化缓存性能，减少伪共享。
    alignas(64) std::array<T,Capacity> buffer_;//使用 std::array 作为底层存储，大小为 Capacity，并且对齐到 64 字节以优化缓存性能。
    alignas(64) std::atomic<size_t> head_;//原子变量 head_，表示生产者写入数据的位置。
    alignas(64) std::atomic<size_t> tail_;//原子变量 tail_，表示消费者读取数据的位置。 
};
#pragma once

#include<map>
#include<list>
#include"core/Order.hpp"
#include<unordered_map>

/*
 * OrderBook
 *
 * 实现：
 * - Price-Time Priority//价格优先，时间优先
 * - O(1) Cancel  list支持O(1)删除中间元素
 * - O(1) Modify
 */

  class OrderBook{//订单簿类，维护买盘和卖盘的订单数据结构，并提供添加订单和匹配订单的功能。
    public:
        void addOrder(Order& order);
        void match(Order& incoming);//匹配函数，接受一个订单作为参数，根据订单的类型和价格进行匹配，并更新订单簿。
        void cancelOrder(uint64_t order_id);//取消订单函数，接受一个订单 ID 作为参数，从订单簿中删除对应的订单。

    private:
        using OrderList=std::list<Order>;//using是为了定义一个类型别名 OrderList，表示一个订单列表，使用 std::list 来存储订单，以支持 O(1) 的插入和删除操作。
        
        //买盘：价格从大到小
        std::map<double,OrderList,std::greater<double>> bids_;//使用 std::greater<double> 作为比较器，使得 map 按照价格从大到小排序。

        //卖盘：价格从小到大
        std::map<double,OrderList> asks_;//默认情况下，std::map 使用 std::less<double> 作为比较器，使得 map 按照价格从小到大排序。

        /*
        asks_:
        100.5 -> [ order1, order2 ]
        101.0 -> [ order3 ]
        102.0 -> [ order4, order5 ]
        */

        std::unordered_map<uint64_t,std::pair<double,OrderList::iterator>> order_lookup_;
        //std::pair<double,OrderList::iterator>：这个 pair 包含订单的价格（double）和在对应价格列表中的迭代器（OrderList::iterator）。
        //通过这个映射，可以快速找到订单在订单簿中的位置，从而实现 O(1) 的取消和修改操作。
        //订单 ID 到订单位置的映射，使用 std::unordered_map 来实现 O(1) 的查找。
        //每个订单 ID 映射到一个 pair，包含订单的价格和在对应价格列表中的迭代器，以便快速访问和修改订单。


  };

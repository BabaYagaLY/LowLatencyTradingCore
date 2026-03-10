#pragma once
#include<cstdint>

enum class Side{//订单的买卖方向，使用枚举类型 Side 表示，可以是 Buy（买）或 Sell（卖）。
    Buy,
    Sell
};

enum class OrderType{//订单的类型，使用枚举类型 OrderType 表示，可以是 Limit（限价单）或 Market（市价单）。
    Limit,
    Market
};

struct Order{
    uint64_t order_id;
    Side side;//订单的买卖方向，使用枚举类型 Side 表示，可以是 Buy（买）或 Sell（卖）。
    OrderType type;//订单的类型，使用枚举类型 OrderType 表示，可以是 Limit（限价单）或 Market（市价单）。
    double price;//订单的价格，对于市价单可以忽略该字段。
    uint64_t quantity;//订单的数量
    uint64_t timestamp;//订单的时间戳，单位为微秒，用于计算订单的处理延迟。
};
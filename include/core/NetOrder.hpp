#pragma once
#include<cstdint>

/*
 * 这是网络层传输的结构
 * 注意：必须是 POD 类型（Plain Old Data）
 * 不要有 string、vector 等动态内存
*/
#pragma pack(push,1) //确保结构体按1字节对齐，避免内存填充导致数据不连续。

struct NetOrder{
    uint64_t order;
    uint8_t side;//0:Buy,1:Sell
    uint8_t type;//0：Limit,1:Market
    double price;
    uint64_t quantity;
    uint64_t timestamp;//发送时间
};
#pragma pack(pop) //恢复默认的结构体对齐方式。

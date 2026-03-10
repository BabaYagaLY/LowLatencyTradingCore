#include"engine/OrderBook.hpp"
#include<iostream>

void OrderBook::addOrder(Order& order){

    //先撮合
    match(order);

    if(order.side==Side::Buy){
        auto& level=bids_[order.price];//获取买盘中对应价格级别的订单列表，如果不存在则创建一个新的列表。
        level.push_back(order);//将订单添加到该价格级别的订单列表中。

        //在订单查找表中记录订单 ID 和其位置（价格和迭代器）
        auto it=std::prev(level.end());//获取刚添加的订单的迭代器,std::prev(level.end()) 返回指向列表最后一个元素的迭代器，即刚添加的订单。

        //order_lookup_记录订单 ID 和其位置（价格和迭代器）
        order_lookup_[order.order_id]={order.price,it};
        
    }
    else{
        auto& level=asks_[order.price];//获取卖盘中对应价格级别的订单列表，如果不存在则创建一个新的列表。
        level.push_back(order);//将订单添加到该价格级别的订单列表中。
        
        auto it=std::prev(level.end());////获取刚添加的订单的迭代器,std::prev(level.end()) 返回指向列表最后一个元素的迭代器，即刚添加的订单。
        //在订单查找表中记录订单 ID 和其位置（价格和迭代器）
        order_lookup_[order.order_id]={order.price,it};
    }
}

void OrderBook::cancelOrder(uint64_t order_id){//取消订单函数，接受一个订单 ID 作为参数，从订单簿中删除对应的订单。

    //查找订单位置
    auto it=order_lookup_.find(order_id);

    if(it==order_lookup_.end()){
        std::cout<<"Order ID "<<order_id<<" not found for cancellation.\n";
        return;//订单 ID 不存在，无法取消
    }
    double price=it->second.first;//订单价格
    auto order_it=it->second.second;//订单在价格级别列表中的迭代器

    //判断是买盘还卖盘
    if(bids_.count(price)){
        bids_[price].erase(order_it);//从买盘中删除订单
        if(bids_[price].empty()){
            bids_.erase(price);//如果价格级别列表为空，从买盘中删除该价格级别
        }
    }
    else if(asks_.count(price)){
        asks_[price].erase(order_it);//从卖盘中删除订单
        if(asks_[price].empty()){
            asks_.erase(price);//如果价格级别列表为空，从卖盘中删除该价格级别
        }
    }
}

void OrderBook::match(Order& incoming){
    if(incoming.side==Side::Buy){//只有买单才会去吃卖盘（asks_）。
        while(incoming.quantity>0&&!asks_.empty()){//当买单数量大于0且卖盘不为空时，继续匹配。
            auto best_ask=asks_.begin();

            if(incoming.type==OrderType::Limit&&incoming.price<best_ask->first){
                break;//限价单价格不满足，停止匹配
            }

            auto& level=best_ask->second;//取出该价格级别的订单队列
            auto it=level.begin();

            uint64_t traded=std::min(incoming.quantity,it->quantity);//计算成交数量，取买单剩余数量和卖单数量的较小值
            
            incoming.quantity-=traded;
            it->quantity-=traded;

            //如果订单完全成交
            if(it->quantity==0){
                order_lookup_.erase(it->order_id);//从订单查找表中删除订单
                level.erase(it);//从价格级别列表中删除订单
            }
            
            if(level.empty()){
                asks_.erase(best_ask);//如果价格级别列表为空，从卖盘中删除该价格级别
            }
        }
    }
    else{//卖单匹配买盘（bids_)
         while(incoming.quantity>0&&!bids_.empty()){//当卖单数量大于0且买盘不为空时，继续匹配。
            auto best_bid=bids_.begin();

            if(incoming.type==OrderType::Limit&&incoming.price>best_bid->first){
                break;//限价单价格不满足，停止匹配
            }

            auto& level=best_bid->second;//取出该价格级别的订单队列
            auto it=level.begin();

            uint64_t traded=std::min(incoming.quantity,it->quantity);//计算成交数量，取买单剩余数量和卖单数量的较小值
            
            incoming.quantity-=traded;
            it->quantity-=traded;

            //如果订单完全成交
            if(it->quantity==0){
                order_lookup_.erase(it->order_id);//从订单查找表中删除订单,从 “订单ID → 位置” 表中删除。
                level.erase(it);//从价格级别列表中删除订单
            }
            
            if(level.empty()){
                bids_.erase(best_bid);//如果价格级别列表为空，从买盘中删除该价格级别
            }
        }
    }
}


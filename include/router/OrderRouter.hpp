#pragma once

#include <vector>
#include <memory>
#include "core/NetOrder.hpp"
#include "engine/MatchingEngine.hpp"

class OrderRouter
{
public:

    OrderRouter(std::vector<std::unique_ptr<RingBuffer<NetOrder,1024*1024>>>& buffers)
        : buffers_(buffers) {}

    void route(const NetOrder& order);

private:

    std::vector<std::unique_ptr<RingBuffer<NetOrder,1024*1024>>>& buffers_;
};
#include "router/OrderRouter.hpp"

void OrderRouter::route(const NetOrder& order)
{
    //简单hash
    size_t engine = order.order % buffers_.size();

    while(!buffers_[engine]->push(order))
    {
        // busy spin
    }
}
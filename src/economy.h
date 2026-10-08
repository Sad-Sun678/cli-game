#pragma once

#ifndef ECONOMY_H
#define ECONOMY_H
struct WeedPriceData{
    float street_price = 23.0f;
    float grams_sold_during_moving_period = 0.0f;
};
struct Economy{
    WeedPriceData weed_price_data;
};



#endif // ECONOMY_H
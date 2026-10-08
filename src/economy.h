#pragma once

#ifndef ECONOMY_H
#define ECONOMY_H
#include <variant>
#include <player.h>


struct WeedPriceData{
    float street_price = 23.0f;
    float grams_sold_during_moving_period = 0.0f;
    float oversupply_price_discount = 0.0f;
};
struct Economy{
    std::variant<WeedPriceData> drug_price_data;
};

float calculate_single_flower_value(Flower &flower, WeedPriceData &weed_price_data){
    float total_value = 0.0f;
    float discount_factor = 0.0f;
    if(flower.flower_type == FlowerType::bud){
        total_value = flower.size * weed_price_data.street_price;  
        discount_factor = weed_price_data.oversupply_price_discount * total_value;
        return total_value -= discount_factor;
    } 
    return total_value; 
}


#endif // ECONOMY_H
#pragma once

#ifndef ECONOMY_H
#define ECONOMY_H
#include <variant>
#include <player.h>


struct WeedPriceData{
    float street_price = 23.0f;
    float grams_sold_during_moving_period = 0.0f;
    float oversupply_price_discount = 0.0f;
    // Placeholder tuning: the discount grows 1% for every 1% of saturation_grams sold, up to the cap.
    float saturation_grams = 200.0f;
    float max_oversupply_discount = 0.5f;
};
struct Economy{
    WeedPriceData weed_price_data;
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


float calculate_oversupply_discount(float grams_sold, const WeedPriceData &price_data){
    float discount = grams_sold / price_data.saturation_grams;
    if(discount > price_data.max_oversupply_discount){
        discount = price_data.max_oversupply_discount;
    }
    return discount;
}

// harvest_index / flower_index are the selected inventory row's, amount is in grams.
void sell_weed(Player &player, size_t harvest_index, size_t flower_index, float amount, WeedPriceData &price_data){
    //THIS WILL NEVER BE CALLED WITHOUT CHECKING IF SELLING MORE THAN THEY HAVE
    Flower &flower = player.harvest_vector[harvest_index].flowers[flower_index];
    if(flower.flower_type != FlowerType::bud){
        return; // same rule as calculate_single_flower_value: only buds are worth anything
    }
    if(flower.quantity == 0){
        return; // nothing to sell, and the size math below would divide by zero
    }

    // So one big sale takes the same penalty as the same grams sold in small pieces, the sale
    // is split where the discount hits its cap. Below the cap the discount climbs steadily, so
    // that part is priced at the average of its start and end discount. The rest pays the cap.
    float grams_sold_before_sale = price_data.grams_sold_during_moving_period;
    float grams_sold_after_sale = grams_sold_before_sale + amount;
    float grams_where_cap_starts = price_data.max_oversupply_discount * price_data.saturation_grams;

    float grams_below_cap = grams_where_cap_starts - grams_sold_before_sale;
    if(grams_below_cap < 0.0f){
        grams_below_cap = 0.0f;
    }
    if(grams_below_cap > amount){
        grams_below_cap = amount;
    }
    float grams_at_cap = amount - grams_below_cap;

    float discount_before_sale = calculate_oversupply_discount(grams_sold_before_sale, price_data);
    float discount_at_end_of_climb = calculate_oversupply_discount(grams_sold_before_sale + grams_below_cap, price_data);
    float climbing_discount = (discount_before_sale + discount_at_end_of_climb) / 2.0f;

    float money_below_cap = grams_below_cap * price_data.street_price * (1.0f - climbing_discount);
    float money_at_cap = grams_at_cap * price_data.street_price * (1.0f - price_data.max_oversupply_discount);
    player.money += money_below_cap + money_at_cap;

    float discount_after_sale = calculate_oversupply_discount(grams_sold_after_sale, price_data);

    // The flower stands for `quantity` flowers of average `size`, so the grams come off
    // the average size and the count stays the same.
    float grams_left = flower.size * static_cast<float>(flower.quantity) - amount;
    flower.size = grams_left / static_cast<float>(flower.quantity);

    price_data.grams_sold_during_moving_period = grams_sold_after_sale;
    price_data.oversupply_price_discount = discount_after_sale;

    // Float subtraction can leave a sliver like 0.0000001g behind, so anything under this counts as sold out.
    const float sold_out_grams = 0.001f;
    if(grams_left < sold_out_grams){
        std::vector<Flower> &flowers = player.harvest_vector[harvest_index].flowers;
        // `flower` points into this vector, so it can't be used after the erase.
        flowers.erase(flowers.begin() + static_cast<long>(flower_index));
    }
    update_player_weed_amount_counter(player);
}

#endif // ECONOMY_H
#pragma once
#include <ui_types.h>
#include <player.h>
#include <economy.h>
#include <unordered_map>
#include <vector>

enum class SellLabel{
    add,
    subtract,
    sell,
    none
};

struct SellCounter {
    ncplane *panel;
    std::string label;
    float amount;
    Rect rect;
    uint64_t background_color;
};

struct SellOption{
    UiInteractable button;
    Rect rect;
    ncplane *panel;
    SellLabel label;
    uint64_t background_color;
};

struct ForSale {};

struct SellClusterLayout{
    CellPosition starting_pos = {10,20};
    Size operator_button_size = {3,5};
    Size counter_display_size = {3,15}; 
    int button_gap = 1;
};

struct SellCluster {
    SellCounter counter;
    SellClusterLayout layout; 
    std::unordered_map<SellLabel, SellOption> button_cluster;
};

struct ShopCluster{
    ForSale for_sale;
    SellCluster sell_options;
};

struct ShopScreen{
    GameScreens key = GameScreens::shop;
    ShopCluster shop_cluster;
};



std::string convert_sell_label_to_string(const SellLabel& label){
    switch(label){
        case(SellLabel::add):{
            return "+";
        }
        case(SellLabel::subtract):{
            return "-";
        }
        case(SellLabel::sell):{
            return "Sell";
        }
        case(SellLabel::none):{
            // this branch is literally just for the compiler.....
            return "nothing...";
        }
    }
    return "none";
}

void add_to_counter(SellCounter &counter){
    counter.amount += 1.0f;
}
void subtract_from_counter(SellCounter &counter){
    if(counter.amount > 0){
        counter.amount -= 1.0f;
    }
}
// void sell_weed(Player &player, SellCounter &counter, Economy &economy){
//     if(counter.amount - player.weed_amount >= 0){
        
//     }
// }

std::function<void()> decide_sell_option_action(SellOption &sell_option, SellCounter &counter, Player &player, Economy &economy){
    switch(sell_option.label){
        case(SellLabel::add):{
            // add x to on screen sell counter w/o adding more than the player has;
            return [&counter](){add_to_counter(counter);};
        }
        case(SellLabel::subtract):{
            // sub x to on screen sell counter w/o going negative;
            return [&counter](){subtract_from_counter(counter);};
        }
        case(SellLabel::sell):{
            // sell amount shown in sell counter and reset counter; 
            return [&counter, &player, &economy](){};
        }
        case(SellLabel::none):{
            return[](){};
        }
    }
    return[](){};
};
Rect make_add_rect(const SellClusterLayout &cluster_layout){
    Rect rect; 
    int rightmost_slot = cluster_layout.starting_pos.x + cluster_layout.operator_button_size.cols + cluster_layout.counter_display_size.cols ;
    rect.position.x = rightmost_slot;
    rect.position.y = cluster_layout.starting_pos.y;
    rect.size = cluster_layout.operator_button_size;
    return rect;
};
Rect make_subtract_rect(const SellClusterLayout &cluster_layout){
    Rect rect; 
    rect.position = cluster_layout.starting_pos;
    rect.size = cluster_layout.operator_button_size;
    return rect;
};
Rect make_sell_button_rect(const SellClusterLayout &cluster_layout){
    Rect rect;
    rect.position.x = cluster_layout.starting_pos.x;
    rect.position.y = cluster_layout.starting_pos.y + cluster_layout.button_gap + cluster_layout.operator_button_size.rows;
    rect.size.cols = cluster_layout.operator_button_size.cols * 2 + cluster_layout.counter_display_size.cols;
    rect.size.rows = 3;
    return rect;  
}
Rect make_display_counter_rect(const SellClusterLayout &cluster_layout){
    Rect rect;
    rect.position.x = cluster_layout.starting_pos.x + cluster_layout.operator_button_size.cols;
    rect.position.y = cluster_layout.starting_pos.y;
    rect.size = cluster_layout.counter_display_size;
    return rect;
}
Rect build_sell_option_rect(SellOption &sell_option, const SellClusterLayout &cluster_layout){
    Rect rect; 
    switch(sell_option.label){
        case(SellLabel::add):{
            //make rect 
            rect = make_add_rect(cluster_layout);
            break;
        }
        case(SellLabel::subtract):{
            rect = make_subtract_rect(cluster_layout);
            break;
        }
        case(SellLabel::sell):{
            rect = make_sell_button_rect(cluster_layout);
            break;
        }
        case(SellLabel::none):{
            rect = {};
            break;
        }
    }
    return rect;
}
void init_sell_option_interactable(SellOption &sell_option){
    // SellOption needs all other data initalized before this is called !~ 
    UiInteractable &ui_interactable = sell_option.button;
    ui_interactable.hitbox = {{0, 0}, sell_option.rect.size}; // the button fills its whole plane
    ui_interactable.label = convert_sell_label_to_string(sell_option.label);
    // Could add a check to only enable the button on player having anything to sell or not 
    ui_interactable.enabled = true;
};

void init_sell_option(SellOption &sell_option, const SellLabel &label, const SellClusterLayout &cluster_layout){
    //fills the empty sell_option in the parameter
    sell_option.label = label;
    sell_option.rect = build_sell_option_rect(sell_option, cluster_layout);
    sell_option.background_color = NCCHANNELS_INITIALIZER(255,255,255, 255,255,0);
    init_sell_option_interactable(sell_option);
}

SellCounter build_sell_counter(const SellClusterLayout &cluster_layout){
    SellCounter counter;
    counter.rect = make_display_counter_rect(cluster_layout);
    counter.amount = 0.0f;
    counter.label = float_to_string(counter.amount);
    counter.background_color = NCCHANNELS_INITIALIZER(255,255,255,0,0,0);
    // counter.panel = ncplane_create(screen, &options);
    return counter;
    
}
void init_operator_buttons(SellOption &sell_option, const SellLabel &label, const SellClusterLayout &cluster_layout, ncplane* screen){
    init_sell_option(sell_option, label, cluster_layout);
    std::string sell_label = convert_sell_label_to_string(label);
    Rect &label_rect = sell_option.rect;
    struct ncplane_options label_options = init_ncplane_options(label_rect.position.y, label_rect.position.x,
                                                                label_rect.size.rows, label_rect.size.cols,
                                                                sell_label.c_str());
    sell_option.panel = ncplane_create(screen, &label_options);
}
void init_sell_counter(SellCounter &sell_counter, const SellClusterLayout &cluster_layout, ncplane *screen){
    SellCounter counter = build_sell_counter(cluster_layout);
    Rect &rect = counter.rect;
    struct ncplane_options options = init_ncplane_options(rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, "Sell Counter");
    counter.panel = ncplane_create(screen, &options);
    sell_counter = counter;
}

SellCluster build_sell_cluster(ncplane *screen){
    SellCluster cluster;

    for(int i = static_cast<int>(SellLabel::add); i < static_cast<int>(SellLabel::none); i++){
        SellOption &sell_option = cluster.button_cluster[static_cast<SellLabel>(i)]; //init in map
        SellLabel const &label = static_cast<SellLabel>(i);// get label type
        init_operator_buttons(sell_option, label, cluster.layout, screen);
    }
    
    init_sell_counter(cluster.counter, cluster.layout, screen);
    return cluster;
}

ShopCluster build_shop_cluster(ncplane *screen){
    ShopCluster cluster; 
    cluster.sell_options = build_sell_cluster(screen);
    cluster.for_sale = {};
    return cluster;
}

void init_shop_screen(ShopScreen &shop_screen, ncplane *screen){
    shop_screen.key = GameScreens::shop;
    shop_screen.shop_cluster = build_shop_cluster(screen);
}


#pragma once
#include <debug.h>
#include <ui_types.h>
#include <economy.h>
#include <inventory_display.h>
#include <sell_cluster.h>
#include <buy_cluster.h>
#include <vector>

struct ShopCluster{
	BuyCluster buy_options;
	SellCluster sell_options;
	InventoryDisplay inventory_display;
};

struct ShopScreen{
	ncplane *root; // full-terminal parent of every shop plane; moved off-screen to hide the screen
	GameScreens key = GameScreens::shop;
	ShopCluster shop_cluster;
	std::vector<Shop> shops;
	size_t active_shop_index = 0;
};

ShopCluster build_shop_cluster( ncplane *screen ) {

	ShopCluster cluster; 
	cluster.sell_options = build_sell_cluster( screen );
	return cluster;

}

void init_shop_screen( ShopScreen &shop_screen, ncplane *screen ) {

	shop_screen.key = GameScreens::shop;
	shop_screen.shop_cluster = build_shop_cluster( screen );

	Shop shop; 
	Seed seed; 
	seed.name = "Shop Seed";
	seed.value = 50.0f;
	for ( int i = 0; i < 10; i++) {
		shop.inventory.items.push_back( seed );
	}

	shop_screen.shops.push_back(shop); 
	shop_screen.shop_cluster.buy_options = construct_buy_cluster( shop_screen.shops.at( shop_screen.active_shop_index ) ,screen );

	for ( size_t i = 0; i < shop_screen.shop_cluster.buy_options.for_sale_buttons.listings.size(); i++ ) {

		ShopListing &listing = shop_screen.shop_cluster.buy_options.for_sale_buttons.listings.at( i );

		for ( size_t k = 0; k < listing.operator_buttons.size(); k++ ) {

			switch( listing.operator_buttons.at(k).slot ) {

				case( shop_button_minus ) : {
					listing.operator_buttons.at(k).button.on_click = [ &listing ](){ if (listing.amount_label != 0 ) { listing.amount_label -= 1; listing.needs_refresh = true; } };
					break;
				}
				case( shop_button_plus ) : {
					listing.operator_buttons.at(k).button.on_click = [ &listing ](){ listing.amount_label += 1 ;  listing.needs_refresh = true; };
					break;
				}
				case( shop_button_amount_counter ) : {
					break;
				}
				case( shop_button_name_bar ) : {
					break;
				}
				case( shop_button_listing_price_display ) : {
					break;
				}
				case( shop_button_listing_purchase ) : { listing.operator_buttons.at(k).button.on_click = [ &listing, &shop_screen ](){ listing.purchase_clicked = true; listing.needs_refresh = true; };
					break;
				}
				case( shop_button_total_slot_count ) : {
					break;
				}

			}

		} 

	}

}

void draw_action_buttons( ShopCluster &cluster ) {

	for ( auto i = cluster.sell_options.button_cluster.begin(); i != cluster.sell_options.button_cluster.end(); i++ ) {

		SellOption &sell_option = i -> second;
		std::string label = convert_sell_label_to_string( sell_option.label );
		// calculate_centered_x works for rows too: the text is 1 row tall
		int label_y = calculate_centered_x( sell_option.rect.size.rows, 1 );
		int label_x = calculate_centered_x( sell_option.rect.size.cols, static_cast<int>( label.length() ) );

		ncplane_putstr_yx( sell_option.panel, label_y, label_x, label.c_str() );
		ncplane_set_base( sell_option.panel, " ", 0, sell_option.background_color );

	}

}

void draw_sell_amount_increment_buttons( ShopCluster &cluster ) {

	for ( auto i  = cluster.sell_options.increment_cluster.amount_buttons.begin(); i < cluster.sell_options.increment_cluster.amount_buttons.end(); i++ ) {

		bool is_selected = i->amount == cluster.sell_options.increment_cluster.amount_selected;
		uint64_t button_color = is_selected ? i->selected_color : i->background_color;
		ncplane_set_base( i->panel, " ", 0, button_color );
		int label_y = calculate_centered_x( i ->rect.size.rows, 1 );
		int label_x = calculate_centered_x( i ->rect.size.cols, static_cast<int>( float_to_string( i->amount ).length() ) );
		ncplane_putstr_yx( i->panel, label_y, label_x, float_to_string( i->amount ).c_str() );

	}

}

void draw_sell_counter( ShopCluster &cluster ) {

	ncplane_set_base( cluster.sell_options.counter.panel, " ", 0, cluster.sell_options.counter.background_color );
	int count_y = calculate_centered_x( cluster.sell_options.counter.rect.size.rows, 1 );
	int count_x = calculate_centered_x( cluster.sell_options.counter.rect.size.cols, static_cast<int>( float_to_string( cluster.sell_options.counter.amount ).length() ) );
	ncplane_putstr_yx( cluster.sell_options.counter.panel, count_y, count_x, float_to_string( cluster.sell_options.counter.amount ).c_str() );

}

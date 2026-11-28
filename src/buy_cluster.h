#pragma once
#include <ui_types.h>
#include <plants.h>
#include <economy.h>
#include <increment_options.h>
#include <vector>
#include <variant>
#include <string>
#include <algorithm>


//TODO START CONSTRUCTION ON FOR SALE SIDE OF SHOP SCREEN - {*4}

struct BuyClusterLayout{
	CellPosition starting_pos = {5, 100}; // entire cluster starting point
	Size stepper_button_size = {3,5};
	Size counter_display_size = {3, 10};
	Size checkout_button_size = {6, 15};
	int stepper_color_offset = 75;
	int price_display_cols = 12;
	int price_display_text_center_y_offset = 2;
	int price_display_header_center_y_offset = 2;
	int button_padding = 1; 
	int row_cap = 4; // number of items a row has + 1 
	int name_bar_rows = 1; // the grey item-name bar that sits above each listing's buttons
};

// Left-to-right layout of a pot button. Each value is an index into PotButton's
// component_rects / component_plane_ptrs. Unscoped so it converts to size_t for .at().
enum ShopButtonSlot : size_t {
	shop_button_minus = 0,
	shop_button_amount_counter = 1,
	shop_button_plus = 2,
	shop_button_total_slot_count = 3
};

struct OperatorButton{
	UiInteractable button;
	ShopButtonSlot slot = shop_button_minus;
};

struct ListingPriceDisplay{
	float total_price = 0.0f;
	Rect rect = {};
	ncplane *plane = nullptr;
};

struct ShopListing{
	std::variant<Seed, Pot> item;
	std::vector<Rect> component_rects;
	std::vector<OperatorButton> operator_buttons;
	std::vector<ncplane*> component_plane_ptrs;
	ListingPriceDisplay price_display;
	Rect name_bar_rect = {};
	ncplane *name_bar_plane = nullptr;
	int amount_label = 0;
	bool needs_refresh = false;
};

std::string get_shop_item_name( const std::variant<Seed, Pot> &item ) {

	if ( std::holds_alternative<Pot>( item ) ) {
		return std::get<Pot>( item ).name;
	}

	return std::get<Seed>( item ).name;

}

// Top row of a listing. Each listing is a name bar, then its buttons, then padding.
int calculate_listing_top_y( const BuyClusterLayout &layout, int row_count ) {

	int listing_height = layout.name_bar_rows + layout.stepper_button_size.rows + layout.button_padding;
	return layout.starting_pos.y + ( listing_height * row_count );

}

Rect build_name_bar_rect( const BuyClusterLayout &layout, int row_count ) {

	Rect name_bar_rect;
	name_bar_rect.position = { .y = calculate_listing_top_y( layout, row_count ), .x = layout.starting_pos.x };
	// as wide as the -, counter and + buttons put together
	name_bar_rect.size = { .rows = layout.name_bar_rows, .cols = layout.stepper_button_size.cols * 2 + layout.counter_display_size.cols };
	return name_bar_rect;

}

struct ForSaleButtons{
	std::vector<ShopListing> listings = {};
	//need to track some kind of index so I know what the player is 
};

struct BuyCluster{
	ForSaleButtons for_sale_buttons;
	bool needs_refresh = false;
	BuyClusterLayout layout;
};

/* Rect vector goes in empty and manually assigns the plus, minus and counter rects */
void init_listing_rects( BuyClusterLayout &layout, int row_count, std::vector<Rect> &rects) {

	rects.resize( shop_button_total_slot_count );

	int row_y = calculate_listing_top_y( layout, row_count ) + layout.name_bar_rows;

	Rect &minus_rect = rects.at( shop_button_minus );
	minus_rect.position = { .y = row_y, .x = layout.starting_pos.x };
	minus_rect.size = layout.stepper_button_size;

	Rect &counter_rect = rects.at( shop_button_amount_counter );
	counter_rect.position = { .y = row_y, .x = layout.starting_pos.x + layout.stepper_button_size.cols };
	counter_rect.size = layout.counter_display_size;

	Rect &plus_rect = rects.at( shop_button_plus );
	plus_rect.position = { .y = row_y, .x = layout.starting_pos.x + layout.stepper_button_size.cols + layout.counter_display_size.cols };
	plus_rect.size = layout.stepper_button_size;

}

OperatorButton build_operator_button( ShopListing &shop_listing, ShopButtonSlot slot, const std::string &label ) {

	OperatorButton operator_button;

	operator_button.slot = slot;
	operator_button.button.hitbox = {{0,0}, shop_listing.component_rects.at(slot).size};
	operator_button.button.enabled = true;
	operator_button.button.label = label;
	operator_button.button.on_click = [](){};

	return operator_button;

}

void assign_operator_buttons( ShopListing &shop_listing ) {
	std::string amount_label = std::to_string(shop_listing.amount_label);
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_minus, "-" ) );
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_amount_counter, amount_label ) );
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_plus, "+" ) );
}

void init_listing_button_planes( ShopListing &shop_listing , ncplane *screen ) {

	for( size_t j = 0; j < shop_listing.component_rects.size(); j++ ) {

		Rect &rect = shop_listing.component_rects.at( j );
		std::string plane_id = "component_planes_of_listing_button_" + std::to_string( j ); // this is kind of a pointless name for debugging purposes
		struct ncplane_options plane_options = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, plane_id.c_str() );
		shop_listing.component_plane_ptrs.push_back( ncplane_create( screen, &plane_options ) );

	}

	Rect &name_rect = shop_listing.name_bar_rect;
	struct ncplane_options name_bar_options = build_ncplane_options( name_rect.position.y, name_rect.position.x, name_rect.size.rows, name_rect.size.cols, "listing_name_bar" );
	shop_listing.name_bar_plane = ncplane_create( screen, &name_bar_options );

}

Rect init_price_display_rect( ShopListing &listing, const BuyClusterLayout &layout ) {

	const Rect &plus_rect = listing.component_rects.back();

	Rect price_display_rect = {};
	price_display_rect.position = {.y = listing.name_bar_rect.position.y, .x = plus_rect.position.x + plus_rect.size.cols};
	price_display_rect.size = {.rows = plus_rect.size.rows + listing.name_bar_rect.size.rows, .cols = layout.price_display_cols };

	return price_display_rect;

}

void init_listing_price_display( ShopListing &listing, BuyClusterLayout layout ) {

	ListingPriceDisplay price_display;
	price_display.rect = init_price_display_rect( listing, layout );
	listing.price_display = price_display;

}

void init_listing( ShopListing &listing, std::variant<Seed,Pot> &item_at_index, size_t row_count, BuyClusterLayout layout ) {

	listing.item = item_at_index;

	init_listing_rects( layout, static_cast<int>( row_count ), listing.component_rects );

	listing.name_bar_rect = build_name_bar_rect( layout, static_cast<int>( row_count ) );

	assign_operator_buttons( listing );

	init_listing_price_display( listing, layout );

}

BuyCluster construct_buy_cluster( Shop &shop, ncplane *screen ) {

	BuyCluster cluster;
	BuyClusterLayout layout;
	ForSaleButtons &buttons = cluster.for_sale_buttons;

	for ( size_t i = 0, row_count = 0; i < shop.inventory.items.size(); i++, row_count++ ) {

		ShopListing listing;
		auto &item_at_index = shop.inventory.items.at( i );

		if ( static_cast<int>( row_count ) > layout.row_cap ) {
			break;
		}

		init_listing( listing, item_at_index, row_count, layout );

		buttons.listings.push_back( listing );

	}

	for ( size_t i = 0; i < buttons.listings.size(); i++ ) {

		ShopListing &listing_button = buttons.listings.at( i );
		init_listing_button_planes( listing_button, screen);
		const Rect &listing_plane_rect =  listing_button.price_display.rect;
		struct ncplane_options listing_plane_options = build_ncplane_options( listing_plane_rect.position.y, listing_plane_rect.position.x, listing_plane_rect.size.rows, listing_plane_rect.size.cols, "listing_price_display");
		listing_button.price_display.plane = ncplane_create( screen, &listing_plane_options );

	}

	return cluster; 

}

void calculate_listing_total( ShopListing &listing ) {
	/* calculates and assigns the total price of one item listing */
	float &listing_total_price = listing.price_display.total_price;

	if ( std::holds_alternative<Pot>( listing.item ) ){
		listing_total_price = static_cast<float>(listing.amount_label) * std::get<Pot>(listing.item).value;
	} else if ( std::holds_alternative<Seed>( listing.item ) ){
		listing_total_price = static_cast<float>(listing.amount_label) * std::get<Seed>(listing.item).value;
	}

}

/* clears components of shop listing and updates text fields that are read for text display */
void refresh_listing( ShopListing &listing ) {
	// The +/- clicks only change amount_label and raise needs_refresh. The counter's text is
	// rebuilt here, and its plane erased first so a shorter number doesn't leave old digits behind.
	
	calculate_listing_total( listing ); //maybe extract this call outside of a draw function for clarity..  maybe..
	listing.operator_buttons.at( shop_button_amount_counter ).button.label = std::to_string( listing.amount_label );
	ncplane_erase( listing.component_plane_ptrs.at( shop_button_amount_counter ) );
	ncplane_erase( listing.price_display.plane );
	listing.needs_refresh = false;

}

void draw_stepper( ShopListing &listing, int &color_offset ) {
	// ~ here comes the draw_stepper, i'm the lyrical_gangster ~

	for ( size_t j = 0; j < listing.component_plane_ptrs.size(); j++ ) {

		int offset = color_offset * static_cast<int>( j );
		ncplane_set_base( listing.component_plane_ptrs.at( j ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 255, std::min( 255 , offset ) ) );

	}

	// draw the -, counter and + labels
	for ( OperatorButton &operator_button : listing.operator_buttons ) {

		const std::string &label = operator_button.button.label;
		int label_y = calculate_centered_x( operator_button.button.hitbox.size.rows, 1 );
		int label_x = calculate_centered_x( operator_button.button.hitbox.size.cols, static_cast<int>( label.length() ) );
		ncplane* button_parent = listing.component_plane_ptrs.at( operator_button.slot );
		ncplane_putstr_yx( button_parent, label_y, label_x, label.c_str() );

	}

}

void draw_name_bar( ShopListing &listing ) {

	uint64_t name_bar_channels = static_cast<uint64_t>( BackgroundColor::light_grey );
	std::string item_name = get_shop_item_name( listing.item );
	int name_x = calculate_centered_x( listing.name_bar_rect.size.cols, static_cast<int>( item_name.length() ) );

	ncplane_set_base( listing.name_bar_plane, " ", 0, name_bar_channels );
	ncplane_set_channels( listing.name_bar_plane, name_bar_channels );
	ncplane_putstr_yx( listing.name_bar_plane, 0, name_x, item_name.c_str() );

}

void draw_listing_price_display( ShopListing &listing, const BuyClusterLayout &layout ) {

	uint64_t price_display_bg_channels = static_cast<uint64_t>( BackgroundColor::grey );
	uint64_t price_display_text_channels = static_cast<uint64_t>( BackgroundColor::light_grey );

	std::string price_label = float_to_string( listing.price_display.total_price );
	price_label = "$" + price_label;

	std::string price_display_header_text = " Item total ";

	ncplane_set_base( listing.price_display.plane, " ", 0, price_display_bg_channels );

	ncplane_set_channels( listing.price_display.plane, price_display_bg_channels );
	ncplane_putstr_yx( listing.price_display.plane, calculate_centered_x( listing.price_display.rect.size.rows + layout.price_display_text_center_y_offset, 1 ), calculate_centered_x( listing.price_display.rect.size.cols, static_cast<int>( price_label.length() ) ), price_label.c_str() );
	// hjnnnnnnnnnnnn <-- Cat artifact from charlie :3   
	ncplane_set_channels( listing.price_display.plane, price_display_text_channels );
	ncplane_putstr_yx( listing.price_display.plane, calculate_centered_x( listing.price_display.rect.size.rows - layout.price_display_header_center_y_offset, 1), calculate_centered_x( listing.price_display.rect.size.cols, static_cast<int>( price_display_header_text.length() ) ), price_display_header_text.c_str() );

}

void draw_buy_cluster( BuyCluster &buy_cluster ) {

	int &color_offset = buy_cluster.layout.stepper_color_offset;

	for ( ShopListing &listing : buy_cluster.for_sale_buttons.listings ) {

		if ( listing.needs_refresh ) {
			refresh_listing( listing );
		}

		draw_stepper( listing, color_offset );
		draw_name_bar( listing );
		draw_listing_price_display( listing , buy_cluster.layout );

	}

}

#pragma once
#include <ui/ui_types.h>
#include <sim/plants.h>
#include <sim/economy.h>
#include <sim/player.h>
#include <shop/increment_options.h>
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
	int single_item_purchase_button_cols = 20;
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
	shop_button_name_bar = 3,
	shop_button_listing_price_display = 4,
	shop_button_listing_purchase = 5,
	shop_button_total_slot_count = 6
};

struct OperatorButton{
	UiInteractable button;
	ShopButtonSlot slot = shop_button_minus;
};

struct ShopListing{
	std::variant<Seed, Pot> item;
	std::vector<Rect> component_rects;
	std::vector<OperatorButton> operator_buttons;
	std::vector<ncplane*> component_plane_ptrs;
	size_t index = 0;
	Rect buy_button_rect; 
	float total_price = 0.0f;
	int amount_label = 0;
	bool show_purchase_button = false;
	bool needs_refresh = false;
	bool purchase_clicked = false;
	
};
std::string determine_gender_marker( const Seed &seed ) {
	std::string gender_marker; 

	const Gender &gender = seed.known_gender.value();

	if( gender == Gender::male ) {
		gender_marker = "(M)";
	} else if ( gender == Gender::female ) {
		gender_marker = "(F)";
	}
	assert( gender_marker.length() > 0 && "unable to set gender marker" );

	return gender_marker;
}
std::string get_shop_item_name( const std::variant<Seed, Pot> &item ) {

	std::string name;
	std::string gender_marker; 

	if ( std::holds_alternative<Pot>( item ) ) {
		name = std::get<Pot>( item ).name;
	} else {

		const Seed &seed = std::get<Seed>( item );

		if ( seed.known_gender.has_value() ) {
			gender_marker = determine_gender_marker( seed );
		}

		name = seed.name + " " + gender_marker;
		
	}

	return name;

}

// Top row of a listing. Each listing is a name bar, then its buttons, then padding.
int calculate_listing_top_y( const BuyClusterLayout &layout, int row_count ) {

	int listing_height = layout.name_bar_rows + layout.stepper_button_size.rows + layout.button_padding;
	return layout.starting_pos.y + ( listing_height * row_count );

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

/* Rect vector goes in empty and manually assigns the component rects of the listing */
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

	Rect &name_bar_rect = rects.at( shop_button_name_bar );
	name_bar_rect.position = { .y = calculate_listing_top_y( layout, row_count ), .x = layout.starting_pos.x };
	name_bar_rect.size = { .rows = layout.name_bar_rows, .cols = layout.stepper_button_size.cols * 2 + layout.counter_display_size.cols };

	Rect &price_display_rect = rects.at( shop_button_listing_price_display );
	price_display_rect.position = {.y = name_bar_rect.position.y, .x = plus_rect.position.x + plus_rect.size.cols};
	price_display_rect.size = {.rows = plus_rect.size.rows + name_bar_rect.size.rows, .cols = layout.price_display_cols };

	Rect &purchase_rect = rects.at( shop_button_listing_purchase );
	purchase_rect.position = { .y = row_y, .x = price_display_rect.position.x + price_display_rect.size.cols};
	purchase_rect.size = { .rows = plus_rect.size.rows, .cols = layout.single_item_purchase_button_cols };

}

/*  returns a constructed operator button given the parameters passed into it  */
OperatorButton build_operator_button( ShopListing &shop_listing, ShopButtonSlot slot, const std::string &label ) {

	OperatorButton operator_button;

	operator_button.slot = slot;
	operator_button.button.hitbox = {{0,0}, shop_listing.component_rects.at(slot).size};
	operator_button.button.enabled = true;
	operator_button.button.label = label;
	operator_button.button.on_click = [](){};

	return operator_button;

}

/* initializes plus, minus and counter OperatorButtons with its ShopButtonSlot and UiInteractable data ( empty lambda function at this stage ) */
void assign_operator_buttons( ShopListing &shop_listing ) {
	std::string amount_label = std::to_string(shop_listing.amount_label);
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_minus, "-" ) );
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_amount_counter, amount_label ) );
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_plus, "+" ) );
	shop_listing.operator_buttons.push_back( build_operator_button( shop_listing, shop_button_listing_purchase, " " ) );
}

/* loops component rects and initalizes a ncplane for the  shop listings component_plane_ptrs vector */
void init_listing_button_planes( ShopListing &shop_listing , ncplane *screen ) {

	for( size_t j = 0; j < shop_listing.component_rects.size(); j++ ) {

		Rect &rect = shop_listing.component_rects.at( j );
		std::string plane_id = "component_planes_of_listing_button_" + std::to_string( j ); // this is kind of a pointless name for debugging purposes
		shop_listing.component_plane_ptrs.push_back( build_ncplane( rect, plane_id, screen ) );

	}

}

/* initializes shop listing data for a single item, assigns shop item, initializes rect & assigns funciton to its buttons */
void init_listing( ShopListing &listing, std::variant<Seed,Pot> &item_at_index, size_t row_count, BuyClusterLayout layout ) {

	listing.item = item_at_index;

	listing.index = row_count;

	init_listing_rects( layout, static_cast<int>( row_count ), listing.component_rects );

	assign_operator_buttons( listing );

}

BuyCluster construct_buy_cluster( Shop &shop, ncplane *screen ) {

	BuyCluster cluster;
	BuyClusterLayout layout;
	ForSaleButtons &buttons = cluster.for_sale_buttons;

	for ( size_t i = 0, row_count = 0; i < shop.inventory.items.size(); i++, row_count++ ) {

		ShopListing listing;

		if ( static_cast<int>( row_count ) > layout.row_cap ) {
			break;
		}

		init_listing( listing, shop.inventory.items.at( i ), row_count, layout );

		buttons.listings.push_back( listing );

	}

	for ( size_t i = 0; i < buttons.listings.size(); i++ ) {
		init_listing_button_planes( buttons.listings.at( i ), screen);
	}
	
	return cluster; 

}

void calculate_listing_total( ShopListing &listing ) {
	/* calculates and assigns the total price of one item listing */
	float &listing_total_price = listing.total_price;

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
	
	listing.operator_buttons.at( shop_button_amount_counter ).button.label = std::to_string( listing.amount_label );
	ncplane_erase( listing.component_plane_ptrs.at( shop_button_amount_counter ) );
	ncplane_erase( listing.component_plane_ptrs.at( shop_button_listing_price_display ) );
	ncplane_erase( listing.component_plane_ptrs.at( shop_button_listing_purchase ) );
	calculate_listing_total( listing );
	listing.needs_refresh = false;

}

void draw_stepper( ShopListing &listing, int &color_offset ) {
	// ~ here comes the draw_stepper, i'm the lyrical_gangster ~

	for ( size_t j = 0; j < shop_button_name_bar; j++ ) {

		int offset = color_offset * static_cast<int>( j );
		ncplane_set_base( listing.component_plane_ptrs.at( j ), " ", 0, NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 255, std::min( 255 , offset ) ) );

	}

	// draw the -, counter and + labels
	for ( OperatorButton &operator_button : listing.operator_buttons ) {

		const std::string &label = operator_button.button.label;
		int label_y = calculate_centered( operator_button.button.hitbox.size.rows, 1 );
		int label_x = calculate_centered( operator_button.button.hitbox.size.cols, static_cast<int>( label.length() ) );
		ncplane* button_parent = listing.component_plane_ptrs.at( operator_button.slot );
		ncplane_putstr_yx( button_parent, label_y, label_x, label.c_str() );

	}

}

void draw_name_bar( ShopListing &listing ) {

	uint64_t name_bar_channels = static_cast<uint64_t>( BackgroundColor::light_grey );
	std::string item_name = get_shop_item_name( listing.item );
	int name_x = calculate_centered( listing.component_rects.at( shop_button_name_bar ).size.cols, static_cast<int>( item_name.length() ) );

	ncplane_set_base( listing.component_plane_ptrs.at( shop_button_name_bar ), " ", 0, name_bar_channels );
	ncplane_set_channels( listing.component_plane_ptrs.at( shop_button_name_bar ), name_bar_channels );
	ncplane_putstr_yx( listing.component_plane_ptrs.at( shop_button_name_bar ), 0, name_x, item_name.c_str() );

}

void draw_listing_price_display( ShopListing &listing, const BuyClusterLayout &layout ) {

	uint64_t price_display_bg_channels = NCCHANNELS_INITIALIZER( 210, 100, 0, 255, 100,  00 ); 
	uint64_t price_display_text_channels = static_cast<uint64_t>( BackgroundColor::grey );


	std::string price_label = float_to_string( listing.total_price );
	price_label = "$" + price_label;

	std::string price_display_header_text = " Item total ";

	ncplane_set_base( listing.component_plane_ptrs.at( shop_button_listing_price_display ), " ", 0, price_display_bg_channels );

	ncplane_set_channels( listing.component_plane_ptrs.at( shop_button_listing_price_display ), price_display_bg_channels );
	ncplane_putstr_yx( listing.component_plane_ptrs.at( shop_button_listing_price_display ), calculate_centered( listing.component_rects.at( shop_button_listing_price_display ).size.rows + layout.price_display_text_center_y_offset, 1 ), calculate_centered( listing.component_rects.at( shop_button_listing_price_display ).size.cols, static_cast<int>( price_label.length() ) ), price_label.c_str() );
	// hjnnnnnnnnnnnn <-- Cat artifact from charlie :3   
	ncplane_set_channels( listing.component_plane_ptrs.at( shop_button_listing_price_display ), price_display_text_channels );
	ncplane_putstr_yx( listing.component_plane_ptrs.at( shop_button_listing_price_display ), calculate_centered( listing.component_rects.at( shop_button_listing_price_display ).size.rows - layout.price_display_header_center_y_offset, 1), calculate_centered( listing.component_rects.at( shop_button_listing_price_display ).size.cols, static_cast<int>( price_display_header_text.length() ) ), price_display_header_text.c_str() );

}

void set_show_purchase_flag( bool &show_purchase_button, int amount_label ) {

	if ( amount_label > 0 ) {
		show_purchase_button = true;
	} else {
		show_purchase_button = false;
	}

}
void show_purchase_button( ncplane* purchase_button_plane, Rect &component_rect ) {
	ncplane_move_top( purchase_button_plane );
	ncplane_set_base( purchase_button_plane,  " ", 0, static_cast<uint64_t>( BackgroundColor::light_green ) );
	ncplane_set_channels( purchase_button_plane, NCCHANNELS_INITIALIZER( 0,0,0, 51,255,102 ) );

	std::string buy_text = "Purchase";
	ncplane_putstr_yx( purchase_button_plane, calculate_centered(component_rect.size.rows, 1 ), calculate_centered( component_rect.size.cols, static_cast<int>( buy_text.length() ) ), buy_text.c_str() );
}

void hide_purchase_button( ncplane* purchase_button_plane ) {
	ncplane_move_bottom( purchase_button_plane );
}

void draw_buy_cluster( BuyCluster &buy_cluster ) {

	int &color_offset = buy_cluster.layout.stepper_color_offset;

	for ( ShopListing &listing : buy_cluster.for_sale_buttons.listings ) {

		if ( listing.needs_refresh ) {
			refresh_listing( listing );
		}

		draw_stepper( listing, color_offset );
		draw_listing_price_display( listing , buy_cluster.layout );
		draw_name_bar( listing );

		set_show_purchase_flag( listing.show_purchase_button, listing.amount_label ); //TODO: this is a state helper, remove it from the draw, 

		if ( listing.show_purchase_button ) {
			show_purchase_button( listing.component_plane_ptrs.at( shop_button_listing_purchase ), listing.component_rects.at( shop_button_listing_purchase ) );
		} else {
			hide_purchase_button( listing.component_plane_ptrs.at( shop_button_listing_purchase ) );
		}

	}

}

void give_player_item( ShopListing &listing, Player &player, bool &garden_needs_refresh ) {

	if ( std::holds_alternative<Pot>( listing.item ) ) {

		for ( int i = 0; i < listing.amount_label; i++ ) {
			player.pots.push_back( std::get<Pot>(listing.item) );
		}

	} else if (std::holds_alternative<Seed>( listing.item ) ) {

		for ( int i = 0; i < listing.amount_label; i++ ) { 
			player.seed_pouch.push_back( std::get<Seed>( listing.item ) );
		}
		garden_needs_refresh = true;
	}

}
void clear_listing( ShopListing &listing ){
	listing.amount_label = 0;
	listing.needs_refresh = true;
}
void try_buy_item( ShopListing &listing, Player &player, bool &garden_needs_refresh ) {

	if ( player.money >= listing.total_price) {

		player.money -= listing.total_price;
		listing.purchase_clicked = false;
		give_player_item( listing, player, garden_needs_refresh );
		clear_listing( listing );
		
	} else {
		listing.purchase_clicked = false;
	}

}
void handle_player_purchase( std::vector<ShopListing> &shop_listings, Player &player, bool &garden_needs_refresh ) {

	for ( ShopListing& listing : shop_listings ) {

		if ( listing.purchase_clicked ) {
			try_buy_item( listing, player, garden_needs_refresh );
		}

	}

}

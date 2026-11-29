#pragma once

#include <garden.h>
#include <player.h>
#include <string>
#include <vector>


struct SeedOption{
	Seed seed;
	size_t player_pouch_index;
	bool is_selected = false;
	Rect rect;
	UiInteractable button;
	ncplane *panel;
	size_t menu_index;
};

struct SeedPouchSelectorMenuLayout{
	CellPosition start_position = {3, 60};
	Size seed_button_size = {5,15};
	uint64_t background_color = NCCHANNELS_INITIALIZER( 255,255,255,176,129,2 );
	uint64_t selected_color = NCCHANNELS_INITIALIZER( 255,255,255,252,186,3 );
};

struct SeedPouchSelectorMenu{
	std::vector<SeedOption> plantable_seeds;
	SeedPouchSelectorMenuLayout layout;
	bool needs_refresh = false;
};

SeedOption build_seed_option( Seed &seed, size_t &player_pouch_index, Rect &rect, UiInteractable &button, size_t &menu_index ) {

	SeedOption seed_option;
	seed_option.seed = seed;
	seed_option.player_pouch_index = player_pouch_index;
	seed_option.rect = rect;
	seed_option.button = button;
	seed_option.menu_index = menu_index;
	return seed_option;

}

void init_seed_option_base( Seed &seed, Rect &rect, size_t &index, SeedOption &option ) {

	option.rect = rect;
	option.menu_index = index;
	option.player_pouch_index = index;
	option.seed = seed;

}

void set_active_seed_index( Garden &garden, size_t &index ) {
	garden.active_seed_index = index;
}

void init_option_on_click( SeedOption &option, Garden &garden ) {
	option.button.on_click = [&garden, &option](){set_active_seed_index( garden ,option.player_pouch_index );};
}

void handle_seed_pouch_click( Garden &garden, std::vector<Seed> &seed_pouch, size_t active_seed_index ) {

	garden.active_seed_index = active_seed_index;
	garden.active_seed = seed_pouch[active_seed_index];

}

UiInteractable build_seed_option_button( SeedOption &seed_option, Garden &garden, Player &player, size_t &index ) {

	UiInteractable button;
	button.enabled = true;
	button.hitbox = {{0, 0}, seed_option.rect.size}; // the button fills its whole plane
	button.label = seed_option.seed.name;
	// index is copied into the lambda, so it stays valid after the caller's loop ends
	button.on_click = [&garden, index, &player](){ handle_seed_pouch_click( garden, player.seed_pouch, index ); };
	return button;

}

void init_option_plane( SeedOption &option, ncplane *screen, int &index ) {

	std::string plane_id = "seed_option_" + std::to_string( index );
	struct ncplane_options plane_opts = build_ncplane_options( option.rect.position.y, option.rect.position.x, option.rect.size.rows, option.rect.size.cols, plane_id.c_str() );
	option.panel = ncplane_create( screen,&plane_opts );

}

Rect build_seed_packet_rect( int row_count, int column_count, SeedPouchSelectorMenu &menu ) {

	Rect rect;

	rect.position.y = menu.layout.start_position.y + ( menu.layout.seed_button_size.rows * row_count );
	rect.position.x = menu.layout.start_position.x + ( menu.layout.seed_button_size.cols * column_count );
	rect.size = menu.layout.seed_button_size;

	return rect;

}

void init_base_seed_options( Player &player, ncplane *screen, Garden &garden, SeedPouchSelectorMenu &menu ) {
	//TODO max counts here need to be drawing their values from some kind of layout struct,
	// leaving them in function is fine for a little bit but will become imposible to position against later. 

	size_t max_row_count = 4;
	size_t column_count = 0;

	for ( size_t i = 0, row_count = 0; i < player.seed_pouch.size(); i++, row_count++ ) {

		if ( row_count > max_row_count - 1 ) {

			column_count += 1;
			row_count = 0;

		}

		int index = static_cast<int>( i );

		SeedOption option;
		Rect rect = build_seed_packet_rect( static_cast<int>( row_count ), static_cast<int>( column_count ), menu );
		init_seed_option_base( player.seed_pouch[i], rect, i, option );
		init_option_plane( option, screen, index );
		option.button = build_seed_option_button( option, garden, player, i );

		// pushed last, so the copy in the vector carries the finished plane and button
		menu.plantable_seeds.push_back( option );
		
	};

}

SeedPouchSelectorMenu build_seed_selector_menu( Player &player, Garden &garden, ncplane *screen ) {

	SeedPouchSelectorMenu menu;
	
	if ( player.seed_pouch.size() > 0 ) {
		init_base_seed_options( player, screen, garden, menu );
	}

	return menu;

}

void refresh_seed_selector_menu( Player &player, Garden &garden, ncplane *screen, SeedPouchSelectorMenu &pouch_selector_menu ) {

	for ( auto& option : pouch_selector_menu.plantable_seeds ) {
		ncplane_destroy( option.panel );
	}

	pouch_selector_menu.plantable_seeds.clear();

	pouch_selector_menu = build_seed_selector_menu( player, garden, screen );

	garden.active_seed_index = 0;

	

}

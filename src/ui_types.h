#pragma once

#include <notcurses/notcurses.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <string>
#include <iostream>

inline std::string float_to_string( float value, int precision = 2 ) {

	std::string format = "%." + std::to_string( precision ) + "f";
	char buffer[50];
	std::snprintf( buffer, sizeof( buffer ), format.c_str(), value );
	return std::string( buffer );

}

enum class GameScreens{
	garden,
	shop,
	drying,
	none
};

enum class NavId{
	shop,
	garden,
	drying,
	none
};

enum class Prompt{
	planting_prompt,
	harvest_prompt,
	none
};

// Channel pairs for ncplane_set_base: white text on each background color.
enum class BackgroundColor : uint64_t{
	green       = NCCHANNELS_INITIALIZER( 255, 255, 255,  0,  100,    0 ),
	light_green = NCCHANNELS_INITIALIZER( 255, 255, 255, 51,  255,  102 ),
	purple      = NCCHANNELS_INITIALIZER( 255, 255, 255, 217,   0,  255 ),
	orange      = NCCHANNELS_INITIALIZER( 255, 255, 255, 255, 140,    0 ),
	blue        = NCCHANNELS_INITIALIZER( 255, 255, 255,   0,   0,  200 ),
	red         = NCCHANNELS_INITIALIZER( 255, 255, 255, 200,   0,    0 ),
	yellow      = NCCHANNELS_INITIALIZER( 255, 255, 255, 200, 170,    0 ),
	cyan        = NCCHANNELS_INITIALIZER( 255, 255, 255,   0, 150,  170 ),
	light_grey  = NCCHANNELS_INITIALIZER( 255, 255, 255, 110, 110,  110 ),
	grey        = NCCHANNELS_INITIALIZER( 255, 255, 255, 100, 100,  100 ),
	black       = NCCHANNELS_INITIALIZER( 255, 255, 255,   0,   0,    0 )
};

// Every BackgroundColor in order, so colors can be counted and picked by index.
// Keep in sync with the enum when adding a color.
constexpr std::array<BackgroundColor, 11> ALL_BACKGROUND_COLORS = {
	BackgroundColor::green,
	BackgroundColor::light_green,
	BackgroundColor::purple,
	BackgroundColor::orange,
	BackgroundColor::blue,
	BackgroundColor::red,
	BackgroundColor::yellow,
	BackgroundColor::cyan,
	BackgroundColor::light_grey,
	BackgroundColor::grey,
	BackgroundColor::black
};

int count_background_colors() {
	return static_cast<int>( ALL_BACKGROUND_COLORS.size() );
}

// Where text starts so it sits centered in a space container_width cells wide.
// An odd leftover can't split evenly, so the extra cell goes on the right.
int calculate_centered_x( int container_width, int text_length ) {
	return ( container_width - text_length ) / 2;
}

Prompt string_to_prompt( std::string &string ) {

		if ( string == "planting_prompt" ) {
			return Prompt::planting_prompt;
		}

		if ( string == "harvest_prompt" ) {
			return Prompt::harvest_prompt;
		} else {

			std::string bad_key = string;
			throw std::runtime_error( "Unknown prompt key in dialog file: " + bad_key );

		}

}

struct CellPosition {
	int y;
	int x;
};

struct Size {
	int rows;
	int cols;
};

struct Rect{
	CellPosition position;
	Size size;
};

bool rect_contains( const Rect &rect, CellPosition position ) {

	bool inside_rows = position.y >= rect.position.y && position.y < rect.position.y + rect.size.rows;
	bool inside_cols = position.x >= rect.position.x && position.x < rect.position.x + rect.size.cols;
	return inside_rows && inside_cols;

}

struct UiInteractable {
	Rect hitbox; // local to the plane the button sits on; a one-cell button is size {1, 1}
	std::string label;
	bool enabled;
	std::function<void()> on_click = [](){};
};
void handle_failed_plane_init( ncplane *plane, std::string name ) {

	notcurses *not_curses = ncplane_notcurses( plane );
	notcurses_stop( not_curses );
	std::cerr << "failed to initialize ncplane, " << name << "\nnotcurses stopped, program aborting... " << std::endl; 
	std::abort();

}
struct ncplane_options build_ncplane_options( int y, int x, int rows, int cols, const char *name ) {
	struct ncplane_options opts = {.y = y,
								   .x = x,
								   .rows = static_cast<unsigned>( rows ),
								   .cols = static_cast<unsigned>( cols ),
								   .userptr = nullptr,
								   .name = name,
								   .resizecb = nullptr,
								   .flags = 0,
								   .margin_b = 0,
								   .margin_r = 0};
	return opts;
}
ncplane* build_ncplane( Rect &rect, std::string name, ncplane *screen ) {

	struct ncplane_options opts = build_ncplane_options( rect.position.y, rect.position.x, rect.size.rows, rect.size.cols, name.c_str() );
	ncplane *plane = ncplane_create( screen, &opts );

	if ( !plane ) {
		handle_failed_plane_init( screen, name );
	}

	return plane;

}
bool translate_abs( ncplane *plane, CellPosition &position ) {
	return ncplane_translate_abs( plane, &position.y, &position.x );
}

int calculated_subdivided_button_width( int parent_button_width, int subdivisions ) {
	return parent_button_width / subdivisions;
}

int calculate_centered_starting_pos_x( int parent_box_width, int child_box_width ) {

	int parent_midpoint = parent_box_width / 2;
	int child_midpoint = child_box_width / 2;
	int starting_x = parent_midpoint - child_midpoint;
	return starting_x;

}

void push_debug_text( std::string &text, const CellPosition &pos, ncplane *screen ) {
	ncplane_putstr_yx( screen, pos.y,pos.x, text.c_str() );
}

UiInteractable construct_ui_interactable( const Rect &hitbox, const std::string label, const bool enabled, std::function<void()> on_click ) {

	UiInteractable ui_interactable = {

		.hitbox = hitbox,
		.label = label,
		.enabled = enabled,
		.on_click = on_click

	};

	return ui_interactable;

}
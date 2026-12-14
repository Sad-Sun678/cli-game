#pragma once

#include <ui/ui_types.h>
#include <sim/player.h>
#include <string>

struct StatPanel {
	ncplane *player_plane;
};

void draw_player_stat_panel( ncplane *player_stat_panel, Player &player ) {

	u_int64_t panel_color = static_cast<uint64_t>( BackgroundColor::green );
	std::string weed_amount_str = "Weed: " + float_to_string( player.weed_amount, 2 );    
	ncplane_putstr_yx( player_stat_panel, 0, 0, player.name.c_str() );
	ncplane_putstr_yx( player_stat_panel, 1, 0, weed_amount_str.c_str() );
	ncplane_putstr_yx( player_stat_panel, 2, 0, ( "Money: $" + float_to_string( player.money, 2 ) ).c_str() );
	ncplane_set_base( player_stat_panel, " ", 0, panel_color );    

}

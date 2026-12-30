#pragma once

#include <game_manager.h>
#include <variant>

enum class Manager{
	ui_manager,
	dialog_manager,
	garden_screen
};

struct DialogComponents{
	Manager parent_manager;
	int index;
	Prompt dialog_key;
};

struct GardenPlotComponents{
	Manager parent_manager;
	CellPosition button_pos;
};

struct ButtonBinding{
	std::variant<DialogComponents, GardenPlotComponents> button_variant;
	std::function<void()> function = [](){};
};

void register_lambda_to_button( GardenScreen &garden_screen, ButtonBinding &button_binding ) {

	if ( std::holds_alternative<GardenPlotComponents>( button_binding.button_variant ) ) {

		GardenPlotComponents &garden_components = std::get<GardenPlotComponents>( button_binding.button_variant );
		get_plot_at( garden_screen.garden,garden_components.button_pos ).plot_button.on_click = button_binding.function;

	}

};

void register_garden_action_to_button( DialogManager &dialog_manager, ButtonBinding &button_binding ) {

	if ( std::holds_alternative<DialogComponents>( button_binding.button_variant ) ) {

		DialogComponents &dialog_components = std::get<DialogComponents>( button_binding.button_variant );
		dialog_manager.dialog_box.at( GameScreens::garden ).at( dialog_components.dialog_key ).buttons[dialog_components.index].on_click = button_binding.function;

	}

};

void register_button_binding( UiManager &ui_manager, ButtonBinding &button_binding ) {

	GardenScreen &garden_screen = ui_manager.garden_screen;
	DialogManager &dialog_manager = ui_manager.dialog_manager;

	if ( std::holds_alternative<GardenPlotComponents>( button_binding.button_variant ) ) {
		register_lambda_to_button( garden_screen, button_binding );
	} else if ( std::holds_alternative<DialogComponents>( button_binding.button_variant ) ) {
		register_garden_action_to_button( dialog_manager, button_binding );
	}

}

void assign_harvest_prompt_function( DialogBox &dialog_box, GameManager &game_manager, ButtonBinding &binding ) {

	GardenScreen &garden_screen = game_manager.ui_manager.garden_screen;
	DryingScreen &drying_screen = game_manager.ui_manager.drying_screen;
	Player &player = game_manager.player;

	if ( std::holds_alternative<DialogComponents>( binding.button_variant ) ) {

		DialogComponents &dialog_components = std::get<DialogComponents>( binding.button_variant );

		dialog_components.dialog_key = dialog_box.question.key;

		if ( dialog_components.index == 0 ) {
			binding.function = [&garden_screen,&drying_screen,&player,&dialog_box](){handle_harvest_dialog_choice_yes( garden_screen,drying_screen,player,dialog_box );};
		} else if ( dialog_components.index == 1 ) {
			binding.function = [&garden_screen, &dialog_box](){handle_harvest_dialog_choice_no( garden_screen,dialog_box );};
		} else {
			binding.function = [](){};
		}

	}

}

void assign_planting_prompt_functions( DialogBox &dialog_box, GardenScreen &garden_screen, ButtonBinding &binding, Player &player ) {

	if ( std::holds_alternative<DialogComponents>( binding.button_variant ) ) {

		DialogComponents &dialog_components = std::get<DialogComponents>( binding.button_variant );

		dialog_components.dialog_key = dialog_box.question.key;

		if ( dialog_components.index == 0 ) {
			binding.function = [ &garden_screen, &dialog_box, &player ](){ handle_planting_dialog_choice_yes( garden_screen, dialog_box, player ); };
		} else if ( dialog_components.index == 1 ) {
			binding.function = [&garden_screen, &dialog_box](){handle_planting_dialog_choice_no( garden_screen.garden,garden_screen.pending_plot,dialog_box );};
		} else {
			binding.function = [](){};
		}

	}

}

DialogComponents build_dialog_components( const Manager &parent_manager, const Prompt &dialog_key, const int &index ) {

	DialogComponents dialog_components = {
		.parent_manager = parent_manager,
		.index = index,
		.dialog_key = dialog_key,
	};

	return dialog_components;

}

GardenPlotComponents build_garden_components( const Manager &parent_manager, CellPosition &button_pos ) {

	GardenPlotComponents garden_plot_components = {
		.parent_manager = parent_manager,
		.button_pos = button_pos
	};

	return garden_plot_components;

}

ButtonBinding fill_dialog_button_binding( DialogComponents &dialog_components ) {

	ButtonBinding binding = {
		.button_variant = dialog_components
	};
	
	return binding;

}

ButtonBinding fill_garden_plot_binding( GardenPlotComponents &garden_plot_components ) {

	ButtonBinding binding = {
		.button_variant = garden_plot_components
	};

	return binding;

}

void assign_functions_for_dialog_components( DialogComponents &dialog_components, DialogBox &dialog_box, GameManager &game_manager, ButtonBinding &binding ) {

	//todo see if you can cut the sig down a bit.
	GardenScreen &garden_screen = game_manager.ui_manager.garden_screen;

	if ( dialog_components.dialog_key == Prompt::planting_prompt ) {
		assign_planting_prompt_functions( dialog_box,garden_screen,binding, game_manager.player );
	} else if ( dialog_components.dialog_key == Prompt::harvest_prompt ) {
		assign_harvest_prompt_function( dialog_box,game_manager,binding );
	}

}

void assign_dialog_box_button_action( ButtonBinding &binding, DialogBox &dialog_box, GameManager &game_manager ) {

	if ( std::holds_alternative<GardenPlotComponents>( binding.button_variant ) ) {

	}

	if ( std::holds_alternative<DialogComponents>( binding.button_variant ) ) {

		DialogComponents &dialog_components = std::get<DialogComponents>( binding.button_variant );
		assign_functions_for_dialog_components( dialog_components,dialog_box,game_manager,binding );

	}

}

std::vector<DialogComponents> build_child_button_components( DialogBox &dialog_box, const Prompt &dialog_box_key ) {

	std::vector<DialogComponents> child_button_components;
	
	for ( size_t i = 0; i < dialog_box.buttons.size(); i++ ) {
		child_button_components.push_back( build_dialog_components( Manager::dialog_manager,dialog_box_key,static_cast<int>( i ) ) ); 
	}

	return child_button_components;

}

// Lives here rather than shop_screen.h because shop_screen.h is included before GameManager exists.
void assign_sell_option_actions( GameManager &game_manager ) {

	SellCluster &sell_cluster = game_manager.ui_manager.shop_screen.shop_cluster.sell_options;
	InventoryDisplay &inventory_display = game_manager.ui_manager.shop_screen.shop_cluster.inventory_display;
	Player &player = game_manager.player;
	Economy &economy = game_manager.economy;

	for ( auto &[sell_label, sell_option] : sell_cluster.button_cluster ) {
		sell_option.button.on_click = decide_sell_option_action( sell_option, sell_cluster.counter, sell_cluster.increment_cluster, inventory_display, player, economy );
	}

}

void assign_amount_button_actions( GameManager &game_manager ) {

	IncrementOptions &increment_cluster = game_manager.ui_manager.shop_screen.shop_cluster.sell_options.increment_cluster;

	for ( AmountButton &amount_button : increment_cluster.amount_buttons ) {

		float amount = amount_button.amount;
		amount_button.button.on_click = [&increment_cluster, amount](){set_increment( increment_cluster, amount );};

	}

}

// Every shop button that needs the player, economy, or a stable reference into game_manager.
void assign_shop_button_actions( GameManager &game_manager ) {

	assign_sell_option_actions( game_manager );
	assign_amount_button_actions( game_manager );

}

std::vector<ButtonBinding> build_bindings( GameManager &game_manager ) {

	std::vector<ButtonBinding> binding_vec; 
	DialogManager &dialog_manager = game_manager.ui_manager.dialog_manager;

	for ( auto& [parent_screen_key, dialog_map] : dialog_manager.dialog_box ) {

		for ( auto& [dialog_box_key, dialog_box] : dialog_map ) {

			// std::vector<GardenPlotComponents> garden_component_vector; add later if garden screen gets more buttons
			std::vector<DialogComponents> dialog_component_vector = build_child_button_components( dialog_box,dialog_box_key );

			for ( DialogComponents dialog_component : dialog_component_vector ) {

				ButtonBinding binding = fill_dialog_button_binding( dialog_component );
				assign_dialog_box_button_action( binding,dialog_box,game_manager );
				binding_vec.push_back( binding );

			}

		}

	}

	return binding_vec;

}

void assign_dialog_button_actions( GameManager &game_manager ) {

	std::vector<ButtonBinding> binding_vec = build_bindings( game_manager );

	for ( ButtonBinding &binding : binding_vec ) {
		register_button_binding( game_manager.ui_manager, binding );
	}

}

void assign_all_button_actions( GameManager &game_manager ) {

	assign_dialog_button_actions( game_manager );
	assign_shop_button_actions( game_manager );

}

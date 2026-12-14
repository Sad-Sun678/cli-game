#pragma once
// Row of step-size buttons (1, 5, 10, ...) that sets how much a counter moves per click.
// Shared by the sell cluster and the buy cluster's seed buttons.
#include <ui/ui_types.h>
#include <vector>

struct AmountButton{
	UiInteractable button;
	Rect rect;
	ncplane *panel;
	float amount;
	uint64_t background_color;
	uint64_t selected_color; // used instead of background_color while this button's amount is the selected step
};

struct IncrementOptions{
	std::vector<AmountButton> amount_buttons;
	float amount_selected = 1.0f;
};

AmountButton build_amount_button( const Rect &rect, float &increment_amount ) {

	AmountButton amount_button;
	amount_button.rect = rect;
	amount_button.amount = increment_amount;
	amount_button.background_color = NCCHANNELS_INITIALIZER( 255,255,255,200,0,0 );
	amount_button.selected_color = NCCHANNELS_INITIALIZER( 255,255,255,240,0,0 );
	return amount_button;

}

void set_increment( IncrementOptions &increment_cluster, const float &increment ) {
	increment_cluster.amount_selected = increment;
}

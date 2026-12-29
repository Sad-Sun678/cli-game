#pragma once
#include <vector>
#include <string>
#include <notcurses/notcurses.h>
#include <ui/ui_types.h>


struct WithdrawListing{
	std::string item_name = "default";
	std::string display_weight = "0.00";
	int item_tier = 0;
	size_t index = 0;
	UiInteractable button = {};
};
struct DryingWithdrawMenu{
	std::string strain_selection = "default";
	int tier_selection = 0;
	std::vector<Rect> display_rects = {};
	std::vector<ncplane*> display_planes = {};
	std::vector<WithdrawListing> listings = {};
	bool needs_rebuild = true;
};
WithdrawListing construct_withdraw_listing ( std::string item_name, std::string display_weight, int item_tier, size_t index ) {
	WithdrawListing listing = {
		.item_name = item_name,
		.display_weight = display_weight,
		.item_tier = item_tier,
		.index = index
	};
	return listing;
}
DryingWithdrawMenu construct_drying_withdraw_menu( std::string strain_selection, std::vector<Rect> rects, 	std::vector<ncplane*> planes, 	std::vector<WithdrawListing> listings, bool needs_rebuild ) {
	DryingWithdrawMenu menu = {
		.strain_selection = strain_selection,
		.display_rects = rects,
		.display_planes = planes,
		.listings = listings,
		.needs_rebuild = needs_rebuild
	};
	return menu;
}





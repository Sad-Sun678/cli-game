#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include <notcurses/notcurses.h>
#include <sim/plants.h>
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

std::vector<size_t> gather_matching_indexes_from_slots( std::vector<Flower> &drying_slot_contents, std::string &strain_selection, int &tier_selection ) {
	std::vector<size_t> matches  = {};

	for (size_t i = 0; i < drying_slot_contents.size(); i++ ) {
		Flower &flower = drying_slot_contents.at( i );
		if ( strain_selection == flower.name && tier_selection == flower.tier && flower.drying_stage == DryingStage::dried ) {
			matches.push_back( i );
		}
	}

	return matches;
}

std::vector<Flower> resolve_matching_indexes_in_slots( std::vector<Flower> &drying_slot_contents, std::vector<size_t> &index_matches ) {
	std::vector<Flower> matches = {};
	for( size_t &match : index_matches ) {
		matches.push_back( drying_slot_contents.at( match ) );
	}
	return matches;
}



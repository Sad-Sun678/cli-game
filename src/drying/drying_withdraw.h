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
};
struct DryingWithdrawMenu{
	std::string strain_selection = "default";
	std::vector<Rect> display_rects = {};
	std::vector<ncplane*> display_planes = {};
	std::vector<WithdrawListing> listings = {};
	bool needs_rebuild = true;
};





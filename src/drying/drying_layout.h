#pragma once
// Sizes and positions for every element on the drying screen. Kept in one header so each
// widget header can include the layout it builds from without needing DryingScreen.
#include <ui/ui_types.h>
#include <string>

// ---- Layout ----

struct DryingSlotLayout{
	int rack_starting_pos_y = 4;
	int rack_starting_pos_x = 75;
	int cover_rect_x_offset = 2;
	int cover_rect_y_offset = 1;
	int slot_gap = 1;
	int row_cap = 4;
	Size cover_rect_size = {
		.rows = 5,
		.cols = 9
	};
	Size popup_rect_size = {
		.rows = 7,
		.cols = 60
	};

	Rect background_rect = {
		.position = {
			.y = 4 ,
			.x = 75
		},
		.size = {
			.rows = 7,
			.cols = 13
		}
	};

};

struct SpinnerText{
	std::string increment = "+";
	std::string decrement = "-";
	std::string display_preamble = "Have: ";
	std::string unit_text = "g";

};

struct SpinnerLayout{
	SpinnerText text = {};
	int ticker_count = 2;
	int display_count = 2;
	Rect ticker_rect = {
		.position = {
			.y = 0,
			.x = 40
		},
		.size = {
			.rows = 3,
			.cols = 5
		}
	};
	Size amount_display_size = {
		.rows = 3,
		.cols = 15
	};

};

struct DryingPopupLayout{
	int selection_rect_y_offset = 2;
	int inventory_slot_gap = 1;
	int tier_button_gap = 1;
	int submit_button_rows = 3;

	Size selection_rect_size = {
		.rows = 3,
		.cols = 45
	};
	Rect dialog_background_rect = {
		.position = {
			.y = 15,
			.x = 10
		},
		.size = {
			.rows = 7,
			.cols = 70
		}
	};
	Rect inventory_rect = {
		.position = {
			.y = 4,
			.x = 0
		},
		.size = {
			.rows = 3,
			.cols = 40
		}
	};
	Size tier_display_size = {
		.rows = 3,
		.cols = 4
	};
	SpinnerLayout spinner_layout = {};
};

struct DryingContentsLayout{

	Rect content_display_anchor = {
		.position = {
			.y = 5,
			.x = 10
		},
		.size = {
			.rows = 1,
			.cols = 25
		}
	};

	Size tier_button_size = {
		.rows = 1,
		.cols = 6
	};

};
struct WithdrawMenuLayout{
	CellPosition anchor_pos{
		.y = 3,
		.x = 15
	};
	Size max_listing_size{
		.rows = 1,
		.cols = 30
	};
};

struct DryingScreenLayout{
	DryingSlotLayout slot = {};
	DryingPopupLayout popup = {};
	DryingContentsLayout contents = {};
	WithdrawMenuLayout withdraw = {};
};

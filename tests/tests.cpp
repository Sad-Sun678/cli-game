// Test runner for the game's logic. Build and run with `make test`.
//
// Keep every test in this one file for now: the headers in src/ define
// non-inline functions, so a second .cpp in this binary that includes
// them would fail to link with "multiple definition" (see TODO.md,
// Build / repo).

// This line tells doctest to write main() for us. Only one file may define it.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <plants.h>
#include <ui_types.h>
#include <garden.h>
#include <dialog.h>
#include <ui_manager.h>
#include <click_input.h>
#include <button_bindings.h>
#include <player.h>
#include <economy.h>

// TEST_CASE("parse_dialog_file_line splits a valid line into its three parts") {
//     // Arrange: one line in the dialog file's format, screen|prompt_key=text
//     std::string line = "garden|planting_prompt=Would you like to plant here?";

//     // Act: run the function once and keep what it returns
//     TextParts text_parts = parse_dialog_file_line(line);

//     // Assert: each part landed in the right field
//     CHECK(text_parts.screen_key == GameScreens::garden);
//     CHECK(text_parts.prompt_key == "planting_prompt");
//     CHECK(text_parts.prompt_value == "Would you like to plant here?");
// }

// TEST_CASE("parse_dialog_file_line fails to split when = comes before |") {
//     std::string line = "garden=planting_prompt|Would you like to plant here?";

//     CHECK_THROWS(parse_dialog_file_line(line));
// }

// TEST_CASE("parse_dialog_file_line fails to split on an unknown screen name") {
//     std::string line = "kitchen|kitchen_prompt = Would you like to plant here?";

//     CHECK_THROWS(parse_dialog_file_line(line));
// }

// void put_harvest_in_player_inventory(Plot &plot, Player &player){
//     if(plot.selected){
//         player.harvest_vector.push_back(harvest_plant(plot.pot.plant));

//         if(!plot.pot.plant.harvested){
//             plot.occupied = false;
//             plot.pot.plant = Plant{};
//             plot.selected = false;
//             plot.pot.plant.harvested = true;
//         }
//     }
// }



Plot init_harvest_plot_test_case_data(){
    UiInteractable plot_button = {
        .hitbox = {{0, 0}, {1, 1}},
        .label = "H",
        .enabled = true,
        .on_click = [](){}
    };

    Plot plot = {
    .position = {0,0},
    .pot = init_debug_pot(),
    .index = 0,
    .occupied = true,
    .selected = true,
    .plot_button = plot_button
    };

    Player player = {
        .name = "weed bob",
        .weed_amount = 0.0f,
        .money = 0.0f,
        .seed_pouch = {},
        .harvest_vector = {}
    };

    Genetics genetics;

    Flower flower = {
        .size = generate_rand_float({2.0f,3.5f}),
        .quality = 100.0f,
        .growth_progress = 100.0f,
        .tier = generate_rand_int({1, 3}),
        .quantity = 1,
        .flower_type = FlowerType::bud
    };

    SoilComposition soil_comp = {
        .brand = Brand::Vigora,
        .additives = NULL,
        .additive_count = 0,
        .N = 0,
        .P = 0,
        .K = 0,
        .in_pot = false
    };

    GrowthConditions growth_conditions;
    growth_conditions.soil_comp = soil_comp;



    Plant plant;
    plant.lifecycle = Lifecycle::harvest;
    plant.branch_count = 2;
    plant.genetics = genetics;
    plant.flower_count = 10;
    
    for(int i = 0; i < plant.flower_count; i++){
        plant.flowers.push_back(flower);
    }    

    assign_data_to_plot(plot, plant, growth_conditions);
    return plot;

}


// TEST_CASE("init_harvest_plot_test_case_data returns a Plot with a flowered Plant with soil in a harvestable state"){
//     Plot plot = init_harvest_plot_test_case_data();

//     GrowthConditions &conditions = plot.pot.conditions;
//     std::vector<Flower> &flower_vec = plot.pot.plant.flowers;
//     Lifecycle &plant_lifecycle = plot.pot.plant.lifecycle;

//     CHECK(flower_vec.size() >= 1);
//     CHECK(plant_lifecycle == Lifecycle::harvest);
//     CHECK(conditions.soil_comp.in_pot == true);
    
// }




// TEST_CASE("put_harvest sets the plant and pots harvest flags"){
//     Plot plot = init_harvest_plot_test_case_data();
//     Harvest harvest;
    

//     //This is what it means when a plot's plant has been harvested...
//     //Plot should remain occupied after harvesting as the pot is left there, 
//     //Plant should be "removed" and replaced with a non growing placeholder in pot,
//     //Plot should not be selected after harvest,
//     //Pot should no longer have soil in it as its dug up in the harvest
//     //A non null non zero harvest is returned
//     // boogaloo 
    

    
// }


TEST_CASE("check if plot is occupied after a harvest"){
    Plot plot = init_harvest_plot_test_case_data();
    Harvest harvest = harvest_plot(plot);
    CHECK(plot.occupied == true);
}
TEST_CASE("check if the plants lifecycle was changed to harvested after a harvest"){
    Plot plot = init_harvest_plot_test_case_data();
    Harvest harvest = harvest_plot(plot);
    CHECK(plot.pot.plant.lifecycle == Lifecycle::harvested); 
}
TEST_CASE("check if harvested bool flag was set true after a harvest"){
    Plot plot = init_harvest_plot_test_case_data();
    Harvest harvest = harvest_plot(plot);   
    CHECK(plot.pot.plant.harvested == true);
}
TEST_CASE("check if the soil is removed from pot after a harvest"){
    Plot plot = init_harvest_plot_test_case_data();
    Harvest harvest = harvest_plot(plot);
    CHECK(plot.pot.conditions.soil_comp.in_pot == false);
}
TEST_CASE("harvest_plot accounts for every flower on the plant"){
    Plot plot = init_harvest_plot_test_case_data();
    int flowers_on_plant = static_cast<int>(plot.pot.plant.flowers.size());

    Harvest harvest = harvest_plot(plot);

    // Each harvest flower is the average of one tier, and its quantity
    // is how many plant flowers went into that tier.
    int flowers_in_harvest = 0;
    for(const Flower &tier_flower : harvest.flowers){
        flowers_in_harvest += tier_flower.quantity;
    }
    CHECK(flowers_in_harvest == flowers_on_plant);
}
TEST_CASE("harvest_plot gives back nothing from a plant with zero flowers"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.pot.plant.flowers.clear();
    plot.pot.plant.flower_count = 0;

    Harvest harvest = harvest_plot(plot);

    CHECK(harvest.flowers.empty());
}


// ---- is_plot_harvestable ----
// Rules (Jimmy, 2026-10-06): harvestable only at Lifecycle::harvest, only on an
// occupied plot, only with soil in the pot. Male and female both count, since
// pollen is a flower too.



TEST_CASE("is_plot_harvestable is true for an occupied plot with soil at the harvest stage"){
    Plot plot = init_harvest_plot_test_case_data();

    CHECK(is_plot_harvestable(plot) == true);
}

TEST_CASE("is_plot_harvestable is false at every stage other than harvest"){
    Plot plot = init_harvest_plot_test_case_data();
    Lifecycle &lifecycle = plot.pot.plant.lifecycle;

    lifecycle = Lifecycle::seedling;
    CHECK(is_plot_harvestable(plot) == false);

    lifecycle = Lifecycle::vegitative;
    CHECK(is_plot_harvestable(plot) == false);

    lifecycle = Lifecycle::preflower;
    CHECK(is_plot_harvestable(plot) == false);

    lifecycle = Lifecycle::flowering;
    CHECK(is_plot_harvestable(plot) == false);

    lifecycle = Lifecycle::harvested;
    CHECK(is_plot_harvestable(plot) == false);
}

TEST_CASE("is_plot_harvestable is false for an empty plot"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.occupied = false;

    CHECK(is_plot_harvestable(plot) == false);
}

TEST_CASE("is_plot_harvestable is false when there is no soil in the pot"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.pot.conditions.soil_comp.in_pot = false;

    CHECK(is_plot_harvestable(plot) == false);
}

TEST_CASE("is_plot_harvestable is true for a male plant at the harvest stage"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.pot.plant.gender = Gender::male;

    CHECK(is_plot_harvestable(plot) == true);
}

TEST_CASE("is_plot_harvestable is true for a female plant at the harvest stage"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.pot.plant.gender = Gender::female;

    CHECK(is_plot_harvestable(plot) == true);
}

TEST_CASE("is_plot_harvestable is true for a plant at the harvest stage with zero flowers"){
    Plot plot = init_harvest_plot_test_case_data();
    plot.pot.plant.flowers.clear();
    plot.pot.plant.flower_count = 0;

    CHECK(is_plot_harvestable(plot) == true);
}
TEST_CASE("calculate_total_drug_value returns non zero float with a 2.0 gram female flower"){
    Plot plot = init_harvest_plot_test_case_data();
    WeedPriceData weed_price_data = {
        .street_price = 16.0f,
        .grams_sold_during_moving_period = 0.0f,
        .oversupply_price_discount = 0.0f
    };
    plot.pot.plant.gender = Gender::female;
    CHECK(calculate_single_flower_value(plot.pot.plant.flowers[0], weed_price_data) >= 0.1f);
}

TEST_CASE("calculate_total_drug_value returns a zero float with a 2 gram male flower"){
    Flower new_flower{
    .size = 0.0f,
    .quality = 0,
    .growth_progress = 0.0f,
    .tier = 0,
    .quantity = 1,
    .flower_type = FlowerType::pollen
    };

    WeedPriceData weed_price_data {
        .street_price = 16.0f,
        .grams_sold_during_moving_period = 0.0f,
        .oversupply_price_discount = 0.0f
    };
    
    CHECK(calculate_single_flower_value(new_flower, weed_price_data) == 0.0f);
    
}

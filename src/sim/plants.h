#pragma once

#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <vector>
#include <optional>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
enum class FlowerType {
	bud,
	pollen,
	unknown
};
enum class Brand {
	MiracleDirt, 
	Vigora,
	Hyponix,
	Antwoods,
	Growmo,
};
enum class SoilAdditive {
	Speed,
	ValueBonus,
	HarvestBonus
};
enum class Gender{
	male,
	female
};
enum class Lifecycle{
	seedling,
	vegitative,
	preflower,
	flowering,
	harvest,
};
enum class DryingStage{
	wet,
	drying,
	dried,
	cured
};
enum class GrowthFailureResason{
	water,
	nitrates
};
struct Genetics{
	float growth_mult = 1.0f;
	float grow_time = 100.0f;
	float size_mult = 1.0f;
	float value_mult = 1.0f;
	float quality_mult = 1.0f;
	float gender_mult = 1.0f;
	float branch_mult = 1.0f;
	float hardiness_val = 1.0f;
	float flower_chance = 100.0f;
	float branch_chance = 50.0f;
	float branch_max_length = 6.0f;
	float max_flower_size = 10.0f;
	float child_branch_chance = 5.0f;
	int pref_P = 0;
	int pref_N = 0;
	int pref_K = 0; 
	std::string name;
};
struct Seed {
	std::string name; 
	float value = 0.0f;
	float seed_quality = 0.0f;
	Genetics genetics;
	std::optional<Gender> known_gender = std::nullopt;
};


struct Flower {
	float size; 
	float quality; // 0/100
	float growth_progress; // 0/100
	float target_dry_weight = 0.0f;
	float growth_factor = 1.0f;
	int tier = 3; 
	int quantity = 0;
	FlowerType flower_type;
	DryingStage drying_stage = DryingStage::wet;
	bool has_been_in_dryer = false;
	std::string name;
};
struct Harvest {
	Genetics genetics;
	std::vector<Flower> flowers;
};
         
struct SoilComposition{
	Brand brand;
	SoilAdditive* additives = NULL;
	int additive_count = 0; // for looping and resolving enum
	int N = 0; // Nitrogen 
	int P = 0; // Phosphorus
	int K = 0; // Potassium
	bool in_pot = true; // TODO WIRE THIS UP TO THE PLANTS OR POTS INIT LOGIC 

};
struct GrowthConditions{
	float avg_light = 100.0f; // max light 
	float avg_water_level = 100.0f; // max water
	SoilComposition soil_comp;
};
struct Branch {
	float current_length = 0;
	int depth = 0;
	int parent_index = -1; 
	int child_count = 0;
	float max_length;
};
struct Plant{
	Gender gender;
	Genetics genetics; 
	Lifecycle lifecycle = Lifecycle::seedling;
	std::vector<Flower> flowers; 
	std::vector<Branch> branches;
	int branch_count = 0;
	int flower_count = 0;
	float max_branches = 10.0f;
	int max_child_branches = 5;
	int recursion_depth_limit = 2;
	float pollen_count = 0;
	float branch_growth_rate = 1.0;
	float flower_growth_rate = 1.0;
	float growth_cap = 100.0f;
	float growth_progress = 0; 
	float water_loss_rate = 1.0f;
	float happiness = 100.0f;
	int ticks_since_last_death_check = 0;
	int death_ticks = 0;
	bool dead = false;
	bool harvested = false;
};
struct Pot{
	std::string name;
	float value = 3.25f;
	float water_level = 100.0f;
	std::optional<Plant> plant = std::nullopt; 
	GrowthConditions conditions; 
	bool occupied = false;
};
struct FloatRange {
	float min;
	float max;
};
struct IntRange{
	int min;
	int max;
};
static std::random_device random_device;
static std::mt19937* get_random_gen_ptr( std::random_device& rd = random_device ) {

	static std::mt19937 gen( rd() );
	std::mt19937 *gen_ptr = &gen;
	return gen_ptr;

}
// Fraction of growth_cap at which each stage begins. Loosely based on a
// ~16 week photoperiod grow: ~2 wk seedling, ~5 wk veg, ~1.5 wk preflower
// transition, and flowering taking up roughly the back half of the plant's life.
constexpr float VEG_START       = 0.12f;
constexpr float PREFLOWER_START = 0.45f;
constexpr float FLOWER_START    = 0.55f;
constexpr int DEATH_CHECK_TIMING = 20;
constexpr int DEATH_TICK_LIMIT = 20;
constexpr int GROWTH_CHANCE_CUTOFF = 95;
constexpr int WATER_LEVEL_CUTOFF = 30;
constexpr int NUTRIENT_LEVEL_CUTOFF = 12;

float generate_rand_float( const FloatRange &range ) {

	std::mt19937* genPtr = get_random_gen_ptr();
	std::uniform_real_distribution<float> distrib( range.min, range.max );
	float num = distrib( *genPtr );
	return num;

}

int generate_rand_int( const IntRange &range ) {

	std::mt19937* genPtr = get_random_gen_ptr();
	std::uniform_int_distribution<int> distrib( range.min, range.max );
	int num = distrib( *genPtr );
	return num;

}

float roll_gender_value( const Genetics &genetics ) {

	float calculated_gender_value = generate_rand_float( {0,1} ) * genetics.gender_mult;
	return calculated_gender_value;

}
void update_death_ticks( Plant &plant, int &growth_chance, bool did_plant_grow ) {
	if( !did_plant_grow ) {
		if ( growth_chance < GROWTH_CHANCE_CUTOFF ) {
			plant.death_ticks ++;
		}
	} else {
		if ( plant.death_ticks > 0 ) {
			plant.death_ticks --;
		}
	}
	if ( plant.death_ticks >= DEATH_TICK_LIMIT ) {
		plant.dead = true;
	}
}
Gender determine_plant_gender_based_on_value( float gender_value ) {

	Gender gender;
	if ( gender_value < 0.5f ) {
		gender = Gender::male;
	} else {
		gender = Gender::female;
	}

	return gender;

}
Gender determine_seed_gender( const std::optional<Gender> &known_gender, const Genetics &genetics ) {
	if ( known_gender.has_value() ) {
		return known_gender.value();
	} else {
		return determine_plant_gender_based_on_value( roll_gender_value( genetics ) );
	}
}
bool flower_type_determination_success( Flower &flower ) {

	if ( flower.flower_type == FlowerType::unknown ) {
		throw std::runtime_error( "Flower type set to unknown. Plant gender may be unassigned" );
	}

	return true;

}

FlowerType set_flower_type_based_on_gender( Plant &plant ) {

	if ( plant.gender == Gender::male ) {
		return FlowerType::pollen;
	} else if ( plant.gender == Gender::female ) {
		return FlowerType::bud;
	} 

	return FlowerType::unknown;

}

Plant init_plant( const Genetics &genetics, const std::optional<Gender> &known_gender ) {

	Plant plant;
	plant.max_branches = genetics.branch_mult * plant.max_branches;
	plant.branch_growth_rate = genetics.growth_mult * plant.branch_growth_rate;
	plant.growth_cap = genetics.grow_time;
	plant.water_loss_rate = plant.water_loss_rate / genetics.hardiness_val;
	plant.gender = determine_seed_gender(known_gender,genetics);
	plant.genetics = genetics; 
	float flowering_ticks = ( 1 - FLOWER_START ) * plant.growth_cap / plant.branch_growth_rate;
	plant.flower_growth_rate = genetics.max_flower_size /flowering_ticks;
	return plant; 

}

void add_branch_to_plant( Plant &plant, int depth, int parent_index ) {

	plant.branches.push_back( Branch{0, depth, parent_index,0, plant.genetics.branch_max_length} );
	plant.branch_count ++; 

}

void add_flower_to_plant( Plant &plant ) {

	FlowerType flower_type = set_flower_type_based_on_gender( plant );

	Flower new_flower{
		.size = 0.0f,
		.quality = 0,
		.growth_progress = 0.0f,
		.growth_factor = generate_rand_float( {0.2f, 1.0f} ),
		.tier = 0,
		.quantity = 1,
		.flower_type = flower_type,
		.name = plant.genetics.name
	};
	try{

		if ( flower_type_determination_success( new_flower ) ) {

			plant.flowers.push_back( new_flower );
			plant.flower_count ++;

		}

	} catch ( const std::runtime_error& error ) {
		std::cout << "Error: " << error.what() << std::endl;
	}        

}

void sow_seed( const Seed &seed, Pot &pot ) {
	pot.plant = init_plant( seed.genetics, seed.known_gender );
}


void set_lifecycle_enum( Plant &plant ) {

	float pct = plant.growth_progress / plant.growth_cap;

	Lifecycle stage;
	if      ( pct >= 1.0f )            stage = Lifecycle::harvest;
	else if ( pct >= FLOWER_START )    stage = Lifecycle::flowering;
	else if ( pct >= PREFLOWER_START ) stage = Lifecycle::preflower;
	else if ( pct >= VEG_START )       stage = Lifecycle::vegitative;
	else                               stage = Lifecycle::seedling;

	// stages only ever move forward
	if ( stage > plant.lifecycle ) {
		plant.lifecycle = stage;
	}

}

void roll_and_spawn_children( Plant &plant, int index ) {

	float roll = generate_rand_float( {0.0f, 100.0f} );
	if ( plant.branches[index].depth < plant.recursion_depth_limit && plant.branches[index].child_count < plant.max_child_branches && plant.lifecycle <= Lifecycle::vegitative ) {

		if ( roll <= plant.genetics.child_branch_chance ) {

			plant.branches.push_back( Branch{0, plant.branches[index].depth + 1, index, 0, plant.branches[index].max_length * 0.5f} ); 
			plant.branch_count++;
			plant.branches[index].child_count++;

		}

	}

}

void increment_main_branch_size( Plant &plant, Branch &branch ) {

	float happiness_bonus = ( plant.happiness - 80 )/100;
	float jitter = generate_rand_float( {0.0f, happiness_bonus} );
	if ( plant.happiness >= 50 && plant.lifecycle <= Lifecycle::vegitative ) {

		if ( branch.current_length < branch.max_length ) {

			if ( branch.current_length + plant.branch_growth_rate+ jitter < branch.max_length ) {
				branch.current_length += plant.branch_growth_rate + jitter;
			} else {
				branch.current_length = branch.max_length;
			};

		}        

	}

}

// depth 0 == a main branch off the stem, 1 == its child, etc.
void grow_branch( Plant &plant, int index ) {

	increment_main_branch_size( plant, plant.branches[index] );
	roll_and_spawn_children( plant, index );

}

void grow_flower( Plant &plant ) {
	//Male and female branches of code here are identical but i'm leaving them in case I decide to make male or female growth distinct from one another 
	if ( plant.gender == Gender::male ) {

		for ( size_t i = 0; i < plant.flowers.size(); i++ ) {

			if ( plant.flowers[i].size < plant.genetics.max_flower_size ) {

				plant.flowers[i].growth_progress += 1;
				plant.flowers[i].size += plant.flower_growth_rate * plant.flowers[i].growth_factor;

			}

		}

	} else if ( plant.gender == Gender::female ) {

		for ( size_t i = 0; i < plant.flowers.size(); i++ ) {

			if ( plant.flowers[i].size < plant.genetics.max_flower_size ) {

				plant.flowers[i].growth_progress += 1;
				plant.flowers[i].size += plant.flower_growth_rate * plant.flowers[i].growth_factor;

			}

		}

	}

}

bool branch_roll_pass( const Plant &plant, float roll ) {

	if ( roll <= plant.genetics.branch_chance && plant.branches.size() < static_cast<size_t>( plant.max_branches ) ) {
		return true; 
	} else {
		return false;
	}

};

bool flower_roll( Plant &plant, float roll ) {

	if ( roll <= plant.genetics.flower_chance ) {
		return true;
	} else {
		return false;
	}

}

std::string get_lifecycle_stage( const Plant &plant ) {

	// Mostly for debug right now. Resolves enum to string. 
	switch ( plant.lifecycle ) {

		case( Lifecycle::seedling ): return "Seedling";
		case( Lifecycle::vegitative ): return "Veg";
		case( Lifecycle::preflower ): return "Pre-Flower";
		case( Lifecycle::flowering ): return "Flowering";
		case( Lifecycle::harvest ): return "Harvest";

	}

	return "Error_Unknown_Stage";

}

void grow_all_branches( Plant &plant ) {

	size_t branch_count = plant.branches.size(); //get size before loop in case branches are added during growth
	for ( size_t i = 0; i < branch_count; i++ ) {
		grow_branch( plant, static_cast<int>( i ) );
	}

}

void grow_seedling_stage( Plant &plant ) {

	if ( branch_roll_pass( plant,generate_rand_float( {0.0f,100.0f} ) ) ) {
		add_branch_to_plant( plant, 0, -1 );
	}

	if ( plant.branch_count >= 1 ) {
		grow_all_branches( plant );
	}

}

void grow_preflower_stage( Plant &plant ) {

	if ( flower_roll( plant,generate_rand_float( {0.0f, 100.0f} ) ) ) {
		add_flower_to_plant( plant );
	}

	grow_all_branches( plant );

}

void enforce_plant_growth_cap( Plant &plant ) {

	if ( plant.growth_progress >= plant.growth_cap && plant.lifecycle != Lifecycle::harvest ) {
		plant.growth_progress = plant.growth_cap;
	}

}
bool is_time_for_death_check( Plant &plant ) {
	return DEATH_CHECK_TIMING < plant.ticks_since_last_death_check;
}
bool plant_grows_this_tick( int &calculated_plant_growth_chance ) {
	int roll = generate_rand_int({1,100});
	return roll <= calculated_plant_growth_chance;
}
int calculate_player_nitrate_miss_total( Genetics &genetics, SoilComposition &soil_comp ) {
	int nitrate_miss_total = 0;

	if ( genetics.pref_P != soil_comp.P ) {
		nitrate_miss_total += std::abs( genetics.pref_P - soil_comp.P );
	}
	if ( genetics.pref_N != soil_comp.N ) {
		nitrate_miss_total += std::abs( genetics.pref_N - soil_comp.N );
	}
	if ( genetics.pref_K != soil_comp.K ) {
		nitrate_miss_total += std::abs( genetics.pref_K - soil_comp.K );
	}
	return nitrate_miss_total;
}
std::vector<float> build_growth_chances_vec( std::vector<GrowthFailureResason> &failed_reasons, int &nitrate_miss_total, Pot &pot ) {
	std::vector<float> calculated_growth_chances = {};

	for( auto& reason : failed_reasons ) {

		switch( reason ){

			case( GrowthFailureResason::nitrates ):{
				calculated_growth_chances.push_back( static_cast<float>( std::max ( (GROWTH_CHANCE_CUTOFF - 7 * ( nitrate_miss_total - NUTRIENT_LEVEL_CUTOFF ) ), 0 ) ) );
				break;
			}
			case( GrowthFailureResason::water ):{
				calculated_growth_chances.push_back( GROWTH_CHANCE_CUTOFF * pot.water_level / WATER_LEVEL_CUTOFF );
				break;
			}

		}
	}

	return calculated_growth_chances;
}
std::vector<GrowthFailureResason> build_failed_reasons_vec( int &nitrate_miss_total, Pot &pot ) {

	std::vector<GrowthFailureResason> failed_reasons = {};


	if ( NUTRIENT_LEVEL_CUTOFF < nitrate_miss_total ) {
		failed_reasons.push_back( GrowthFailureResason::nitrates );
	}
	if ( pot.water_level < WATER_LEVEL_CUTOFF ) {
		failed_reasons.push_back( GrowthFailureResason::water );
	}

	return failed_reasons;
}
float find_lowest_growth_chance( std::vector<float> &growth_chances ) {

	float growth_chance = GROWTH_CHANCE_CUTOFF;

	for ( size_t i = 0; i < growth_chances.size(); i++ ) {

		float chance = growth_chances.at( i );

		if ( chance >= 0 ) {
			if ( chance < growth_chance ) {
				growth_chance = chance; 
			}
		}
	}

	return growth_chance;
}
float calculate_growth_chance( Plant &plant, Pot &pot ) {

	float growth_chance = GROWTH_CHANCE_CUTOFF; 

	Genetics &genetics = plant.genetics;
	SoilComposition &soil_comp = pot.conditions.soil_comp;


	int nitrate_miss_total = calculate_player_nitrate_miss_total( genetics, soil_comp );
	std::vector<GrowthFailureResason> failed_reasons = build_failed_reasons_vec( nitrate_miss_total, pot );

	std::vector<float> calculated_growth_chances = build_growth_chances_vec( failed_reasons, nitrate_miss_total, pot );


	for ( size_t i = 0; i < calculated_growth_chances.size(); i++ ) {

		float chance = calculated_growth_chances.at( i );

		if ( chance >= 0 ) {
			if ( chance < growth_chance ) {
				growth_chance = chance; 
			}
		}
	}

	return growth_chance;
}
void grow_plant( Plant &plant ) {

	enforce_plant_growth_cap( plant );

	if ( plant.growth_progress < plant.growth_cap ) {

		plant.growth_progress += plant.branch_growth_rate;

		switch ( plant.lifecycle ) {

			case( Lifecycle::seedling ) : grow_seedling_stage( plant ); break;

			case( Lifecycle::vegitative ) : grow_all_branches( plant ); break;

			case( Lifecycle::preflower ) : grow_preflower_stage( plant ); break;

			case( Lifecycle::flowering ) : grow_all_branches( plant ); grow_flower( plant ); break;

			case( Lifecycle::harvest ) : break;

		}

	}

	set_lifecycle_enum( plant );

};

bool is_within_percent( float target, float current, float percent ) {

	float margin = current/target;
	if ( margin >= percent ) {
		return true;
	} else {
		return false;
	}

}

int resolve_flower_tier( Plant &plant, Flower &flower ) {

	float &max_flower_size = plant.genetics.max_flower_size;
	float top_cutoff = 0.60f;
	float mid_cutoff = 0.25f;
	int index = 0;
	if ( is_within_percent( max_flower_size,flower.size, top_cutoff ) ) {
		index = 0;
	} else if ( is_within_percent( max_flower_size, flower.size, mid_cutoff ) &! is_within_percent( max_flower_size,flower.size, top_cutoff ) ) {
		index = 1;
	} else {
		index = 2;
	}

	flower.tier = index;
	return index;

}

float calculate_average( float total, float count ) {
	return total/count;
}

Flower average_flowers( const std::vector<Flower> &flower_tier ) {

	Flower averaged_flower;

	std::vector<float> flower_attribute_totals( 3 );
	std::vector<float> flower_attribute_averages;
	
	float flower_tier_size = static_cast<float>( flower_tier.size() );

	for ( size_t i = 0; i < flower_tier.size(); i++ ) {

		flower_attribute_totals[0] += flower_tier[i].size;
		flower_attribute_totals[1] += flower_tier[i].quality;
		flower_attribute_totals[2] += flower_tier[i].growth_progress;

	}

	for ( size_t i = 0; i < flower_attribute_totals.size(); i++ ) {
		flower_attribute_averages.push_back( calculate_average( flower_attribute_totals[i], flower_tier_size ) );
	}

	averaged_flower.size = flower_attribute_averages[0];
	averaged_flower.quality = flower_attribute_averages[1];
	averaged_flower.growth_progress = flower_attribute_averages[2];

	averaged_flower.tier = flower_tier[0].tier;
	averaged_flower.name = flower_tier[0].name;
	averaged_flower.flower_type = flower_tier[0].flower_type;

	return averaged_flower;

}

void sort_flower( Plant &plant, std::vector<std::vector<Flower>> &nested_flower_vectors ) {

	for ( size_t i = 0; i < plant.flowers.size(); i++ ) {

		Flower &flower = plant.flowers[i];
		int flower_tier = resolve_flower_tier( plant, flower );
		nested_flower_vectors[flower_tier].push_back( flower );        

	}

}

void push_sorted_flowers_to_average( const std::vector<std::vector<Flower>> &nested_sorted_flower_vectors, std::vector<Flower> &averaged_harvest ) {

	for ( size_t i = 0; i < nested_sorted_flower_vectors.size(); i++ ) {

		if ( nested_sorted_flower_vectors[i].size() >= 1 ) {

			Flower flower = average_flowers( nested_sorted_flower_vectors[i] );
			flower.quantity = static_cast<int>( nested_sorted_flower_vectors[i].size() );
			averaged_harvest.push_back( flower );

		}

	} 

}

void push_averaged_flowers_to_harvest( std::vector<Flower> &flowers, Harvest &harvest ) {

	for ( size_t i = 0; i < flowers.size(); i++ ) {
		harvest.flowers.push_back( flowers[i] );
	}

}

Harvest harvest_plant( Plant plant ) {

	std::vector<std::vector<Flower>> sorted_flower_vectors( 3 );
	std::vector<Flower> averaged_harvest;
	Harvest harvest;
	sort_flower( plant, sorted_flower_vectors );
	push_sorted_flowers_to_average( sorted_flower_vectors,averaged_harvest );
	push_averaged_flowers_to_harvest( averaged_harvest, harvest );
	harvest.genetics = plant.genetics;
	return harvest;

};

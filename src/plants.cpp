#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

enum class Brand {
    MiracleDirt, 
    Vigora,
    Hyponix,
    Antwoods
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
    harvest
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
    float branch_chance = 10.0f;
    float branch_max_length = 6.0f;
    float max_flower_size = 500.0f;
    float child_branch_chance = 5.0f;
    float pref_P;
    float pref_N;
    float pref_K; 
};
struct Seed {
    char* name; 
    float value = 0.0;
    
    float seed_quality = 0;
    Genetics genetics;
};
//fwd declare 
struct Plant;

struct Flower {
    float size; 
    float quality; 
    float growth_progress; 
    Plant* parent_addr = nullptr;
};
struct SoilComposition{
    Brand brand;
    SoilAdditive* additives = NULL;
    int additive_count = 0; // for looping and resolving enum
    float N = 0; // Nitrogen 
    float P = 0; // Phosphorus
    float K = 0; // Potassium

};
struct GrowthConditions{
    float avg_light = 100.0f; // max light 
    float avg_water_level = 100.0f; // max water
    SoilComposition soil_comp;
};
struct Branch {
    float current_length = 0;
    float max_length;
    std::vector<Branch> children;

    Branch(float len, float maxLen) : current_length(len), max_length(maxLen) {}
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
    float cr_water_level = 0.0f;
    float happiness = 100.0f;
};
struct Pot{
    char* name;
    float value;
    float water_level;
    Plant plant; 
    GrowthConditions conditions; 
};
struct FloatRange {
    float min;
    float max;
};
struct IntRange{
    int min;
    int max;
};

static std::mt19937* get_random_gen_ptr(){
    std::random_device rd;
    static std::mt19937 gen(rd());
    std::mt19937 *gen_ptr = &gen;
    return gen_ptr;
}

float generate_rand_float(const FloatRange &range){
    std::mt19937* genPtr = get_random_gen_ptr();
    std::uniform_real_distribution<float> distrib(range.min, range.max);
    float num = distrib(*genPtr);
    return num;
}

int generate_rand_int(const IntRange &range){
    std::mt19937* genPtr = get_random_gen_ptr();
    std::uniform_int_distribution<int> distrib(range.min, range.max);
    int num = distrib(*genPtr);
    return num;
}

float roll_gender_value(const Genetics &genetics){
    float calculated_gender_value = generate_rand_float({0,1}) * genetics.gender_mult;
    return calculated_gender_value;
}

Gender determine_plant_gender_based_on_value(float gender_value){
    Gender gender;
    if(gender_value < 0.5f){
        gender = Gender::male;
    } else {
        gender = Gender::female;
    }
    return gender;
}

Plant init_plant(const Genetics &genetics){
    Plant plant;
    plant.max_branches = genetics.branch_mult * plant.max_branches;
    plant.branch_growth_rate = genetics.growth_mult * plant.branch_growth_rate;
    plant.growth_cap = genetics.grow_time;
    plant.water_loss_rate = plant.water_loss_rate / genetics.hardiness_val;
    plant.gender = determine_plant_gender_based_on_value(roll_gender_value(genetics));
    plant.genetics = genetics; 
    return plant; 
}

void add_branch(Plant &plant){
    plant.branches.push_back(Branch{0, plant.genetics.branch_max_length});
    plant.branch_count ++; 
}
void add_flower(Plant &plant){
    plant.flowers.push_back(Flower{0,0,0,&plant});
    plant.flower_count ++;
}

void sow_seed(const Seed &seed, Pot &pot){
    pot.plant = init_plant(seed.genetics);
}

// Fraction of growth_cap at which each stage begins. Loosely based on a
// ~16 week photoperiod grow: ~2 wk seedling, ~5 wk veg, ~1.5 wk preflower
// transition, and flowering taking up roughly the back half of the plant's life.
constexpr float VEG_START       = 0.12f;
constexpr float PREFLOWER_START = 0.45f;
constexpr float FLOWER_START    = 0.55f;

void set_lifecycle_enum(Plant &plant){
    float pct = plant.growth_progress / plant.growth_cap;

    Lifecycle stage;
    if      (pct >= 1.0f)            stage = Lifecycle::harvest;
    else if (pct >= FLOWER_START)    stage = Lifecycle::flowering;
    else if (pct >= PREFLOWER_START) stage = Lifecycle::preflower;
    else if (pct >= VEG_START)       stage = Lifecycle::vegitative;
    else                             stage = Lifecycle::seedling;

    // stages only ever move forward
    if(stage > plant.lifecycle){
        plant.lifecycle = stage;
    }
}
void increment_main_branch_size(Plant &plant, Branch &branch){
    float jitter = generate_rand_float({0.0f, 100.0f});
    if (plant.happiness >= 50 && plant.lifecycle <= Lifecycle::vegitative){
        if(branch.current_length < branch.max_length){
            if(branch.current_length + (plant.genetics.growth_mult * plant.branch_growth_rate) + jitter < branch.max_length){
                branch.current_length += (plant.genetics.growth_mult * plant.branch_growth_rate) + jitter;
            } else {
                branch.current_length = branch.max_length;
            };
        }        
    }
}
void roll_and_spawn_children(Branch &branch, Plant &plant, int depth){
    float roll = generate_rand_float({0.0f, 100.0f});
    if (depth < plant.recursion_depth_limit && branch.children.size() < static_cast<size_t>(plant.max_child_branches) && plant.lifecycle <= Lifecycle::vegitative) {
        // roll for branch
        if (roll <= plant.genetics.child_branch_chance) {
            // branch success, length 
            branch.children.push_back(Branch{0, branch.max_length * 0.5f}); 
            plant.branch_count++;
        }
    }
}
void grow_branch(Branch &branch, Plant &plant, int depth);

void grow_branch_children(Branch &branch, Plant &plant, int depth){
    if(plant.happiness >= 50){
        if(plant.lifecycle <= Lifecycle::vegitative){
            for (Branch& child : branch.children) {
                grow_branch(child, plant, depth + 1);
            }
        }
    }
}

// depth 0 == a main branch off the stem, 1 == its child, etc.
void grow_branch(Branch& branch, Plant &plant, int depth) {
    roll_and_spawn_children(branch, plant, depth);
    // recurse growth
    grow_branch_children(branch, plant, depth);
    increment_main_branch_size(plant, branch);


}

void grow_flower(Plant &plant){
    if(plant.gender == Gender::male){
        for(size_t i = 0; i < plant.flowers.size(); i++){
            if(plant.flowers[i].size < plant.genetics.max_flower_size){
                plant.flowers[i].growth_progress += 1;
                plant.flowers[i].size += plant.flower_growth_rate;
            }
        }
    } else if(plant.gender == Gender::female){
        for(size_t i = 0; i < plant.flowers.size(); i++){
            if(plant.flowers[i].size < plant.genetics.max_flower_size){
                plant.flowers[i].growth_progress += 1;
                plant.flowers[i].size += plant.flower_growth_rate;
            }
        }
    }
}
bool branch_roll_pass(const Plant &plant, float roll){
    if(roll <= plant.genetics.branch_chance && plant.branches.size() < static_cast<size_t>(plant.max_branches)){
        return true; 
    } else {
        return false;
    }
};
bool flower_roll(Plant &plant, float roll){
    if(roll <= plant.genetics.flower_chance){
        return true;
    } else {
        return false;
    }
}

std::string get_lifecycle_stage(const Plant &plant){
    // Mostly for debug right now. Resolves enum to string. 
    switch(plant.lifecycle){
        case(Lifecycle::seedling): return "Seedling";
        case(Lifecycle::vegitative): return "Veg";
        case(Lifecycle::preflower): return "Pre-Flower";
        case(Lifecycle::flowering): return "Flowering";
        case(Lifecycle::harvest): return "Harvest";

    }
    return "Error_Unknown_Stage";
}
void grow_all_branches(Plant &plant){
    for(size_t i = 0; i < plant.branches.size(); i++){
        grow_branch((plant.branches)[i], plant,0);
    }
}
void grow_seedling_stage(Plant &plant){
    if(branch_roll_pass(plant,generate_rand_float({0.0f,100.0f}))){
        add_branch(plant);
    }
    if(plant.branch_count >= 1){
        grow_all_branches(plant);
    }
}
void grow_preflower_stage(Plant &plant){
    if(flower_roll(plant,generate_rand_float({0.0f, 100.0f}))){
        add_flower(plant);
    }
    grow_all_branches(plant);
}
void enforce_plant_growth_cap(Plant &plant){
    if(plant.growth_progress >= plant.growth_cap && plant.lifecycle != Lifecycle::harvest){
        plant.growth_progress = plant.growth_cap;
    }
}

void grow_plant(Plant &plant){
    enforce_plant_growth_cap(plant);

    if (plant.growth_progress < plant.growth_cap){
        plant.growth_progress += plant.branch_growth_rate;

        switch(plant.lifecycle){
            case(Lifecycle::seedling) : grow_seedling_stage(plant); break;

            case(Lifecycle::vegitative) : grow_all_branches(plant); break;

            case(Lifecycle::preflower) : grow_preflower_stage(plant); break;

            case(Lifecycle::flowering) : grow_all_branches(plant); grow_flower(plant); break;

            case(Lifecycle::harvest) : break;
        }
    }
    set_lifecycle_enum(plant);
};




int main(){
    char pot_name[] = "Test Pot";
    float pot_value = 5.0f;
    // init obj

    Pot pot;
    pot.name = pot_name;
    pot.value = pot_value;
    Genetics genetics;
    SoilComposition soil_comp;
    GrowthConditions conditions;
    Seed seed; 
    seed.genetics = genetics;
    sow_seed(seed, pot);

    // select enum
    soil_comp.brand = Brand::MiracleDirt;    
    conditions.soil_comp = soil_comp;

    pot.conditions = conditions;

    auto last_tick = Clock::now();
    bool running = true; 


    while(running) {
        auto now = Clock::now();
        
        if(now-last_tick >= 20ms) {
            last_tick = now;
            grow_plant(pot.plant);
        }

        std::this_thread::sleep_for(10ms);
        if(pot.plant.lifecycle == Lifecycle::harvest){
            running = false;
        }
    }
    std::cout <<"Branch[0].size: " << pot.plant.branches[0].current_length << std::endl;
    std::cout << "Flower Count " << pot.plant.flower_count << std::endl;
};
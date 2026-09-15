#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

static float GROWTH_AMOUNT = 1.0f;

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
    float growth_mult = 1;
    float size_mult = 1.0f;
    float value_mult = 1.0f;
    float quality_mult = 1.0f;
    float gender_mult = 1.0f;
    float branch_mult = 1.0f;
    float hardiness_val = 1.0f;
    float bud_chance = 1.0f;
    float branch_chance = 10.0f;
    float branch_max_length = 6.0f;
    float child_branch_chance = 5.0f;
    float pref_P;
    float pref_N;
    float pref_K; 
};
struct Seed {
    char* name; 
    float value = 0.0;
    float grow_time = 100.0f;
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
    std::vector<Flower> buds; 
    std::vector<Branch> branches;
    int branch_count = 0;
    int bud_count = 0;
    int max_branches = 10;
    int max_child_branches = 5;
    int reccursion_depth = 2;
    float pollen_count = 0;
    float branch_growth_rate = 1.0;
    float bud_growth_rate = 1.0;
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
float rand_float(std::mt19937& gen, float lo, float hi){
    std::uniform_real_distribution<float> distrib(lo, hi);
    float num = distrib(gen);
    return num; 
};
int rand_int(std::mt19937& gen, int lo, int hi){
    std::uniform_int_distribution<int> distrib(lo, hi);
    int num = distrib(gen);
    return num; 
};
void sew_seed(Seed &seed, Pot &pot, std::mt19937& gen){
    // Takes in a Seed object and imparts its "genetics" on a new Plant object
    Plant plant; 
    
    float gender_iv = rand_float(gen,0,1) * seed.genetics.gender_mult;
    // Decide branch count
    plant.max_branches = seed.genetics.branch_mult * plant.max_branches;
    // Decide growth rate 
    plant.branch_growth_rate = seed.genetics.growth_mult * plant.branch_growth_rate;
    plant.growth_cap = seed.grow_time;
    // Decide water loss rate
    plant.water_loss_rate = seed.genetics.hardiness_val / plant.water_loss_rate;
    // Implant genetics 
    plant.genetics = seed.genetics;
    // Decide Plant Gender    

    if(gender_iv < 0.5f){
        plant.gender = Gender::male;
    } else {
        plant.gender = Gender::female;
    } 

    pot.plant = plant; 
};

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
// depth 0 == a main branch off the stem, 1 == its child, etc.
void grow_branch(Branch& branch, Plant &plant, std::mt19937& gen, int depth) {
    float branch_growth_amount = 0.20f;
    float roll = rand_float(gen, 0, 100);
    float happiness_boost = plant.happiness/100;
    float jitter = rand_float(gen,0,happiness_boost);
    // spawn branch roll
    if (depth < plant.reccursion_depth && branch.children.size() < static_cast<size_t>(plant.max_child_branches) && plant.lifecycle <= Lifecycle::vegitative) {
        // roll for branch
        if (roll <= plant.genetics.child_branch_chance) {
            // branch success, length 
            branch.children.push_back(Branch{0, branch.max_length * 0.5f}); // child branch gets half the max size of a parent 
            plant.branch_count++;
        }
    }
    // branch growth
    if(plant.happiness >= 50 && plant.lifecycle != Lifecycle::harvest && plant.lifecycle != Lifecycle::preflower && plant.lifecycle != Lifecycle::flowering){
        for (Branch& child : branch.children) {
            grow_branch(child, plant, gen, depth + 1);
        }
    }
    // branch growth cap
    if (plant.happiness >= 50 && plant.lifecycle <= Lifecycle::vegitative){
        if(branch.current_length < branch.max_length){
            if(branch.current_length + (plant.genetics.growth_mult * branch_growth_amount) + jitter < branch.max_length){
                branch.current_length += (plant.genetics.growth_mult * branch_growth_amount) + jitter;
            } else {
                branch.current_length = branch.max_length;
            };
        }        
    }


}

void grow_flower(Plant &plant){
    if(plant.gender == Gender::male){
        for(int i = 0; i < plant.buds.size(); i++){
            plant.buds[i].growth_progress += 1;
            plant.buds[i].size += plant.bud_growth_rate;
        }
    } else if(plant.gender == Gender::female){
        for(int i = 0; i < plant.buds.size(); i++){
            plant.buds[i].growth_progress += 1;
            plant.buds[i].size += plant.bud_growth_rate;
        }
    }
}
bool branch_roll(Plant &plant, float roll){
    if(roll <= plant.genetics.branch_chance && plant.branches.size() < static_cast<size_t>(plant.max_branches)){
        return true; 
    } else {
        return false;
    }
};
bool bud_roll(Plant &plant, float roll){
    if(roll <= plant.genetics.bud_chance){
        return true;
    } else {
        return false;
    }
}
void init_branch(Plant &plant){
    plant.branches.push_back(Branch{0, plant.genetics.branch_max_length});
    plant.branch_count ++; 
};
void init_bud(Plant &plant){
    plant.buds.push_back(Flower{0,0,0,&plant});
}

std::string get_lifecycle_stage(Plant plant){
    // Mostly for debug right now. Resolves enum to string. 
    switch(plant.lifecycle){
        case(Lifecycle::seedling): return "Seedling";
        case(Lifecycle::vegitative): return "Veg";
        case(Lifecycle::preflower): return "Pre-Flower";
        case(Lifecycle::flowering): return "Flowering";
        case(Lifecycle::harvest): return "Harvest";

    }
}
void grow_plant(Plant &plant, std::mt19937& gen){
    if(plant.growth_progress >= plant.growth_cap){
        plant.growth_progress = plant.growth_cap;
        set_lifecycle_enum(plant);
    }
    if (plant.growth_progress < plant.growth_cap){

        set_lifecycle_enum(plant);

        plant.growth_progress += plant.branch_growth_rate;
        //Stages: see VEG_START / PREFLOWER_START / FLOWER_START above set_lifecycle_enum
        if(plant.lifecycle == Lifecycle::seedling){
            // first branches appear
            float roll = rand_float(gen, 0, 100);
            // if roll passed 
            if(branch_roll(plant, roll)){
                // init a branch using genetics
                init_branch(plant);
            }
            // roll and grow all branches + children recursively 
            for(size_t i = 0; i < plant.branches.size(); i++){
                grow_branch((plant.branches)[i], plant, gen, 0);
            }
        }

        if(plant.lifecycle == Lifecycle::vegitative){
            for(size_t i = 0; i < plant.branches.size(); i++){
                grow_branch((plant.branches)[i], plant, gen, 0);
            }
        }
        if(plant.lifecycle == Lifecycle::preflower){
            for(size_t i = 0; i < plant.branches.size(); i++){
                grow_branch((plant.branches)[i], plant, gen, 0);
            }
            float roll = rand_float(gen, 0, 100);
            if(bud_roll(plant,roll)){
                init_bud(plant);
                plant.bud_count ++;
            }
        }
        if(plant.lifecycle == Lifecycle::flowering){
            for(size_t i = 0; i < plant.branches.size(); i++){
                grow_branch((plant.branches)[i], plant, gen, 0);
            }
            grow_flower(plant);
        }
        if(plant.branch_count>=1){
            // DEBUG 
            std::vector<float> branch_sizes;  
            std::cout << "Branch Count: " << plant.branch_count << std::endl;
            std::cout << "Lifecycle Stage --> " << get_lifecycle_stage(plant) << std::endl;
            if(static_cast<int>(plant.growth_progress) % 10 == 0){
                std::cout << "growth progress: " << plant.growth_progress << std::endl; 
            }
        }

        if(plant.bud_count >= 1){
            std::cout << "Flower Size -> " << plant.buds[0].size << std::endl; 
        }
    }
};


int main(){

    char pot_name[] = "Test Pot";
    float pot_value = 5.0f;
    // init obj
    std::random_device rd;
    std::mt19937 gen(rd());
    Pot pot;
    Genetics genetics;
    SoilComposition soil_comp;
    GrowthConditions conditions;
    Seed seed; 
    seed.genetics = genetics;
    sew_seed(seed, pot, gen);

    std::vector<Branch> branches;
    pot.plant.branches = branches;
    // select enum
    soil_comp.brand = Brand::MiracleDirt;    

    pot.conditions = conditions;

    auto last_tick = Clock::now();
    bool running = true; 


    while(running) {
        auto now = Clock::now();
        
        if(now-last_tick >= 20ms) {
            last_tick = now;
            grow_plant(pot.plant, gen);
        }

        std::this_thread::sleep_for(10ms);
        if(pot.plant.lifecycle == Lifecycle::harvest){
            running = false;
        }
    }
    std::cout << "Flower Count " << pot.plant.bud_count << std::endl;
};
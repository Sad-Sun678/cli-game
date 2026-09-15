# plants.cpp TODO

Line numbers are as of 2026-09-14 and will drift as you edit — go by function name.

## 1. Get it compiling
- [x] Finish or comment out `grow_pollen` (half-written `for` loop)
- [x] `make plants` builds

Changed bud struct to a Flower so as to not have to make a male Pollen equivilant struct. not really needed properties would be about the same and added a male female check to grow bud and grow pollen  

## 2. Gender (#6)
- [x] Pass `std::mt19937& gen` into `sew_seed`
- [x] Replace the always-male check with a roll, e.g. `rand_float(gen, 0, 1) < 0.5f * genetics.gender_mult`
- [x] Flowering step in `grow_plant`: `if female -> grow_bud, else -> grow_pollen` (guard at the call site) ** see note above -- added 

## 3. Branch growth (#5)
- [ ] `grow_branch`: let length grow in `vegitative` too, not only `seedling`
- [ ] `grow_branch`: only roll for child branches in seedling/veg (currently splits during flowering)

## 4. Pointer -> reference conversion
- [ ] `Plant::branches`: `std::vector<Branch>*` -> `std::vector<Branch>`
- [ ] Delete the local `branches` vector + pointer assignment in `main`
- [ ] `Plant *plant` -> `Plant& plant` (and `->` -> `.`) in:
  - [ ] `set_lifecycle_enum`
  - [ ] `grow_branch`
  - [ ] `grow_bud`
  - [ ] `grow_pollen`
  - [ ] `branch_roll`
  - [ ] `bud_roll`
  - [ ] `init_branch`
  - [ ] `init_bud`
  - [ ] `get_lifecycle_stage`
  - [ ] `grow_plant`
- [ ] `sew_seed`: `Seed *seed` -> `const Seed& seed`
- [ ] Fix every call site (what am I holding / what does it want?) — let `make plants` errors find them
- [ ] Ask Claude to review the conversion

## 5. Quick fixes
- [ ] `grow_bud`: remove the no-op `buds[i].growth_progress;` line
- [ ] `grow_bud`: cap bud `size`
- [ ] `sew_seed`: `water_loss_rate` is inverted -> `water_loss_rate / hardiness_val`
- [ ] `get_lifecycle_stage`: add `return "Unknown";` after the switch
- [ ] `main`: `conditions.soil_comp = soil_comp;` before `pot.conditions = conditions;`
- [ ] `grow_branch`: `0.5` -> `0.5f`

## 6. Cleanups
- [ ] Remove `Bud::parent_addr` (then `struct Plant;` forward declaration can go too)
- [ ] Replace `branch_count` / `bud_count` / `pollen_count` with `.size()`
- [ ] Default-initialize `Genetics::pref_P/N/K`
- [ ] `Seed::name` / `Pot::name` -> `std::string`; give `Pot::value` / `water_level` defaults
- [ ] `main`: fixed RNG seed while testing, e.g. `std::mt19937 gen(12345);`

## Next feature: buds on branches
- [ ] `Branch` gets its own `std::vector<Bud> buds`
- [ ] Preflower: bud sites rolled per branch, count scales with branch length
- [ ] Flowering: buds grow toward a cap (affected by happiness, genetics, branch depth)
- [ ] Harvest: walk the branch tree and total up yield (size x quality)
- [ ] Later: water / light / NPK feed into `happiness`

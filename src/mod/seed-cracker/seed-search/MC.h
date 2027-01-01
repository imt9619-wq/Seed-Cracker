//
// Created by imt96 on 15/12/2026.
//

#pragma once
#include <stdexcept>
#include <cmath>
#include <compare>
#include <string>
#include <unordered_map>
#include <initializer_list>
#include "mc/world/level/BlockPos.h"

namespace MC {

struct BlockPos {
    int32_t x = 0;
    int32_t y = 0;
    int32_t z = 0;

    auto operator<=>(const BlockPos&) const = default;
    template <typename FloatT>
    static BlockPos fromFloat(const FloatT (&pos)[3]) noexcept {
        return {
            static_cast<int32_t>(std::floor(pos[0])),
            static_cast<int32_t>(std::floor(pos[1])),
            static_cast<int32_t>(std::floor(pos[2]))
        };
    }
    constexpr BlockPos() = default;
    constexpr BlockPos(int32_t x, int32_t y, int32_t z) noexcept : x(x), y(y), z(z) {}
    explicit constexpr BlockPos(const ::BlockPos& pos) noexcept : x(pos.x), y(pos.y), z(pos.z) {}

    constexpr BlockPos& operator=(const ::BlockPos& pos) noexcept {
        x = pos.x;
        y = pos.y;
        z = pos.z;
        return *this;
    }

    constexpr int32_t& operator[](const int i) noexcept {
        return (&x)[i];
    }
    constexpr const int32_t& operator[](const int i) const noexcept {
        return (&x)[i];
    }

    constexpr int32_t* data() noexcept {
        return &x;
    }
    [[nodiscard]] constexpr const int32_t* data() const noexcept {
        return &x;
    }

    constexpr BlockPos operator+(const BlockPos& o) const noexcept {
        return {x + o.x, y + o.y, z + o.z};
    }
    constexpr BlockPos operator-(const BlockPos& o) const noexcept {
        return {x - o.x, y - o.y, z - o.z};
    }
};

inline int floor_div(const int a, const int b) {
    int res = a / b;
    if (a % b != 0 && a < 0 ^ b < 0) res--;
    return res;
}

inline int sq(const int i) {
    return i*i;
}

struct STParams {
    int c_spacing;
    int c_sep;
    uint64_t c_salt;
    int c_triangular;
    // Uniform offsets are equally likely, so the odds are range^2.
    // Triangular offsets peak at the region center: the most common 1D
    // offset has 2*range-1 of the range^2 rolls, so those odds are smaller.
    [[nodiscard]] int paramsOdd() const {
        const int range = c_spacing - c_sep;
        if (!c_triangular) {
            return sq(range);
        }
        const int peakWays = range * 2 - 1;
        const int64_t total = static_cast<int64_t>(range) * range;
        return static_cast<int>(total * total / (static_cast<int64_t>(peakWays) * peakWays));
    }
};

enum class StructureType {
    Village,
    Outpost,
    DesertTemple,
    JungleTemple,
    WitchHut,
    BuriedTreasure
};

constexpr STParams toSTParams(const StructureType st) {
    switch (st) {
        case StructureType::Village:
            return {.c_spacing = 34, .c_sep = 8, .c_salt = 10387312ULL, .c_triangular = 1};
        case StructureType::Outpost:
            return {.c_spacing = 80, .c_sep = 24, .c_salt = 165745296ULL, .c_triangular = 1};
        case StructureType::DesertTemple:
            return {.c_spacing = 32, .c_sep = 8, .c_salt = 14357617ULL, .c_triangular = 0};
        case StructureType::JungleTemple:
            return {.c_spacing = 32, .c_sep = 8, .c_salt = 14357617ULL, .c_triangular = 0};
        case StructureType::WitchHut:
            return {.c_spacing = 32, .c_sep = 8, .c_salt = 14357617ULL, .c_triangular = 0};
        case StructureType::BuriedTreasure:
            return {.c_spacing = 4, .c_sep = 2, .c_salt = 16842397ULL, .c_triangular = 1};
        default:
            throw std::runtime_error("No Structure Type is matched.");
    }
}


// Trail ruins, trial chambers, and abandoned camps share Java's 48-bit LCG.
// The top 16 bits of the world seed do not move their start chunks.
enum class JavaLCGType {
    TrialChamber,
    TrailRuins,
    AbandonedCamp
};

constexpr STParams toSTParams(const JavaLCGType st) {
    switch (st) {
        case JavaLCGType::TrialChamber:
            return {.c_spacing = 34, .c_sep = 12, .c_salt = 94251327ULL, .c_triangular = 0};
        case JavaLCGType::TrailRuins:
            return {.c_spacing = 34, .c_sep = 8, .c_salt = 83469867ULL, .c_triangular = 0};
        case JavaLCGType::AbandonedCamp:
            return {.c_spacing = 37, .c_sep = 8, .c_salt = 91231127ULL, .c_triangular = 0};
        default:
            throw std::runtime_error("No Java LCG structure type is matched.");
    }
}
struct Lower32BitSample {
    StructureType type{};
    BlockPos pos{};
    int chunkWithin = 0;

    bool operator==(Lower32BitSample const&) const = default;
};

struct JavaLCGSample {
    JavaLCGType type{};
    BlockPos pos{};
    int chunkWithin = 0;

    bool operator==(JavaLCGSample const&) const = default;
};

enum class BiomeType : int32_t {
    none = -1,
    ocean = 0,
    plains = 1,
    desert = 2,
    mountains = 3,
    extremeHills = mountains,
    extreme_hills = mountains,
    windswept_hills = mountains,
    forest = 4,
    taiga = 5,
    swamp = 6,
    swampland = swamp,
    river = 7,
    nether_wastes = 8,
    hell = nether_wastes,
    the_end = 9,
    sky = the_end,
    frozen_ocean = 10,
    frozenOcean = frozen_ocean,
    frozen_river = 11,
    frozenRiver = frozen_river,
    snowy_tundra = 12,
    icePlains = snowy_tundra,
    ice_plains = snowy_tundra,
    snowy_plains = snowy_tundra,
    snowy_mountains = 13,
    iceMountains = snowy_mountains,
    mushroom_fields = 14,
    mushroomIsland = mushroom_fields,
    mushroom_field_shore = 15,
    mushroomIslandShore = mushroom_field_shore,
    beach = 16,
    desert_hills = 17,
    desertHills = desert_hills,
    wooded_hills = 18,
    forestHills = wooded_hills,
    taiga_hills = 19,
    taigaHills = taiga_hills,
    mountain_edge = 20,
    extremeHillsEdge = mountain_edge,
    jungle = 21,
    jungle_hills = 22,
    jungleHills = jungle_hills,
    jungle_edge = 23,
    jungleEdge = jungle_edge,
    sparse_jungle = jungle_edge,
    deep_ocean = 24,
    deepOcean = deep_ocean,
    stone_shore = 25,
    stoneBeach = stone_shore,
    stony_shore = stone_shore,
    snowy_beach = 26,
    coldBeach = snowy_beach,
    birch_forest = 27,
    birchForest = birch_forest,
    birch_forest_hills = 28,
    birchForestHills = birch_forest_hills,
    dark_forest = 29,
    roofedForest = dark_forest,
    roofed_forest = dark_forest,
    snowy_taiga = 30,
    coldTaiga = snowy_taiga,
    snowy_taiga_hills = 31,
    coldTaigaHills = snowy_taiga_hills,
    giant_tree_taiga = 32,
    megaTaiga = giant_tree_taiga,
    mega_taiga = giant_tree_taiga,
    old_growth_pine_taiga = giant_tree_taiga,
    giant_tree_taiga_hills = 33,
    megaTaigaHills = giant_tree_taiga_hills,
    wooded_mountains = 34,
    extremeHillsPlus = wooded_mountains,
    windswept_forest = wooded_mountains,
    savanna = 35,
    savanna_plateau = 36,
    savannaPlateau = savanna_plateau,
    badlands = 37,
    mesa = badlands,
    wooded_badlands_plateau = 38,
    mesaPlateau_F = wooded_badlands_plateau,
    wooded_badlands = wooded_badlands_plateau,
    badlands_plateau = 39,
    mesaPlateau = badlands_plateau,
    small_end_islands = 40,
    end_midlands = 41,
    end_highlands = 42,
    end_barrens = 43,
    warm_ocean = 44,
    warmOcean = warm_ocean,
    lukewarm_ocean = 45,
    lukewarmOcean = lukewarm_ocean,
    cold_ocean = 46,
    coldOcean = cold_ocean,
    deep_warm_ocean = 47,
    warmDeepOcean = deep_warm_ocean,
    deep_lukewarm_ocean = 48,
    lukewarmDeepOcean = deep_lukewarm_ocean,
    deep_cold_ocean = 49,
    coldDeepOcean = deep_cold_ocean,
    deep_frozen_ocean = 50,
    frozenDeepOcean = deep_frozen_ocean,
    seasonal_forest = 51,
    rainforest = 52,
    shrubland = 53,
    the_void = 127,
    sunflower_plains = 129,
    desert_lakes = 130,
    gravelly_mountains = 131,
    windswept_gravelly_hills = gravelly_mountains,
    flower_forest = 132,
    taiga_mountains = 133,
    swamp_hills = 134,
    ice_spikes = 140,
    modified_jungle = 149,
    modified_jungle_edge = 151,
    tall_birch_forest = 155,
    old_growth_birch_forest = tall_birch_forest,
    tall_birch_hills = 156,
    dark_forest_hills = 157,
    snowy_taiga_mountains = 158,
    giant_spruce_taiga = 160,
    old_growth_spruce_taiga = giant_spruce_taiga,
    giant_spruce_taiga_hills = 161,
    modified_gravelly_mountains = 162,
    shattered_savanna = 163,
    windswept_savanna = shattered_savanna,
    shattered_savanna_plateau = 164,
    eroded_badlands = 165,
    modified_wooded_badlands_plateau = 166,
    modified_badlands_plateau = 167,
    bamboo_jungle = 168,
    bamboo_jungle_hills = 169,
    soul_sand_valley = 170,
    crimson_forest = 171,
    warped_forest = 172,
    basalt_deltas = 173,
    dripstone_caves = 174,
    lush_caves = 175,
    meadow = 177,
    grove = 178,
    snowy_slopes = 179,
    jagged_peaks = 180,
    frozen_peaks = 181,
    stony_peaks = 182,
    deep_dark = 183,
    mangrove_swamp = 184,
    cherry_grove = 185,
    pale_garden = 186,
    sulfur_caves = 187,
    dappled_forest = 188
};

// Lower rank means rarer. Used to check stronger biome samples first.
inline const std::unordered_map<BiomeType, int> BiomeTypeRarity{
    {BiomeType::none, 0},
    {BiomeType::the_void, 0},
    {BiomeType::mushroom_fields, 0},
    {BiomeType::mushroom_field_shore, 0},
    {BiomeType::ice_spikes, 0},
    {BiomeType::pale_garden, 0},
    {BiomeType::cherry_grove, 0},
    {BiomeType::mangrove_swamp, 0},
    {BiomeType::eroded_badlands, 0},
    {BiomeType::deep_dark, 0},
    {BiomeType::jungle, 1},
    {BiomeType::jungle_hills, 1},
    {BiomeType::bamboo_jungle, 1},
    {BiomeType::bamboo_jungle_hills, 1},
    {BiomeType::modified_jungle, 1},
    {BiomeType::modified_jungle_edge, 1},
    {BiomeType::badlands, 1},
    {BiomeType::wooded_badlands_plateau, 1},
    {BiomeType::badlands_plateau, 1},
    {BiomeType::modified_wooded_badlands_plateau, 1},
    {BiomeType::modified_badlands_plateau, 1},
    {BiomeType::sunflower_plains, 1},
    {BiomeType::desert_lakes, 1},
    {BiomeType::gravelly_mountains, 1},
    {BiomeType::flower_forest, 1},
    {BiomeType::taiga_mountains, 1},
    {BiomeType::swamp_hills, 1},
    {BiomeType::tall_birch_forest, 1},
    {BiomeType::tall_birch_hills, 1},
    {BiomeType::dark_forest_hills, 1},
    {BiomeType::snowy_taiga_mountains, 1},
    {BiomeType::giant_spruce_taiga, 1},
    {BiomeType::giant_spruce_taiga_hills, 1},
    {BiomeType::modified_gravelly_mountains, 1},
    {BiomeType::shattered_savanna, 1},
    {BiomeType::shattered_savanna_plateau, 1},
    {BiomeType::dripstone_caves, 1},
    {BiomeType::lush_caves, 1},
    {BiomeType::sulfur_caves, 1},
    {BiomeType::seasonal_forest, 1},
    {BiomeType::rainforest, 1},
    {BiomeType::shrubland, 1},
    {BiomeType::desert, 2},
    {BiomeType::mountains, 2},
    {BiomeType::swamp, 2},
    {BiomeType::frozen_ocean, 2},
    {BiomeType::frozen_river, 2},
    {BiomeType::snowy_tundra, 2},
    {BiomeType::snowy_mountains, 2},
    {BiomeType::desert_hills, 2},
    {BiomeType::mountain_edge, 2},
    {BiomeType::jungle_edge, 2},
    {BiomeType::stone_shore, 2},
    {BiomeType::snowy_beach, 2},
    {BiomeType::birch_forest, 2},
    {BiomeType::birch_forest_hills, 2},
    {BiomeType::dark_forest, 2},
    {BiomeType::snowy_taiga, 2},
    {BiomeType::snowy_taiga_hills, 2},
    {BiomeType::giant_tree_taiga, 2},
    {BiomeType::giant_tree_taiga_hills, 2},
    {BiomeType::wooded_mountains, 2},
    {BiomeType::savanna, 2},
    {BiomeType::savanna_plateau, 2},
    {BiomeType::warm_ocean, 2},
    {BiomeType::deep_warm_ocean, 2},
    {BiomeType::deep_frozen_ocean, 2},
    {BiomeType::meadow, 2},
    {BiomeType::grove, 2},
    {BiomeType::snowy_slopes, 2},
    {BiomeType::jagged_peaks, 2},
    {BiomeType::frozen_peaks, 2},
    {BiomeType::stony_peaks, 2},
    {BiomeType::dappled_forest, 2},
    {BiomeType::nether_wastes, 2},
    {BiomeType::soul_sand_valley, 2},
    {BiomeType::crimson_forest, 2},
    {BiomeType::warped_forest, 2},
    {BiomeType::basalt_deltas, 2},
    {BiomeType::the_end, 2},
    {BiomeType::small_end_islands, 2},
    {BiomeType::end_midlands, 2},
    {BiomeType::end_highlands, 2},
    {BiomeType::end_barrens, 2},
    {BiomeType::forest, 3},
    {BiomeType::taiga, 3},
    {BiomeType::river, 3},
    {BiomeType::beach, 3},
    {BiomeType::wooded_hills, 3},
    {BiomeType::taiga_hills, 3},
    {BiomeType::deep_ocean, 3},
    {BiomeType::lukewarm_ocean, 3},
    {BiomeType::cold_ocean, 3},
    {BiomeType::deep_lukewarm_ocean, 3},
    {BiomeType::deep_cold_ocean, 3},
    {BiomeType::ocean, 4},
    {BiomeType::plains, 4},
};

inline int biomeRarityRank(const BiomeType biome) {
    auto const it = BiomeTypeRarity.find(biome);
    return it == BiomeTypeRarity.end() ? 3 : it->second;
}

// Looks up both ways: a name gives its enum value, and an enum value gives
// the first name listed for it.
template<typename Enum>
class NameBimap {
public:
    using Entry = std::pair<std::string, Enum>;

    NameBimap(std::initializer_list<Entry> entries) {
        for (auto const& [name, type] : entries) {
            fromName_.emplace(name, type);
            fromType_.emplace(type, name);
        }
    }

    [[nodiscard]] std::unordered_map<std::string, Enum>::const_iterator find(std::string const& name) const {
        return fromName_.find(name);
    }

    [[nodiscard]] std::unordered_map<std::string, Enum>::const_iterator end() const {
        return fromName_.end();
    }

    [[nodiscard]] std::string const& nameOf(Enum type) const {
        static constexpr std::string unknown = "unknown";
        auto const it = fromType_.find(type);
        return it == fromType_.end() ? unknown : it->second;
    }

private:
    std::unordered_map<std::string, Enum> fromName_;
    std::unordered_map<Enum, std::string> fromType_;
};

using BiomeNameBimap = NameBimap<BiomeType>;
using StructureNameBimap = NameBimap<StructureType>;
using JavaLCGNameBimap = NameBimap<JavaLCGType>;

inline const StructureNameBimap StructureTypeFromName{
    {"Village", StructureType::Village},
    {"Outpost", StructureType::Outpost},
    {"DesertTemple", StructureType::DesertTemple},
    {"JungleTemple", StructureType::JungleTemple},
    {"WitchHut", StructureType::WitchHut},
    {"BuriedTreasure", StructureType::BuriedTreasure}
};

inline const JavaLCGNameBimap JavaLCGTypeFromName{
    {"TrialChamber", JavaLCGType::TrialChamber},
    {"TrailRuins", JavaLCGType::TrailRuins},
    {"AbandonedCamp", JavaLCGType::AbandonedCamp}
};

inline const BiomeNameBimap BiomeTypeFromName{
    {"ocean", BiomeType::ocean},
    {"minecraft:ocean", BiomeType::ocean},
    {"plains", BiomeType::plains},
    {"minecraft:plains", BiomeType::plains},
    {"desert", BiomeType::desert},
    {"minecraft:desert", BiomeType::desert},
    {"extreme_hills", BiomeType::mountains},
    {"minecraft:extreme_hills", BiomeType::mountains},
    {"mountains", BiomeType::mountains},
    {"minecraft:mountains", BiomeType::mountains},
    {"windswept_hills", BiomeType::mountains},
    {"minecraft:windswept_hills", BiomeType::mountains},
    {"forest", BiomeType::forest},
    {"minecraft:forest", BiomeType::forest},
    {"taiga", BiomeType::taiga},
    {"minecraft:taiga", BiomeType::taiga},
    {"swampland", BiomeType::swamp},
    {"minecraft:swampland", BiomeType::swamp},
    {"swamp", BiomeType::swamp},
    {"minecraft:swamp", BiomeType::swamp},
    {"river", BiomeType::river},
    {"minecraft:river", BiomeType::river},
    {"hell", BiomeType::nether_wastes},
    {"minecraft:hell", BiomeType::nether_wastes},
    {"nether_wastes", BiomeType::nether_wastes},
    {"minecraft:nether_wastes", BiomeType::nether_wastes},
    {"the_end", BiomeType::the_end},
    {"minecraft:the_end", BiomeType::the_end},
    {"legacy_frozen_ocean", BiomeType::frozen_ocean},
    {"minecraft:legacy_frozen_ocean", BiomeType::frozen_ocean},
    {"frozen_ocean", BiomeType::frozen_ocean},
    {"minecraft:frozen_ocean", BiomeType::frozen_ocean},
    {"frozen_river", BiomeType::frozen_river},
    {"minecraft:frozen_river", BiomeType::frozen_river},
    {"ice_plains", BiomeType::snowy_tundra},
    {"minecraft:ice_plains", BiomeType::snowy_tundra},
    {"snowy_tundra", BiomeType::snowy_tundra},
    {"minecraft:snowy_tundra", BiomeType::snowy_tundra},
    {"snowy_plains", BiomeType::snowy_tundra},
    {"minecraft:snowy_plains", BiomeType::snowy_tundra},
    {"ice_mountains", BiomeType::snowy_mountains},
    {"minecraft:ice_mountains", BiomeType::snowy_mountains},
    {"snowy_mountains", BiomeType::snowy_mountains},
    {"minecraft:snowy_mountains", BiomeType::snowy_mountains},
    {"mushroom_island", BiomeType::mushroom_fields},
    {"minecraft:mushroom_island", BiomeType::mushroom_fields},
    {"mushroom_fields", BiomeType::mushroom_fields},
    {"minecraft:mushroom_fields", BiomeType::mushroom_fields},
    {"mushroom_island_shore", BiomeType::mushroom_field_shore},
    {"minecraft:mushroom_island_shore", BiomeType::mushroom_field_shore},
    {"mushroom_field_shore", BiomeType::mushroom_field_shore},
    {"minecraft:mushroom_field_shore", BiomeType::mushroom_field_shore},
    {"beach", BiomeType::beach},
    {"minecraft:beach", BiomeType::beach},
    {"desert_hills", BiomeType::desert_hills},
    {"minecraft:desert_hills", BiomeType::desert_hills},
    {"forest_hills", BiomeType::wooded_hills},
    {"minecraft:forest_hills", BiomeType::wooded_hills},
    {"wooded_hills", BiomeType::wooded_hills},
    {"minecraft:wooded_hills", BiomeType::wooded_hills},
    {"taiga_hills", BiomeType::taiga_hills},
    {"minecraft:taiga_hills", BiomeType::taiga_hills},
    {"extreme_hills_edge", BiomeType::mountain_edge},
    {"minecraft:extreme_hills_edge", BiomeType::mountain_edge},
    {"mountain_edge", BiomeType::mountain_edge},
    {"minecraft:mountain_edge", BiomeType::mountain_edge},
    {"jungle", BiomeType::jungle},
    {"minecraft:jungle", BiomeType::jungle},
    {"jungle_hills", BiomeType::jungle_hills},
    {"minecraft:jungle_hills", BiomeType::jungle_hills},
    {"jungle_edge", BiomeType::jungle_edge},
    {"minecraft:jungle_edge", BiomeType::jungle_edge},
    {"sparse_jungle", BiomeType::jungle_edge},
    {"minecraft:sparse_jungle", BiomeType::jungle_edge},
    {"deep_ocean", BiomeType::deep_ocean},
    {"minecraft:deep_ocean", BiomeType::deep_ocean},
    {"stone_beach", BiomeType::stone_shore},
    {"minecraft:stone_beach", BiomeType::stone_shore},
    {"stone_shore", BiomeType::stone_shore},
    {"minecraft:stone_shore", BiomeType::stone_shore},
    {"stony_shore", BiomeType::stone_shore},
    {"minecraft:stony_shore", BiomeType::stone_shore},
    {"cold_beach", BiomeType::snowy_beach},
    {"minecraft:cold_beach", BiomeType::snowy_beach},
    {"snowy_beach", BiomeType::snowy_beach},
    {"minecraft:snowy_beach", BiomeType::snowy_beach},
    {"birch_forest", BiomeType::birch_forest},
    {"minecraft:birch_forest", BiomeType::birch_forest},
    {"birch_forest_hills", BiomeType::birch_forest_hills},
    {"minecraft:birch_forest_hills", BiomeType::birch_forest_hills},
    {"roofed_forest", BiomeType::dark_forest},
    {"minecraft:roofed_forest", BiomeType::dark_forest},
    {"dark_forest", BiomeType::dark_forest},
    {"minecraft:dark_forest", BiomeType::dark_forest},
    {"cold_taiga", BiomeType::snowy_taiga},
    {"minecraft:cold_taiga", BiomeType::snowy_taiga},
    {"snowy_taiga", BiomeType::snowy_taiga},
    {"minecraft:snowy_taiga", BiomeType::snowy_taiga},
    {"cold_taiga_hills", BiomeType::snowy_taiga_hills},
    {"minecraft:cold_taiga_hills", BiomeType::snowy_taiga_hills},
    {"snowy_taiga_hills", BiomeType::snowy_taiga_hills},
    {"minecraft:snowy_taiga_hills", BiomeType::snowy_taiga_hills},
    {"mega_taiga", BiomeType::giant_tree_taiga},
    {"minecraft:mega_taiga", BiomeType::giant_tree_taiga},
    {"giant_tree_taiga", BiomeType::giant_tree_taiga},
    {"minecraft:giant_tree_taiga", BiomeType::giant_tree_taiga},
    {"old_growth_pine_taiga", BiomeType::giant_tree_taiga},
    {"minecraft:old_growth_pine_taiga", BiomeType::giant_tree_taiga},
    {"mega_taiga_hills", BiomeType::giant_tree_taiga_hills},
    {"minecraft:mega_taiga_hills", BiomeType::giant_tree_taiga_hills},
    {"giant_tree_taiga_hills", BiomeType::giant_tree_taiga_hills},
    {"minecraft:giant_tree_taiga_hills", BiomeType::giant_tree_taiga_hills},
    {"extreme_hills_plus_trees", BiomeType::wooded_mountains},
    {"minecraft:extreme_hills_plus_trees", BiomeType::wooded_mountains},
    {"wooded_mountains", BiomeType::wooded_mountains},
    {"minecraft:wooded_mountains", BiomeType::wooded_mountains},
    {"windswept_forest", BiomeType::wooded_mountains},
    {"minecraft:windswept_forest", BiomeType::wooded_mountains},
    {"savanna", BiomeType::savanna},
    {"minecraft:savanna", BiomeType::savanna},
    {"savanna_plateau", BiomeType::savanna_plateau},
    {"minecraft:savanna_plateau", BiomeType::savanna_plateau},
    {"mesa", BiomeType::badlands},
    {"minecraft:mesa", BiomeType::badlands},
    {"badlands", BiomeType::badlands},
    {"minecraft:badlands", BiomeType::badlands},
    {"mesa_plateau_stone", BiomeType::wooded_badlands_plateau},
    {"minecraft:mesa_plateau_stone", BiomeType::wooded_badlands_plateau},
    {"wooded_badlands_plateau", BiomeType::wooded_badlands_plateau},
    {"minecraft:wooded_badlands_plateau", BiomeType::wooded_badlands_plateau},
    {"wooded_badlands", BiomeType::wooded_badlands_plateau},
    {"minecraft:wooded_badlands", BiomeType::wooded_badlands_plateau},
    {"mesa_plateau", BiomeType::badlands_plateau},
    {"minecraft:mesa_plateau", BiomeType::badlands_plateau},
    {"badlands_plateau", BiomeType::badlands_plateau},
    {"minecraft:badlands_plateau", BiomeType::badlands_plateau},
    {"small_end_islands", BiomeType::small_end_islands},
    {"minecraft:small_end_islands", BiomeType::small_end_islands},
    {"end_midlands", BiomeType::end_midlands},
    {"minecraft:end_midlands", BiomeType::end_midlands},
    {"end_highlands", BiomeType::end_highlands},
    {"minecraft:end_highlands", BiomeType::end_highlands},
    {"end_barrens", BiomeType::end_barrens},
    {"minecraft:end_barrens", BiomeType::end_barrens},
    {"warm_ocean", BiomeType::warm_ocean},
    {"minecraft:warm_ocean", BiomeType::warm_ocean},
    {"lukewarm_ocean", BiomeType::lukewarm_ocean},
    {"minecraft:lukewarm_ocean", BiomeType::lukewarm_ocean},
    {"cold_ocean", BiomeType::cold_ocean},
    {"minecraft:cold_ocean", BiomeType::cold_ocean},
    {"deep_warm_ocean", BiomeType::deep_warm_ocean},
    {"minecraft:deep_warm_ocean", BiomeType::deep_warm_ocean},
    {"deep_lukewarm_ocean", BiomeType::deep_lukewarm_ocean},
    {"minecraft:deep_lukewarm_ocean", BiomeType::deep_lukewarm_ocean},
    {"deep_cold_ocean", BiomeType::deep_cold_ocean},
    {"minecraft:deep_cold_ocean", BiomeType::deep_cold_ocean},
    {"deep_frozen_ocean", BiomeType::deep_frozen_ocean},
    {"minecraft:deep_frozen_ocean", BiomeType::deep_frozen_ocean},
    {"seasonal_forest", BiomeType::seasonal_forest},
    {"minecraft:seasonal_forest", BiomeType::seasonal_forest},
    {"rainforest", BiomeType::rainforest},
    {"minecraft:rainforest", BiomeType::rainforest},
    {"shrubland", BiomeType::shrubland},
    {"minecraft:shrubland", BiomeType::shrubland},
    {"the_void", BiomeType::the_void},
    {"minecraft:the_void", BiomeType::the_void},
    {"sunflower_plains", BiomeType::sunflower_plains},
    {"minecraft:sunflower_plains", BiomeType::sunflower_plains},
    {"desert_mutated", BiomeType::desert_lakes},
    {"minecraft:desert_mutated", BiomeType::desert_lakes},
    {"desert_lakes", BiomeType::desert_lakes},
    {"minecraft:desert_lakes", BiomeType::desert_lakes},
    {"extreme_hills_mutated", BiomeType::gravelly_mountains},
    {"minecraft:extreme_hills_mutated", BiomeType::gravelly_mountains},
    {"gravelly_mountains", BiomeType::gravelly_mountains},
    {"minecraft:gravelly_mountains", BiomeType::gravelly_mountains},
    {"windswept_gravelly_hills", BiomeType::gravelly_mountains},
    {"minecraft:windswept_gravelly_hills", BiomeType::gravelly_mountains},
    {"flower_forest", BiomeType::flower_forest},
    {"minecraft:flower_forest", BiomeType::flower_forest},
    {"taiga_mutated", BiomeType::taiga_mountains},
    {"minecraft:taiga_mutated", BiomeType::taiga_mountains},
    {"taiga_mountains", BiomeType::taiga_mountains},
    {"minecraft:taiga_mountains", BiomeType::taiga_mountains},
    {"swampland_mutated", BiomeType::swamp_hills},
    {"minecraft:swampland_mutated", BiomeType::swamp_hills},
    {"swamp_hills", BiomeType::swamp_hills},
    {"minecraft:swamp_hills", BiomeType::swamp_hills},
    {"ice_plains_spikes", BiomeType::ice_spikes},
    {"minecraft:ice_plains_spikes", BiomeType::ice_spikes},
    {"ice_spikes", BiomeType::ice_spikes},
    {"minecraft:ice_spikes", BiomeType::ice_spikes},
    {"jungle_mutated", BiomeType::modified_jungle},
    {"minecraft:jungle_mutated", BiomeType::modified_jungle},
    {"modified_jungle", BiomeType::modified_jungle},
    {"minecraft:modified_jungle", BiomeType::modified_jungle},
    {"jungle_edge_mutated", BiomeType::modified_jungle_edge},
    {"minecraft:jungle_edge_mutated", BiomeType::modified_jungle_edge},
    {"modified_jungle_edge", BiomeType::modified_jungle_edge},
    {"minecraft:modified_jungle_edge", BiomeType::modified_jungle_edge},
    {"birch_forest_mutated", BiomeType::tall_birch_forest},
    {"minecraft:birch_forest_mutated", BiomeType::tall_birch_forest},
    {"tall_birch_forest", BiomeType::tall_birch_forest},
    {"minecraft:tall_birch_forest", BiomeType::tall_birch_forest},
    {"old_growth_birch_forest", BiomeType::tall_birch_forest},
    {"minecraft:old_growth_birch_forest", BiomeType::tall_birch_forest},
    {"birch_forest_hills_mutated", BiomeType::tall_birch_hills},
    {"minecraft:birch_forest_hills_mutated", BiomeType::tall_birch_hills},
    {"tall_birch_hills", BiomeType::tall_birch_hills},
    {"minecraft:tall_birch_hills", BiomeType::tall_birch_hills},
    {"roofed_forest_mutated", BiomeType::dark_forest_hills},
    {"minecraft:roofed_forest_mutated", BiomeType::dark_forest_hills},
    {"dark_forest_hills", BiomeType::dark_forest_hills},
    {"minecraft:dark_forest_hills", BiomeType::dark_forest_hills},
    {"cold_taiga_mutated", BiomeType::snowy_taiga_mountains},
    {"minecraft:cold_taiga_mutated", BiomeType::snowy_taiga_mountains},
    {"snowy_taiga_mountains", BiomeType::snowy_taiga_mountains},
    {"minecraft:snowy_taiga_mountains", BiomeType::snowy_taiga_mountains},
    {"redwood_taiga_mutated", BiomeType::giant_spruce_taiga},
    {"minecraft:redwood_taiga_mutated", BiomeType::giant_spruce_taiga},
    {"giant_spruce_taiga", BiomeType::giant_spruce_taiga},
    {"minecraft:giant_spruce_taiga", BiomeType::giant_spruce_taiga},
    {"old_growth_spruce_taiga", BiomeType::giant_spruce_taiga},
    {"minecraft:old_growth_spruce_taiga", BiomeType::giant_spruce_taiga},
    {"redwood_taiga_hills_mutated", BiomeType::giant_spruce_taiga_hills},
    {"minecraft:redwood_taiga_hills_mutated", BiomeType::giant_spruce_taiga_hills},
    {"giant_spruce_taiga_hills", BiomeType::giant_spruce_taiga_hills},
    {"minecraft:giant_spruce_taiga_hills", BiomeType::giant_spruce_taiga_hills},
    {"extreme_hills_plus_trees_mutated", BiomeType::modified_gravelly_mountains},
    {"minecraft:extreme_hills_plus_trees_mutated", BiomeType::modified_gravelly_mountains},
    {"modified_gravelly_mountains", BiomeType::modified_gravelly_mountains},
    {"minecraft:modified_gravelly_mountains", BiomeType::modified_gravelly_mountains},
    {"savanna_mutated", BiomeType::shattered_savanna},
    {"minecraft:savanna_mutated", BiomeType::shattered_savanna},
    {"shattered_savanna", BiomeType::shattered_savanna},
    {"minecraft:shattered_savanna", BiomeType::shattered_savanna},
    {"windswept_savanna", BiomeType::shattered_savanna},
    {"minecraft:windswept_savanna", BiomeType::shattered_savanna},
    {"savanna_plateau_mutated", BiomeType::shattered_savanna_plateau},
    {"minecraft:savanna_plateau_mutated", BiomeType::shattered_savanna_plateau},
    {"shattered_savanna_plateau", BiomeType::shattered_savanna_plateau},
    {"minecraft:shattered_savanna_plateau", BiomeType::shattered_savanna_plateau},
    {"mesa_bryce", BiomeType::eroded_badlands},
    {"minecraft:mesa_bryce", BiomeType::eroded_badlands},
    {"eroded_badlands", BiomeType::eroded_badlands},
    {"minecraft:eroded_badlands", BiomeType::eroded_badlands},
    {"mesa_plateau_stone_mutated", BiomeType::modified_wooded_badlands_plateau},
    {"minecraft:mesa_plateau_stone_mutated", BiomeType::modified_wooded_badlands_plateau},
    {"modified_wooded_badlands_plateau", BiomeType::modified_wooded_badlands_plateau},
    {"minecraft:modified_wooded_badlands_plateau", BiomeType::modified_wooded_badlands_plateau},
    {"mesa_plateau_mutated", BiomeType::modified_badlands_plateau},
    {"minecraft:mesa_plateau_mutated", BiomeType::modified_badlands_plateau},
    {"modified_badlands_plateau", BiomeType::modified_badlands_plateau},
    {"minecraft:modified_badlands_plateau", BiomeType::modified_badlands_plateau},
    {"bamboo_jungle", BiomeType::bamboo_jungle},
    {"minecraft:bamboo_jungle", BiomeType::bamboo_jungle},
    {"bamboo_jungle_hills", BiomeType::bamboo_jungle_hills},
    {"minecraft:bamboo_jungle_hills", BiomeType::bamboo_jungle_hills},
    {"soulsand_valley", BiomeType::soul_sand_valley},
    {"minecraft:soulsand_valley", BiomeType::soul_sand_valley},
    {"soul_sand_valley", BiomeType::soul_sand_valley},
    {"minecraft:soul_sand_valley", BiomeType::soul_sand_valley},
    {"crimson_forest", BiomeType::crimson_forest},
    {"minecraft:crimson_forest", BiomeType::crimson_forest},
    {"warped_forest", BiomeType::warped_forest},
    {"minecraft:warped_forest", BiomeType::warped_forest},
    {"basalt_deltas", BiomeType::basalt_deltas},
    {"minecraft:basalt_deltas", BiomeType::basalt_deltas},
    {"dripstone_caves", BiomeType::dripstone_caves},
    {"minecraft:dripstone_caves", BiomeType::dripstone_caves},
    {"lush_caves", BiomeType::lush_caves},
    {"minecraft:lush_caves", BiomeType::lush_caves},
    {"meadow", BiomeType::meadow},
    {"minecraft:meadow", BiomeType::meadow},
    {"grove", BiomeType::grove},
    {"minecraft:grove", BiomeType::grove},
    {"snowy_slopes", BiomeType::snowy_slopes},
    {"minecraft:snowy_slopes", BiomeType::snowy_slopes},
    {"jagged_peaks", BiomeType::jagged_peaks},
    {"minecraft:jagged_peaks", BiomeType::jagged_peaks},
    {"frozen_peaks", BiomeType::frozen_peaks},
    {"minecraft:frozen_peaks", BiomeType::frozen_peaks},
    {"stony_peaks", BiomeType::stony_peaks},
    {"minecraft:stony_peaks", BiomeType::stony_peaks},
    {"deep_dark", BiomeType::deep_dark},
    {"minecraft:deep_dark", BiomeType::deep_dark},
    {"mangrove_swamp", BiomeType::mangrove_swamp},
    {"minecraft:mangrove_swamp", BiomeType::mangrove_swamp},
    {"cherry_grove", BiomeType::cherry_grove},
    {"minecraft:cherry_grove", BiomeType::cherry_grove},
    {"pale_garden", BiomeType::pale_garden},
    {"minecraft:pale_garden", BiomeType::pale_garden},
    {"sulfur_caves", BiomeType::sulfur_caves},
    {"minecraft:sulfur_caves", BiomeType::sulfur_caves},
    {"dappled_forest", BiomeType::dappled_forest},
    {"minecraft:dappled_forest", BiomeType::dappled_forest},
};

struct Upper32BitSample {
    BlockPos pos{};
    BiomeType biome = BiomeType::none;

    bool operator==(Upper32BitSample const&) const = default;
};

} // namespace MC

# Fuel Catalog Provenance

## Scope

This repo now carries a checked-in Scott/Burgan standard fuel catalog at [`data/fuel/scott_burgan_40_verified.csv`](../data/fuel/scott_burgan_40_verified.csv). The wildfire runtime does not parse that CSV at startup. Instead, `src/fuel.cpp` contains a compiled mirror of the same rows and the test suite verifies that the source-backed runtime fields still match the checked-in dataset.

The goal of this file is to keep the boundary explicit between:

- standard-source values adopted from the Scott/Burgan catalog
- deterministic unit conversions or summary fields used by this engine
- project-specific heuristic extensions still required by the current realtime runtime

## Primary Sources

Canonical source document:

- Scott, Joe H.; Burgan, Robert E. 2005. *Standard fire behavior fuel models: a comprehensive set for use with Rothermel's surface fire spread model.* USDA Forest Service RMRS-GTR-153. Official PDF: `https://www.fs.usda.gov/rm/pubs_series/rmrs/gtr/rmrs_gtr153.pdf`

Relevant sections from that report:

- Table 1: standard fuel model numbering, including the nonburnable IDs used by FARSITE/Behave-family tooling
- Table 7: loads, SAV values, fuel bed depth, heat content, dead moisture of extinction, and dynamic/static classification for the 40 burnable Scott/Burgan models
- the model description pages: names and characteristic SAV values for each standard model
- the nonburnable model section: NB1, NB2, NB3, NB8, and NB9 descriptions

## Canonical Dataset Shape

The checked-in CSV stores the standard IDs and the source values the runtime needs to preserve provenance:

- `id`, `code`, `name`
- `family`
- `is_dynamic`
- `dead_1h_ton_ac`, `dead_10h_ton_ac`, `dead_100h_ton_ac`
- `live_herb_ton_ac`, `live_woody_ton_ac`
- `dead_1h_savr_ft_inv`, `live_herb_savr_ft_inv`, `live_woody_savr_ft_inv`
- `characteristic_savr_ft_inv`
- `fuel_bed_depth_ft`
- `heat_content_btu_lb`
- `dead_moisture_of_extinction_pct`

The CSV intentionally stores the source values in source units so the transcription remains auditable against RMRS-GTR-153.

## Runtime Field Mapping

Fields in `FuelModel` fall into three provenance groups.

### Direct Standard-Source Fields

These are direct transcriptions with unit conversion only:

- `id`
- `code`
- `name`
- `dynamic_herbaceous`
- `dead_1h_load_kgpm2`
- `dead_10h_load_kgpm2`
- `dead_100h_load_kgpm2`
- `live_herb_load_kgpm2`
- `live_woody_load_kgpm2`
- `fuel_bed_depth_m`
- `heat_content_dead_kjpkg`
- `heat_content_live_kjpkg`
- `dead_moisture_of_extinction`

Unit conversions used in `src/fuel.cpp`:

- `1 ton/ac = 0.224170231 kg/m^2`
- `1 ft = 0.3048 m`
- `1 ft^-1 = 3.2808399 m^-1`
- `1 BTU/lb = 2.3260002 kJ/kg`
- percentages are stored as `[0, 1]` fractions in the runtime

### Standard-Source Summary Field Used By This Engine

The current engine stores a single `savr_inv_m` field rather than separate dead/live SAV values. That runtime field is populated from the standard model-page `characteristic_savr_ft_inv` value and converted to inverse meters.

The raw dead/live SAV columns are still retained in the CSV so the source transcription remains complete even though the runtime uses the single characteristic value.

### Project-Scoped Defaults Or Heuristic Extensions

The current realtime runtime still requires fields that are not part of the Scott/Burgan table itself. Those remain explicit project heuristics in `src/fuel.cpp`:

- `particle_density_kgpm3`
- `total_mineral_content`
- `effective_mineral_content`
- `live_moisture_of_extinction`
- `wind_adjustment_open`
- `wind_adjustment_sheltered`
- `retardant_sensitivity`
- `water_sensitivity`
- `flaming_consumption_fraction`
- `burn_duration_s`
- `foliar_moisture_pct`
- `crown_loading_depth_m`
- `canopy_heat_content_kjpkg`
- `max_length_to_breadth`
- `line_breach_intensity_kwpm`
- `line_breach_exponent`
- `acceleration_tau_s`
- `spotting_potential`
- `spread_rate_adjustment`

Current rule for those fields:

- use source-backed Scott/Burgan values where they exist
- use deterministic family-based heuristics where the current runtime still needs an extra field
- keep `spread_rate_adjustment` explicit and family-based for the current runtime so the performance-bounded heuristics remain visible instead of being buried inside undocumented code paths

## Nonburnable Handling

The standard nonburnable IDs represented in the checked-in dataset are:

- `91 / NB1` urban/developed
- `92 / NB2` snow/ice
- `93 / NB3` agricultural
- `98 / NB8` open water
- `99 / NB9` bare ground

The runtime also preserves legacy internal ID `0` because existing synthetic fixtures and demo landscapes use it for nonburnable corridors. That ID is not a Scott/Burgan standard model. In this repo it is an explicit alias that maps to the runtime behavior of `99 / NB9`.

## Validation Contract

Phase 1 validation now expects:

- the checked-in CSV and compiled runtime table to stay aligned for source-backed fields
- catalog tests to cover standard IDs plus the `0` alias
- benchmark and digest baselines to be refreshed when catalog changes land

If the source transcription changes in the future, update both:

- [`data/fuel/scott_burgan_40_verified.csv`](../data/fuel/scott_burgan_40_verified.csv)
- `src/fuel.cpp`

and keep the tests green before updating the benchmark baseline docs.


# Model notes

This implementation is meant to be **more accurate without giving up real-time interaction on consumer hardware**.

## Included model features

### Surface spread
- Rothermel-style no-wind/no-slope spread
- vectoring of wind and slope contributions
- ellipse-based projection from head fire to arbitrary front normals
- blended open/sheltered wind adjustment via canopy cover

### Moisture
- 1h / 10h / 100h dead fuel moisture fields
- live herbaceous and live woody moisture fields
- wetting/drying equilibrium relaxation
- rain as a saturating wetting pulse
- dynamic herbaceous curing into the dead pool

### Crown linkage
- Van Wagner-style crown initiation threshold
- Cruz-style active/passive crown spread transition
- canopy cover, canopy base height, canopy bulk density, and foliar moisture inputs

### Interventions
- dozer lines as intensity-dependent barriers
- retardant as a longer-lived chemical suppression overlay
- water/hose treatment as a short-lived wetting overlay
- spotting ignitions are still allowed to cross line/barrier treatments when the landing cell can ignite

### Spotting
- stochastic, event-based spotting
- driven by edge intensity, wind speed, crown participation, and a fuel-specific spotting potential
- landing ignition probability reduced by high dead fuel moisture, water, retardant, and barriers

## Still simplified

The engine is still not a CFD or coupled atmosphere model. Important simplifications remain:

- the fuel catalog is **approximate FBFM40-compatible**, not a verbatim Scott/Burgan numeric transcription
- spotting distances and rates are calibrated heuristics, not a full Albini ember transport model
- moisture fields are spatially resolved but still use light-weight timelag relaxation instead of a full Nelson-class moisture model
- heat transfer, convection, and plume feedback are represented only indirectly through semi-empirical spread terms
- no ember size spectrum or explicit firebrand lofting physics
- no fuel consumption submodel beyond burn fraction / duration and intensity decay

## Best next upgrades that still fit the realtime budget

1. replace the approximate fuel catalog with verified Scott/Burgan parameter tables
2. calibrate spotting distance/rate distributions against observed case studies
3. make moisture updating active-tile aware for very large domains
4. add terrain channelling and lee-wind sheltering corrections
5. add optional ensemble / Monte Carlo mode
6. add import/export adapters for LANDFIRE-style landscape rasters
7. add an MTT backend for fast large-batch planning while keeping the current backend for live incident interaction

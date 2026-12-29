## Context

P03.8 delivers two complete evacuation trips with identical damage scores. At rooftop height its widget shader gives the silhouetted funnel little response to light. The physical sun sits to the right of the road. The flat road's mirror direction misses that sun during pursuit. A controlled 1080p collapse exceeded 16.67 ms at worst despite a 5.27 ms P95.

## Goals / Non-Goals

Show where the storm touches the street and how it is lit. Preserve the next target, movement, every simulation result and reduced motion. Character art, a new district and a full volumetric fluid simulation remain separate work.

## Decisions

- Give the sorted batch a dedicated translucent unlit material. Multiply neutral density atlas samples by linear vertex light, soften depth intersections and vary the pattern independently from parcel size. Approximate self-shadow with local density and world sun direction, keeping a distinct shaded interior while orbiting. Ray marching would increase overdraw and complicate this comparison.
- Use the same paved rectangles as the road builder. Blend the spray locally across their edges. Keep wind and time driven by play so a pause freezes the effect. Keep the cloud bank separate. Shape a warm break around azimuth −9 degrees and sample the corresponding lobe with the world reflection vector, water coverage and roughness. Avoid a screen-space stripe, a second sun or a full scene capture.
- The first shoulder and field captures showed bright, smooth ground around the elevator. Use a separate world-anchored soil graph with fine gravel, clods, wheel wear and moisture variation. Preserve existing road geometry and collision. Fade fine detail with distance to keep aerial travel stable. A uniform roughness change alone would still leave the foreground without scale.
- Record independent thread and GPU samples in uncaptured trials. Render and GPU values can arrive late. Preserve the wall-clock series for trend comparisons and never add timings across concurrent queues. Report gaps, unsupported devices and sample counts. Vary resolution to check attribution.
- Preserve prior authored assets through targeted commandlet switches. Validate the cooked material, runtime inputs and appearance in Shipping. Keep offline checks and previous deliveries.

## Risks / Trade-offs

Near intersections can lose density, and raised highlights can hide road marks. Compare frames 40, 72, 110, 225 and 331 with the same prior route, both width states and off-axis views. Inspect the two zoom limits, reduced motion and pause. Tune from actual footage and report unresolved differences. Profile on the same PC and keep measurement overhead visible in elapsed results.

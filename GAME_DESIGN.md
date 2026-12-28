# Tornado Inc

**Working title · Game design and visual direction**

You are the tornado. You have three minutes of open sky. A street full of timber shops can fall in one wide pass. Across the tracks, a concrete grain elevator will take most of your remaining time. As you turn toward it, the sirens stop. The town has already evacuated.

The ambition is a photorealistic 3D destruction game where each storm is a race against time and the campaign is a race against human adaptation. The ultimate objective is human extinction. The player steers every storm. The world remembers how each one struck.

The owner approved **C, continuous dynamic zoom**, and iterative development with playable checkpoints. The images are visual targets. Specific timings, mechanics, story beats and performance budgets remain proposals until tested. Follow the [checkpoint roadmap](docs/CHECKPOINTS.md) for the path from a simple street to a full campaign.

## Two ways to see the storm

### A · The Crossing

![Close pursuit over a rain-soaked Plains town](concepts/the-crossing.png)

Follow just above the rooftops, offset so the funnel occupies the left third. Low sunlight on wet asphalt leads the eye toward the grain silos. A bus heads out of town. On the red workshop, a sheet of roofing lifts at one corner, peels off and exposes the rafters. Keep the road ahead visible through the spray. This view needs to sell the weight of a single roof.

### B · The Divide

![Aerial steering over a river city at blue hour](concepts/the-divide.png)

Look steeply down over a city split by a river. A dark scar through amber streetlights marks the last pass. Follow the avenue to sweep several blocks or cross the bridge to challenge a reinforced district. The moving headlights show which neighborhoods are emptying. This view needs to make the next turn obvious.

**C · Approved camera.** Both views belong to the same live storm. Let players zoom continuously from rooftop pursuit to aerial steering in every playable district. Preserve heading, ground contact, steering response and the running clock throughout. Test both extremes on the same street. Tune framing, zoom speed and motion comfort if players lose their bearings.

## The next ten seconds

1. **Read the route.** The countdown, wind speed and active chain stay at the edges. Roof shape, exposed beams and reinforced shutters communicate resistance. Optional icons clarify material and damage state.
2. **Shape the funnel.** Widen to sweep light buildings or concentrate to apply sustained force to one structure. Changing width takes time. Wind pitch and the debris skirt signal the transition. Steering carries momentum, with enough control to circle back.
3. **Feel the break.** Fasteners chatter, timber cracks and a low thump marks structural failure. A short rising sound and a pulse on the multiplier acknowledge each new collapse within the chain window. A building scores once. Repeated fragments earn nothing. Offer separate volume and intensity controls.
4. **See the consequences.** People interrupt errands, seek shelter or board buses. Drivers reroute around wreckage. A blocked street changes the escape route. A failed power district goes dark. Preserve these outcomes through camera changes.

## A world that learns

After each storm, a regional map shows damage, survivors, evacuation coverage and reconstruction. Spend earned energy on a wider reach, faster concentration or longer storm life. Preview the next defense before choosing where to strike. Repeated wide passes lead to strapped roofs. Repeated concentrated attacks prompt earlier evacuation around major landmarks. Return to see crews rebuilding and test a different tactic.

Start on the Plains, advance to river ports, then face fortified metropolitan regions. Later, test hail or flash floods as consequences of the parent storm. Keep the tornado under direct control throughout.

Short radio reports follow a forecaster who first recognizes that storms are revisiting rebuilt towns. Local warnings grow into a worldwide shelter network. At the end of the final season, the surviving population and the reach of that network determine the closing broadcast.

- **Dead Air.** No survivors remain. A weather station reads an automated forecast into silence.
- **Islands.** Scattered settlements survive beyond the reach of a broken network. A handheld radio finds another voice.
- **All Clear.** The connected shelters endure. The forecaster signs off as the last storm dissipates.

## First two playables

### P01 · Wind test

Start with a simple Windows street. Steer, zoom, break props and score before the clock runs out. Include pause, retry and quit. Deliver a standalone build as soon as this loop works, then continue developing while the owner plays.

### P02 · The Crossing

Build one three-minute run in The Crossing for Windows PC, followed by one return visit. Include a row of timber shops, a reinforced elevator, a shelter, a bus route and one upgrade choice. Start with a simple local objective of collapsing three shops or the elevator before time expires. Show the resulting defense change on the return visit. Reserve the river city and full campaign for later.

Test with a packaged build. A first-time player should be able to locate the funnel, steer to a chosen building, tell why it held or failed and identify the defense that changed. Verify both routes can win, time expiry ends play, pausing freezes the clock, and restart clears the previous run's debris. Repeat with audio muted and camera movement reduced.

## Controls, menus and accessibility

- **Navigation.** Offer tutorial, campaign, continue, settings and quit. In play, support pause, resume, restart and return to menu. Save progress between storms and persist settings across launches.
- **Input.** Try WASD to steer, mouse to orbit, wheel to zoom and two keys to adjust width. Support full keyboard, mouse and controller rebinding, conflict resolution, reset, per-axis sensitivity, inversion, dead zones and hold or toggle actions.
- **Comfort.** Provide scalable text and HUD, high contrast, symbols alongside color, captioned radio and directional sound cues, independent audio buses, reduced flashes, adjustable shake and motion blur, and a relaxed timer option.
- **Display.** Test windowed, borderless and fullscreen modes from 1080p through 4K and ultrawide. Include resolution scale, upscaling, frame cap, VSync, quality presets and individual effects controls. Revert unconfirmed display changes.

## Technical direction

Start from [Epic's Unreal Engine 5.9 release](https://www.unrealengine.com/news/unreal-engine-5-9-is-now-available). Verify the latest stable UE5 patch at kickoff and pin the tested version. Keep experimental features optional.

Use one wind field to drive movement, structural stress, foliage, spray and sound. Test [Chaos Geometry Collections](https://dev.epicgames.com/documentation/unreal-engine/destruction-overview) for staged failures, Niagara for fine debris, volumetric clouds for the storm ceiling and MetaSounds for reactive audio. Evaluate Nanite on intact scenery and Lumen for changing light. Use cheaper distant damage states, cap active debris and preserve gameplay outcomes across quality levels.

Propose 60 FPS at 1080p on a reference PC to be selected. Measure CPU and GPU frame times, memory and stutters during the largest collapse and fastest zoom. Record hardware and settings before setting a shipping target.

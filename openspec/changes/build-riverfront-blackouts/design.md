## Context

The Crossing pairs a low pursuit with an oblique planning view. The Divide needs a longer view, a dark scar through a luminous city and a decision the player can understand during continuous steering. The reference is [The Divide](../../../concepts/the-divide.png). The current street owns its own sun, blockers, workshop debris and bus. Leaving them alive beside a new scene could produce overlapping lighting, invisible collisions and unrelated scoring.

## Goals / Non-Goals

Deliver a real second district that rewards a change of tactics within the same three minutes. Verify two distinct routes, recoverable mistakes, a failed attack, persistence through zoom, readable motion, offline packaging and comparable low and high runs. The full regional save and adaptation loop belongs to the campaign. This build keeps direct selection for practicing the new district.

## Decisions

### One live district

Select the district from the title screen. Create only the selected simulation, lighting and scene. A fresh Entry world at a title transition is acceptable. Orbit, steering, zoom and quality changes must stay in the same live world. Preserve the existing modes, tests, controls and settings. Keep shared storm and feedback code independent of the town's workshop, bus and active street. Choose bounds, sky, surface response and camera parameters from the active location.

### A playable fork

Use metres in design and centimetres in engine. X points forward, Y to the right. Start at (−120, 0). Pair warehouse eaves at X = −84, −36, 12, 60 and Y = ±10. Place a fork at (60, 34). Follow the avenue to the north refuge at (160, −8) or take the cable-stayed bridge to (60, 224). Reinforce yard wings at (36, 248) and (84, 248). Put feeder houses at (50, 48) and (50, 228). Keep approach lanes clear of their standing footprints. The current 15 m/s storm and 2.5 m/s crawl put a wide sweep at ten metres near the threshold for stripping a roof without taking its frame. Tune with actual play and keep concentrated wind necessary at reinforced sites.

### Race the transfer

Use stable IDs and fixed steps independent of camera and quality. Apply damage, resolve power, advance traffic, then consume one-shot rewards. Award warehouse and yard collapses once, with a chain timing window. Use no evacuation points. Proposed timings follow.

- Focus above 61 m/s for about three seconds at a feeder. The first failure starts a 19-second reserve transfer. The 180 m sprint takes approximately 12 seconds before the second hold. Breaking both feeders at or before transfer locks both banks out. Otherwise the reserve restores the first bank. The reserve does not serve a later failure on the other bank.
- The district detects the storm at the start of play. Start 26 seconds of shutter deployment at the east yard immediately and show the countdown. Only east-powered time counts. Once latched the shutters stay closed. Keep partial structural exposure continuous if shutters engage mid-attack. A centered focused hold takes roughly five seconds per open wing or ten seconds after latching. Exposure recovers away from the target. From spawn, the nearer wing is about 293 m away. A direct sprint plus five seconds of focused wind can finish one wing before deployment, but the second is another 48 m away. The east feeder is about 284 m from spawn. A direct approach and three-second hold should interrupt deployment at about 22 seconds. Taking both open wings within the next 19 seconds saves time and earns feeder credit. A west-first transfer sprint can lock both banks out after shutters have latched. Test both feeder orders, a direct rush and a warehouse chain before accepting this balance.
- Keep running both clocks when the player is looking elsewhere. Communicate time remaining and whether the defense is stalled, active or latched. Keep a visible, unlit trail of collapsed buildings after reserve restoration.

### Traffic

Start with 24 vehicles of three residents each. Release them at two-second intervals along the west approach. Cruise at ten metres per second and keep at least six metres between car centers when queued. Brake before the fork and hold six metres per second from the fork through the first 12 m of each branch. At that speed a newly committed bridge car has 16 m of free approach and needs just over 7 m to stop. A vehicle 12 m along the branch needs last safe passage. Assign preferred exits by ID. West feeder debris blocks the bridge approach near (60, 55). The last river-facing warehouse can close the north branch near (78, 24). Reconsider an exit up to the fork. Only commit when there are at least six metres of free storage after the fork. If the exit queue reaches the fork, wait upstream or choose the other open route. On a closure request, block new entrants. Reserve passage for vehicles whose front is already in the debris zone, plus those within their stopping distance (speed squared divided by twice the braking rate of 3 m/s², plus one tick of travel and a one-metre margin). Keep the lane physically clear for this last group until its rear bumpers have left the zone. Mark the pending hazard immediately. Vehicles farther behind brake to a standstill before the zone, keeping separation from their leader. Vehicles already beyond it keep going. A centered 4 m car occupies two metres either side of its reference point. Use a three-metre zone on either side of the closure center. Allow clearance at equality. Never teleport a stranded vehicle to safety. Release the junction in order at one-second intervals with power and four seconds without. Count 72 residents across pending, moving, waiting and sheltered states.

### Blue hour

Prototype a 300 m aerial range with 54° elevation, −47° pitch, 85° horizontal FOV and lateral offset 0.32 of range. At 16:9 this puts the contact near (32%, 62%). Keep the funnel silver and windblown. Scale the water spray with the same circulation and blend at the shoreline. Protect sight lines where towers and bridge cables could hide the contact. Use material variation, exposed roof members, illuminated windows and overlapping pools of warm light on wet ground.

Use one shoreline for geometry, storm surface classification and reflection rejection. In metres the center is Y = 137 + 10 sin((X − 60) / 90), with a 62 m half-width. Sample the same function at equal intervals and interpolate between mesh stations for contact and reflections. The bridge deck takes priority over the river for surface classification.

Drive window groups, lamps and river reflections from shared power and vehicle state. Keep battery lighting visible. Prefer a bounded radiance texture for the first river pass. For surface height zero, intersect the line between the eye and each mirrored source with the water plane. Reject land hits and break up highlights with world-anchored ripples. For an eye at (−212.34, 96, 242.71), the lamp at (60, 134, 9) should reflect near (50.26, 132.64). The inland lamp at (60, 48, 10) should have no water highlight. A 512×128 BGRA8 update costs 256 KiB. Reuse resources and keep upload memory valid through render completion. Pure screen-space reflections lose sources behind the camera. A planar capture adds a second view. Compare costs against the measured baseline before increasing reflections or geometry.

## Risks / Trade-offs

A fast victory could make the second half of the timer meaningless. Test score incentives to cross after winning. A single early mistake should change the next decision while leaving a recovery route. At low detail preserve circuit state, road closures, visual danger cues and headlights. Retain an offline fallback to earlier checkpoints if the new district fails verification. Report missing coverage and concept gaps before delivery.

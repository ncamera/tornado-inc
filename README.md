# Tornado Inc

Steer a tornado through a world that rebuilds against your last attack. Pull back from a collapsing roof to pick your next route while the clock keeps running.

**P03.9 · After the rain.** Steer from Main Street into the fields. Watch the funnel catch the light as its base sweeps water off the road and lifts soil from the verge. The image below is concept art.

![The Crossing, close pursuit](concepts/the-crossing.png)

## Project files

- [Development goal](GOAL.md) and [game design](GAME_DESIGN.md)
- [Playable checkpoints, test scenarios and delivery paths](docs/CHECKPOINTS.md)
- [First playable proposal](openspec/changes/archive/2026-12-28-build-first-playable/proposal.md) and [implementation checklist](openspec/changes/archive/2026-12-28-build-first-playable/tasks.md)
- [The Divide, aerial steering](concepts/the-divide.png) and [image prompts](concepts/PROMPTS.md)

## Play The Crossing

Launch the root `TornadoInc.exe` in a writable copy of the complete package. Enter or Space starts the selected mode. Tab switches modes on the title screen or takes you back there from pause or results.

Press C from either title screen or while paused to open **Comfort & audio**. Choose a row with Up or Down and adjust with Left or Right. Enter cycles a setting. Escape or C returns to the previous screen. Changes save automatically within the checkpoint. A paused game stays paused.

Try reduced motion to keep pursuit distance steady through stance changes. It also slows zoom, softens decorative debris and removes the score pulse. Captions report the direction of an event at the instant it happens. They work while muted. High contrast and larger labels can be enabled independently. Wind, destruction and reward volumes range from 0 to 100 percent in ten steps.

Steer with WASD or the arrows. Turn the camera by dragging with the right mouse button. Pull back with the wheel or minus, then zoom in with the wheel or plus. M mutes, Escape pauses or resumes, R retries from pause or results and Q exits from a menu.

Try these routes before the three minutes run out.

- **Follow the light.** Keep the storm focused on the double yellow line. Drag the right mouse button to look along the wet pavement and back toward the storm bank. Go past the shops and turn into the field before the grain elevator. Watch the spray change into dust. Widen the circulation and pull the camera back to line up a return pass.
- **Open a storefront.** Approach the second shop on the left. Focus the wind on the near half of the awning and move back into the street as soon as the roof breaks. Look for the first section to fold away and expose the beams. The walls stay up until you return and finish the frame. On retry, approach the far half of the same awning and compare where the opening starts.
- **Choose your corner.** In focused mode, approach the red workshop on the right. Hold Shift to line up with its nearest corner. Ease onto the curb and watch the west gauge rise. Pull away when the clips start rattling, then try the far end. A falling gauge means the attachments are recovering. Once the first row fails, the tear keeps spreading. Hold the wind on the frame for the collapse reward. Reinforced straps require a longer attack.
- **Workshop.** Follow the double yellow line toward the second shop on the right. Stop alongside its red siding, switch to wide wind with F and watch the steel curl away from the roof. Steer toward the curb while the sheets are airborne, then zoom out to watch the exposed frame collapse. Try a second run from a different angle. The 24 sheets and seven trusses can collide with each other, the road and standing storefronts. Impacts produce sounds and captions without extra points.
- **Three shops.** Tap F for a wide circulation. Hold Shift while steering slowly along the street. Listen for the roof coming off and hold the wind over the exposed frame. A second collapse within ten seconds increases the reward. Keep going for up to triple points.
- **Grain elevator.** Follow the support marker east past the shops. Focus the core with F if needed and hold it over each of the three supports. Watch the stress gauge. A quick pass gives the structure time to recover.
- **The last turnoff.** Leave the wind focused and travel down the double yellow line. After the central junction, turn toward the second shop on the right and hold until the frame fails. Return along the center line, tear down the red workshop and then back away from the bus. Watch people head for cover while the driver brakes. Pull up to see the bypass. Retry with the second shop on the left beyond the junction and compare the shorter route.
- **Read the road.** The evacuation panel shows the direct lane and distance to the fork. In aerial view, dashes preview the route. A cross marks a closure and brackets track the coach. After the driver commits, the route turns solid and the distance counts down to the final stop. Look for the roof symbol and turn lamps as the bus passes the junction.

A dangerous gust can stop the bus until the road clears. At a threatened stop, people on foot run to the green entrance on their sidewalk. A closure ahead after the last turnoff strands passengers. The evacuation tally is separate from the destruction score.

After the first result, press 1 for quicker shape changes or 2 for a longer chain window. The town responds with stronger roof attachments or an earlier evacuation. Retrying preserves the visit's conditions. Returning to the title starts a fresh pair of visits.

## Play Wind Test

Press Tab on the title screen to select the original 90-second Wind Test. This mode uses a fixed funnel and standard travel speed.

Break 12 orange barriers and drums before time expires. Try following the center line to the far intersection, then turn right twice. Each target pays 100 points. The chain shows consecutive hits within 2.2 seconds. Buildings are scenery in this prototype and hide when they would block your view.

## Build and test

Use Windows, UE 5.9.0 (CL 61469031), Visual Studio 2022 Build Tools with MSVC 14.44 and Windows SDK 10.0.26100.0. Set `UE_ROOT` to the directory containing `Engine`. The project uses the engine's empty Entry map. The game mode creates the street at runtime. In PowerShell 7, choose a new folder outside the worktree.

```powershell
$stage = Join-Path $env:TEMP ("WindTest-" + [guid]::NewGuid())
./Tools/Build-WindTest.ps1 -EngineRoot $env:UE_ROOT -Archive $stage
./Tools/Test-WindTest.ps1 -Package "$stage/Windows"
./Tools/Test-WindTest.ps1 -Package "$stage/Windows" -Resolution 1920x1080 -Audio
./Tools/Test-WindTest.ps1 -Package "$stage/Windows" -Divide
./Tools/Test-StormPhysics.ps1 -Package "$stage/Windows"
```

For a local silent gameplay recording, set `FFMPEG` to the path of a Windows FFmpeg executable with libx264. Use the v7 launcher from this revision. The recorder needs space for 360 full-size PNGs in a fresh profile. It prints the path to `Saved/Crossing.mp4` after checking the decoded frames.

```powershell
./Tools/Record-StormFootage.ps1 -Package "$stage/Windows" -FFmpeg $env:FFMPEG
```

The 12-second replay steps the physical world at 60 Hz and records every other frame with the HUD visible. For the two full journeys, append `-Route Direct` or `-Route Detour`. Each film runs 84 seconds at 1280×720 and writes 2,520 PNG files before encoding. Choose a drive with space for several GB using `-Profiles`. Append `-Preview` to exercise the same controls in muted, high-contrast, reduced-motion mode without writing images. For timing comparisons, use the separate real-time physics runs.

Use `-Route Circuit` to drive the storm from the waterfront down the center of the bridge. This silent 72-second film records 2,160 frames at 1280×720. Add `-Preview` to check the same camera path without recording. To measure The Divide, use the following commands separately with other builds and recordings idle. Each command runs three high-detail and three low-detail trials in a fresh profile.

```powershell
./Tools/Test-DividePerformance.ps1 -Package "$stage/Windows" -BenchmarkResolution 1920x1080
./Tools/Test-DividePerformance.ps1 -Package "$stage/Windows" -BenchmarkResolution 3840x2160
```

The build script also runs the test once. Inspect the reported QA profile's screenshots and `Saved/WindTest.txt`. Each test launches the same Shipping build as the player with a disposable user directory. The root launcher uses Windows .NET Framework 4.x and keeps player settings in the checkpoint's `Player/Saved` directory. Keep all package files together and use a writable folder. Shipping excludes the Development trace listener. The game needs no inbound network access or firewall exceptions.

Tests sample TCP and UDP endpoints during packaged play and reject a candidate if they observe game sockets or miss the process. Sampling supplements the Shipping compile guard and can miss short-lived connections. The scripted checks include a repeatable close view of the workshop, a paused fold, overhead inspection and a return to the starting pose.

The test relaunches the same QA profile to check settings. Supported test sizes are 1280x720, 1920x1080, 2560x1080 and 3840x2160. The optional audio test exercises real-time procedural playback at low output gain and writes the pre-output mix to `Saved/StormMix.pcm` inside the disposable profile. The file contains the game's own stereo effects at 24 kHz, signed 16-bit little-endian. It does not record the microphone or other applications.

The physics test uses separate profiles for a functional run and a benchmark. It launches the same sample at a shop before and after collapse, pauses mid-flight, checks solver state and captures four views. The benchmark measures three pairs of 1080p runs. The control uses the workshop's previous analytical trajectories inside the same game. Inspect `Saved/Physics.txt`, `Physics.csv` and `PhysicsSummary.json` in the comparison profile. The comparison profile also records game and render thread samples and delayed GPU readings by arrival in `Saved/PhysicsTiming.csv`. Compare the separate distributions and their coverage. They can overlap and refer to different source frames. Use `-BenchmarkResolution 3840x2160` to repeat the timing trials at 4K. The four functional captures remain at 1080p. Pass `-FunctionalOnly` to skip the timed pairs. Use the scripts from the corresponding game revision for older packages.

Collision approximations follow the major beams and the center seam of each strip. They can leave small gaps or clip edges. The bus, pedestrians and fallen sidings are not physical obstacles yet. The eleven ordinary shops have staged roof and wall motion. Their standing envelopes block workshop debris. Individual storefront sections follow authored paths and may intersect as they settle. Small props still use simplified motion.

The six native material assets under `Content/Storm` are included in the repository. To regenerate them after changing the recipes in `StormMaterialsCommandlet.cpp`, build the editor module and run the commandlet from the repository root. This replaces all six graphs, including any manual edits. Add `-VortexOnly`, `-SoilOnly` or `-PavementOnly` to the commandlet invocation to regenerate just that graph. Generated package identifiers can vary.

```powershell
$project = (Resolve-Path TornadoInc.uproject).Path
& "$env:UE_ROOT/Engine/Build/BatchFiles/Build.bat" TornadoIncEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6 -NoUBA
if ($LASTEXITCODE) { throw 'Editor module build failed' }
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -run=StormMaterials -unattended -nosplash -nop4 -stdout -NullRHI -NoSound -notraceserver -NoTrace -NoMessaging
if ($LASTEXITCODE) { throw 'Material generation failed' }
```

## Specifications

This project uses [OpenSpec](https://github.com/Fission-AI/OpenSpec) with its [Codex skills](.agents/skills/) and [MIT notice](.agents/skills/OPENSPEC-LICENSE.txt). The initial setup uses CLI 1.14.3. Run the following from the repository root with Node.js and npm installed.

```powershell
npx --yes @fission-ai/openspec@1.14.3 list
npx --yes @fission-ai/openspec@1.14.3 validate --all --strict --no-interactive
```

Active proposals live in `openspec/changes/`. Verified behavior moves into `openspec/specs/` when a change is completed. Archived changes retain the reasoning and evidence. Update the build status and links above as milestones ship.

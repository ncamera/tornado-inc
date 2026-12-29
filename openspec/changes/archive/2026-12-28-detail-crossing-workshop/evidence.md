# P03.1 · Workshop verification

Reviewed game revision `ff176270ae4bfa18e3e4127abdc01913e744a5d5`. Built with Unreal Engine 5.9.0 on Windows, DX12 SM6, RTX 4070 and Ryzen 9 7900X. Run the build and test commands in the project README. The script uses a disposable profile and a 1280 × 720 offscreen window.

## Reproduction and observations

- Play The Crossing. Steer along the double yellow line to the red workshop, switch to wide wind and stop alongside the middle of the building. A paired shop collapse pays 3,000 structural points. Try a focused approach near the right curb to isolate the workshop.
- The material authoring commandlet wrote four native graphs. The Windows cook completed with zero errors and warnings. The editor build separately reported an engine Fab plugin dependency warning. The runtime checked all surface loads and vegetation batches.
- In the first test the prior shop roof blocked the foreground, dust covered the road and the retry script issued R while unpaused. The revised build shortened wide pursuit, reduced dust spread, darkened the cloud base and paused before retry.
- Compared Intact, Hinge, Hold, Tear, Rafters, Overhead, Debris and Restored frames. The first strip lifted before release, a suspended frame held the same fold angle and clock, then release progressed from a subset to all 24 sheets. Both shops scored once. Returning from aerial showed rubble. The same wide pose showed a whole workshop after retry.
- CloseLift and CloseTear show the fastener line, curved steel, timber frame and wet street from the curb. The bright horizon and dark funnel follow the concept. The bus, shops, pedestrians and wire intersections still look simplified. Falling pieces can overlap. Glints appear on the asphalt, with patchy reflections at the far end and broad dark patches at aerial scale.
- Wind Test and both Crossing routes passed. The scripted wide drive reached 4 shops and 9,300 points. The simulated 30, 60 and 120 Hz replays each reached 6 shops with 7 people waiting and 5 aboard. These are simulation outcomes, not render benchmarks.

## Handoff

The final path ran 52 checks and wrote 28 captures. The integrated monitor observed zero game sockets in 38 samples there. An independent staging monitor found zero endpoint rows in 51 samples and no matching firewall events. Monitoring samples can miss brief activity. No firewall rules changed. Two temporary packages preserved opposite mute settings in parallel. An invalid development package was rejected before launch and the test shortcut stayed unchanged. The local Play Latest shortcut changed only after the new path passed. P01 and P02 remain available.

The P02 label in this build names the game mode. Delivery included this distinction. This intermediate checkpoint does not validate collision-driven debris, material audio, reduced motion, sustained performance or a final fidelity match.

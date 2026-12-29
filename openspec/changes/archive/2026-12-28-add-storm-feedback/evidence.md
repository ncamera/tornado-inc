# P03.2 · Storm feedback verification

Game revision `120c373b1229c1579c15eb9406f8bbdc07e56989`. Tested a packaged Shipping game on Windows with UE 5.9.0, DX12 SM6, Ryzen 9 7900X and RTX 4070. Reproduce with the README build and test instructions. Use the resolution argument for each row below. Only the 1080p row uses the additional audio path.

| Offscreen size | Passed checks | Captures | Game / relaunch socket samples |
| --- | ---: | ---: | ---: |
| 1280 × 720 | 65 | 36 | 46 / 10 |
| 1920 × 1080 | 68 | 36 | 74 / 10 |
| 2560 × 1080 | 65 | 36 | 66 / 14 |
| 3840 × 2160 | 65 | 36 | 130 / 14 |

## Observations

- The 1080p workshop replay queued 97,024 stereo frames at 24 kHz during 4.003 seconds of real-time play. Before QA attenuation the peak was 17,088 out of 32,767. The right channel had roughly twice the left RMS at 0.5–1.0 seconds as steel tore on the right. The engine paused with active voices and cleared them on retry.
- With a single steel roof event ten meters to the right, measured right channel energy exceeded left by a factor of 19.3. Reversing yaw and moving to aerial swapped the values. Centered rewards matched across channels. Seven damage and impact cues yielded distinct sample buffers. These checks measure the internal mix. They do not test headphone playback or subjective comfort.
- The paired wide attack with reduced motion produced two roof releases, two collapses, two credits and 3,200 total points including props, matching the previous route. The camera distance stayed fixed across stance changes. Checked direction and combined credit in CaptionReward, settings in Comfort, marker spacing in CaptionLift and the enlarged Wind Test title. The launcher verified the PNG dimensions in all runs.
- A relaunch recalled all seven choices in the same QA profile. Two concurrent test packages preserved independent mute settings. The protocol guard rejected a launcher with no version marker before execution. A failed promotion preserved the previous test shortcut.
- The final checkpoint passed 65 checks and 36 captures, with no network endpoints in 46 first-launch and 10 relaunch samples. No matching Windows firewall events were found. The local shortcut changed only after this run. The previous three checkpoints remain available.

P03 is still underway. Performance budgets, physically interacting roof fragments, broader evacuation behavior and full input accessibility remain open. No rendered frame-rate claims follow from the resolution checks.

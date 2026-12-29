# The Crossing · P02

Source revision `ef0a509` was built with UE 5.9.0 on Windows. Reproduce with the Shipping build and test scripts in that revision. Inspect the QA profile's Saved/WindTest.txt and screenshots.

- 43 assertions passed. The 17 frames cover both modes, a lifted roof, the sweep, the elevator supports and both result types. The final player directory passed its own automatic run before Play Latest switched.
- A controlled sweep reached four shops and a triple chain. The fast sweep left the roofs intact. At the same wide, stationary position, a shop collapsed after 3.000 seconds or 4.983 seconds with straps. Broad wind failed at the concrete supports. Focused wind broke all three in sequence.
- At 20 simulated seconds, the 30, 60 and 120 Hz runs each had six shops down, seven waiting and five aboard. These are simulation steps, not measured rendering rates. Both bus routes delivered 12 people to shelter. An early warning changed the first pickup.
- Two disposable copies retained opposite settings. A rejected Development package left the test shortcut intact. Live process checks across 39 samples showed no endpoint rows for the tested Shipping game or launcher, and no matching firewall events were observed.
- Review improvements included per-piece occlusion, barrier visibility, a longer last-support test and comparison of actual reinforcement time and boarding counts.

The test uses accelerated travel and scripted inputs. The structures still use simple geometric proxies and animated failure poses. The evacuation model covers one bus. The two-visit sequence lasts for the current session only.

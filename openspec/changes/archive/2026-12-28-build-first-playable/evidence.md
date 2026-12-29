# P01 · Wind Test verification

**Revision** `63be0ba` on Windows, UE 5.9.0 CL 61469031, MSVC 14.44, Windows SDK 10.0.26100.0, Ryzen 9 7900X and RTX 4070. Use the build and test commands in the repository README at that revision.

- The Shipping package returned 21 passing checks and 11 captured views from staging and again from the delivered path. The route with and without a continuous zoom sweep reached the same ground position (250.001, 3343.940, 0) in centimeters, with six hits and 83.333 seconds left.
- The alternate route cleared 12 targets. The checks exercise input events, score deduplication, pause and resume, expiry and repeat attempts. Test time advances in controlled steps and expiry is accelerated. Normal play uses the running clock.
- Visual inspection included the obstruction case and a pole near the camera. The first review led to padded occlusion bounds for poles and wires. Review also removed an unused Android plugin and improved input coverage.
- Two disposable copies ran concurrently with opposite mute settings. They retained independent results. A rejected Development build left the previous test shortcut unchanged.
- Development binaries had prompted Windows for network access. Both the delivered game and QA use Shipping. The launcher and game had no endpoint rows across 77 samples during a staged run. No associated new firewall events were observed. Epic's installed build tools can still run their own diagnostics.
- The final shortcut points to the verified player executable. The original local checkpoint stays available as new work proceeds.

This prototype uses simple scenery, scripted wind loading and responsive debris. Buildings temporarily hide for visibility. Later releases will add structural failure, NPC responses and material detail. This run establishes no performance guarantee or external playtest result.

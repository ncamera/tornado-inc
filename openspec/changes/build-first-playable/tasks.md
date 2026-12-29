# Tasks

## 1. Windows project

- [x] 1.1 Verify the latest stable UE5 patch and toolchain, record versions and prove a clean project build.
- [x] 1.2 Create a graybox street with a corner, obstruction and targets. Launch the documented default map in a Windows package.

## 2. Storm and replay

- [x] 2.1 Implement steering and live zoom. Replay identical turns at fixed and varying heights and record path, ground visibility and timer continuity.
- [x] 2.2 Add a wind field and breakable props. Verify a missed target stays intact and fragments never duplicate credit.
- [x] 2.3 Show controls, clock, points and results. Test pause, expiry, retry and quit in both views, including repeated restarts.

## 3. Checkpoint delivery

- [x] 3.1 Isolate writable state and stage complete offline packages. Test concurrent disposable IDs, independent settings, absence of listeners and a failed update with a test shortcut.
- [ ] 3.2 Review the full change independently, resolve findings and record strict OpenSpec validation and the tested source revision.
- [ ] 3.3 Run all three capability specs on the packaged revision, record results and verify launch from the final directory before updating Play Latest.
- [ ] 3.4 Send the checkpoint details and verify the reported paths, controls and challenge match the delivered build.

## Workflow follow-up

- Sync and archive the verified change, check the resulting specs and start P02.

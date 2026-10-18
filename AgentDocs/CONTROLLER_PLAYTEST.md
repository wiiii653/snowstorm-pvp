# Controller playtest

Use this checklist with physical hardware. Virtual-controller tests establish
input logic, not USB/Bluetooth device compatibility. No physical pad was available
in the development environment when this checklist was created.

## Open the live check

```sh
./build-debug/snowstorm_client --controller-test
```

Or press F3 during a match. The match is paused while the screen is open.
F3/Escape returns to the paused match; Escape/Options/Menu then resumes after
sticks and action buttons are neutral. Tab swaps pad slots while testing.
C clears press counters without generating a new press on a held button.

## What to check

1. Connect one pad. Verify the family, device name, and intended P1/P2 slot.
2. Release both sticks. Colored dots show raw drift; white dots show deadzone
   output. Output should read 0 PCT at rest. Move in a full circle and check that
   both axes have the expected sign: right/down positive, left/up negative.
3. Tilt the left stick slightly, halfway, and fully. Output should increase
   continuously, reaching 100 PCT at full deflection. Repeat with the right stick.
4. Slowly squeeze each trigger. Its bar should move from 0 to 100 PCT. The white
   tick marks activation at 55%. With default bindings, L2/LT increments SLIDE
   and R2/RT increments BUILD only once while held. Release below 35%, squeeze again, and verify one new increment.
5. Try shoulders, face buttons, and Options/Menu. BUTTONS lists normalized SDL
   button IDs currently held; action counters count mapped press edges. In this
   screen, pressing action/menu buttons does not affect the match or close it.
6. Connect a second pad and verify independent panels. Swap with Tab, unplug one,
   reconnect it, and verify the other retains its slot. Newly connected controls
   are gated until neutral; raw readings remain visible during that gate.
7. Return to play and test left-stick walking, then aim/shoot with the right
   stick while strafing. Hold the right stick outside the deadzone: one shot
   every 0.5 seconds. Center it: shooting stops and facing is retained. Walking
   alone must not shoot. Press R2/RT to build a wall at a valid placement outline;
   holding it must not repeat. Press L2/LT to slide without building; holding
   it must not repeat. With the right stick centered, press R1/RB to
   verify one shot per press. Try pause/focus
   loss and unplugging during movement; the match must pause without stuck input.
8. Repeat after pairing over Bluetooth if your hardware/OS supports it. Record
   connection method, reported name, and any incorrect controls or drift below.

## Physical device matrix

All entries remain unverified until someone records an actual hardware test.

| Family | Connection | Result | Reported name / observations |
| --- | --- | --- | --- |
| DualShock 4 / PS4 | USB | Not tested | |
| DualShock 4 / PS4 | Bluetooth | Not tested | |
| DualSense / PS5 | USB | Not tested | |
| DualSense / PS5 | Bluetooth | Not tested | |
| Xbox | USB | Not tested | |
| Xbox | Bluetooth or supported wireless adapter | Not tested | Record model and transport |
| Two mixed controllers | USB/Bluetooth | Not tested | Record P1/P2 assignments |
| Keyboard plus controller | Either | Not tested | Tab can assign the only pad to P2 |

If a pad does not appear, run `--list-controllers`. For an unmapped device see
[controller support](CONTROLLER_SUPPORT.md). Keep unknown, failed, and not-tested
results distinct; do not change a matrix entry based only on virtual tests.

# BOZ v1.3.5 – automatic controller v2 (experimental)

This replaces the previous bridge; it does not replace the original game. The controller is active automatically when the app is foregrounded, its MainView is available and iOS exposes an extended gamepad. No Share/Options shortcut or calibration is necessary to enable it. A fresh v2 installation uses normalized screen positions; v1 mappings do not carry over. The positions are estimates based on the game's Touch layout (left virtual stick, swipe/tap on right) and published mobile HUD screenshots, not measurements from your own iPhone.

## Update your existing private GitHub repository
1. Replace controller.c, patch_ipa.py and .github/workflows/build.yml with the files in this ZIP (the root build.yml is an identical copy for easy pasting). Commit. You can reuse the same repo.
2. Open Actions > Build BOZ PS4 automatic controller v2. Wait for the new run to succeed, or manually run it. Download the BOZ-PS4-auto-v2-patcher artifact. Extract both files to the same folder on Windows.
3. In that folder, run `py patch_ipa.py`, choose the untouched original v1.3.5 IPA (not your v1 patched IPA). The original will not be overwritten. The new file `BOZ-v1.3.5-PS4-Auto-v2.ipa` is saved beside the original. Re-sign and install using SideStore. Keep a copy of your original and back up any important saves before replacing the app.

## Play
Pair your Allone in PS4 mode before launching. The expected banner is `BOZ v2: Controller active. Hold L1+R1 to remap.` The original in-game control scheme should be Touch (left virtual stick, swipe/tap to aim/shoot on right); if it is already set, leave it alone. Use the touchscreen for menus and starting a match. Controller input is active from launch; no game-state detection is implemented, so avoid pressing gameplay buttons while navigating menus.

| Allone | Action | Default normalized anchor |
|---|---|---|
| Left stick | Move | 19%,75% |
| Right stick | Look | 69%,48% |
| R2 | Fire | 78%,70% |
| L2 | Aim/ADS | 94%,64% |
| X | Reload | 92%,6.5% |
| A | Interact (context prompt) | 50%,6.5% |
| Y | Weapon switch (two taps) | 92%,6.5% |
| B | Crouch | 6.5%,24% |
| R1 | Grenade | 94%,44% |
| R3 | Knife | 49%,94% |
| D-pad up | Pause | 2.5%,4.5% |
| L3 | Sprint | Disabled by default; no verified fixed sprint control |

Apple's extended gamepad buttonX/A/Y/B correspond to the physical X/A/Y/B positions in standard Xbox-layout mappings. Actual third-party reporting may differ. Aim/fire behavior and context-sensitive interactions depend on the game's existing touch handlers; continuous firing and simultaneous inputs are not device-verified. Use touch for any missing actions. The controller's Home/Share/Options buttons are not used by the patch (iOS can still handle those itself).

Optional manual correction: in a match, hold L1 + R1 together for about one second. Release, then tap the locations in the overlay prompts; D-pad right skips a missing action. Movement/look must be mapped. Hold L1+R1 again to cancel and restore the previous saved mapping or preset. Calibration is optional and saves when completed.

## Verification
ARM64 source compilation and Python syntax checks passed locally; the untouched original executable's hash and the load-command insertion are validated by the patcher. The local linker explicitly rejects iOS platforms, so the final dylib must be built on GitHub's macOS runner. No finished IPA or original game assets are included in this ZIP. No device testing, Xcode linking, signing or in-game controller functionality has been verified here. The startup banner is an intended diagnostic, not proof all mappings work. If the banner never appears, check the build/install and Bluetooth gamepad recognition. If controls are inaccurate, send a screenshot of a live match with Touch mode so the coordinates can be corrected.

Layout references: https://www.destructoid.com/impressions-black-ops-zombies-for-ios/ ; https://pic.clubic.com/v1/images/2356867/raw (Android HUD, approximate reference only).

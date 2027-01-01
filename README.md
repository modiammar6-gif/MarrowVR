# Marrow VR

A stationary, single-player Quest shooting gallery. Adult content includes stylized dismemberment, blood and bone fragments. The scattergun has a brief muzzle flash.

## Install and play

Download [Marrow.apk](Marrow.apk) with GitHub's raw download button. Enable developer mode on your Quest, connect by USB, authorize debugging and run `adb install -r Marrow.apk` or sideload through SideQuest. Launch Marrow VR from Unknown Sources. This ARM64 test build uses a development signature. It has not been tested on hardware.

Stay inside your boundary. Face forward and recenter before starting. Release both triggers, then squeeze either to start. Hold the right trigger for rapid pistol shots or the left for a close-range spread. Ammo is unlimited. Aim for heads to kill instantly or shoot off arms. Each monster that reaches the rail costs one of six green bars. Orange bars count waves. Survive five waves and 45 enemies. The final cross is green for victory and red for defeat. Each gold square counts one kill. Release and squeeze to replay.

## Design and research

- [Hellsplit Arena](https://store.steampowered.com/app/1039880/) illustrates physical arena combat. Here enemies approach from a forward arc and limb hits dismember them without requiring big physical swings.
- [H3VR](https://store.steampowered.com/app/450540/) emphasizes weapon variety and [Pavlov](https://store.steampowered.com/app/555160/) emphasizes realistic reloading. The two guns here differ in spread, cadence and silhouette. Automatic cycling keeps both hands in view.
- [W3C XR Accessibility User Requirements](https://www.w3.org/TR/xaur/) discusses vestibular and flashing risks in requirement 16. The camera follows head pose, with fixed world rails, no artificial travel, no camera recoil and no rapid pistol flash. The arena uses a virtual floor 1.52 m below the initial local origin. Stay in place. Stop immediately for nausea, dizziness or eye strain.
- Instanced geometry, a 650-fragment cap and 87% recommended eye dimensions limit rendering cost. Before wider distribution, check controller alignment, startup, tracking loss, pause/resume and sustained frame timing on each headset, especially during wave five. At 72 Hz the frame budget is 13.9 ms. No comfort or performance guarantee.

## Build

In a fresh x86-64 Linux environment with a JDK, zip, unzip, curl and Python 3, run `bash fetch.sh` then `bash build.sh`. The scripts use /tmp for Android SDK 35, NDK r27c, dependencies and a local debug key. Keep your key for updates. A different signing key requires uninstalling the old build.

Run the simulation with `g++ -std=c++20 -DSIM -I/tmp/glm-1.0.1 main.cpp -o /tmp/test && /tmp/test`. It covers combat and wave progression without the graphics or OpenXR runtime.

## Credits

[Old Military Crate](https://polyhaven.com/a/old_military_crate) from Poly Haven, CC0. The converter uses the first crate's geometry with a custom material. Weapons and monsters are procedural. Khronos OpenXR loader 1.1.49 and GLM 1.0.1 license files are included.

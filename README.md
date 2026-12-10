# Steam Deck Fake Battery

[![Build status on main](https://github.com/ninjarlz/steam-deck-fake-battery/actions/workflows/build.yml/badge.svg?branch=main&event=push)](https://github.com/ninjarlz/steam-deck-fake-battery/actions/workflows/build.yml?query=branch%3Amain+event%3Apush)

I was playing the Windows version of **Total War: WARHAMMER III** through Proton on my Steam Deck when I noticed something odd. In the same campaign-map spot, the game held a steady **30 FPS on battery** and dropped to **19–23 FPS as soon as I plugged in the original charger**. GPU usage and clock speed both went up, and frame times became uneven. The scene looked the same to me. Unplugging the charger brought back the steady 30 FPS.

The game still held 30 FPS on battery with the SteamOS frame limiter disabled. I couldn't find an in-game setting to turn that cap off, so it appears to be built into the game's battery mode. My guess is that this mode changes how the engine queues or presents frames even when the picture looks the same. Reducing the DXVK frame-latency limit helped on the charger, and the DXVK HUD showed nearly identical draw-call and submission counts. Those observations make frame queueing worth investigating. The exact cause is still open.

I built a small `LD_PRELOAD` shim to see what would happen if the Proton launch processes read battery status while the Deck was plugged in. With the fake-battery workaround active, I was back to a **steady 30 FPS**, with the same GPU usage, clock speed, and frame pacing as on battery. The Deck kept charging normally throughout the run.

## My Steam Deck setup

I play **Immortal Empires** on **Proton Experimental**, at **1024×600** with **SteamOS FSR** and **Medium textures**. Immortal Empires puts a lot of pressure on the Deck's shared memory, so I keep textures at Medium. The native Linux port from Feral Interactive runs better on my Deck, but every time I've tried Immortal Empires in that version, the campaign has ended in a `SIGSEGV` crash. That's why I use the Windows build through Proton. [GamingOnLinux forum discussion](https://www.gamingonlinux.com/forum/topic/5297/)

In WH3’s **Advanced** graphics menu, I use **100% resolution scale**, **FXAA**, **16× anisotropic filtering**, and **Large unit size**. I leave **Unlimited video memory** enabled and **V-sync** disabled. Shadows, grass, terrain, and buildings are set to **Medium**, with **Low** VFX, lighting, and fog. FSR upscaling is handled by SteamOS.

[![WARHAMMER III Advanced graphics settings on my Steam Deck](evidence/wh3-advanced-graphics-settings.png)](evidence/wh3-advanced-graphics-settings.png)

This shim may also be useful in other Total War titles that share the engine and have a built-in battery-mode frame cap. I've only run into this charger slowdown in WARHAMMER III. Immortal Empires is the most demanding Total War campaign I've played on the Deck.

## DXVK workaround without the shim

If you'd rather skip the library, paste this into **Steam → Total War: WARHAMMER III → Properties → General → Launch Options** and restart the game.

```text
DXVK_CONFIG="dxgi.maxFrameLatency = 1" %command%
```

This alone brought me back to roughly **30 FPS on the charger**. It made a real difference in my campaign. The GPU clock stayed higher and frame pacing was still less consistent than on battery.

## Observed behavior

I took these approximate readings on my Deck with the camera still in the same campaign-map scene.

| Configuration | FPS | GPU usage | GPU clock | Frame pacing |
| --- | ---: | ---: | --- | --- |
| Battery | 30 | ~83–88% | ~900–1,060 MHz | Consistent |
| Original charger | ~19–23 | ~94–99% | ~1,337–1,455 MHz | Uneven |
| Charger with DXVK `dxgi.maxFrameLatency = 1` | ~30 | — | Elevated | Less consistent than on battery |
| Charger with the fake-battery workaround | 30 | Same as on battery | Same as on battery | Same as on battery |

### Battery and charger comparison

The SteamOS overlay captures the same campaign-map scene. On battery, the frame-time graph is flatter and the game holds 30 FPS. With the original charger connected, GPU usage and clock speed both rise while FPS drops and frame times become uneven. Click a photo to inspect the overlay at full size.

| Battery | Original charger |
| --- | --- |
| [![SteamOS overlay on battery](evidence/01_battery_overlay-cropped.jpg)](evidence/01_battery_overlay-cropped.jpg) | [![SteamOS overlay with the charger connected](evidence/02_charger_overlay-cropped.jpg)](evidence/02_charger_overlay-cropped.jpg) |

I turned off the SteamOS per-game frame limiter and repeated the comparison. The game still held 30 FPS on battery and ran slower on AC.

| Battery with the SteamOS limiter off | Charger with the SteamOS limiter off |
| --- | --- |
| [![Battery overlay with the SteamOS limiter off](evidence/04_battery_no_limit-cropped.jpg)](evidence/04_battery_no_limit-cropped.jpg) | [![Charger overlay with the SteamOS limiter off](evidence/03_charger_no_limit-cropped.jpg)](evidence/03_charger_no_limit-cropped.jpg) |

### DXVK diagnostics

I first tried disabling the DXVK sync interval with `DXVK_CONFIG="dxgi.syncInterval = 0"`, as shown in the Steam launch options below. The slowdown persisted. With `dxgi.maxFrameLatency = 1`, I got back to roughly 30 FPS on AC, although the GPU clock stayed elevated and pacing was less consistent than on battery. Setting the latency to `2` brought the slowdown back.

[![Steam launch options showing the DXVK sync interval experiment](evidence/05_steam_launch_options-cropped.jpg)](evidence/05_steam_launch_options-cropped.jpg)

The DXVK HUD showed six queue submissions in both captures, with about 998 draw calls on battery and 997 on AC. Similar counts leave room for differences in the work per draw or in presentation timing.

| DXVK draw calls on battery | DXVK draw calls on the charger |
| --- | --- |
| [![DXVK draw calls and submissions on battery](evidence/06_dxvk_drawcalls_battery-cropped.jpg)](evidence/06_dxvk_drawcalls_battery-cropped.jpg) | [![DXVK draw calls and submissions on the charger](evidence/07_dxvk_drawcalls_charger-cropped.jpg)](evidence/07_dxvk_drawcalls_charger-cropped.jpg) |

The memory HUD photos show two snapshots. During the AC run, I saw the allocation chunk count for memory type 3 fluctuate while the camera was still. The captures showed headroom in the reported memory budget. I’m unsure whether those allocation changes played a role in the slowdown.

| DXVK memory on battery | DXVK memory on the charger |
| --- | --- |
| [![DXVK memory and allocation HUD on battery](evidence/08_dxvk_memory_battery-cropped.jpg)](evidence/08_dxvk_memory_battery-cropped.jpg) | [![DXVK memory and allocation HUD on the charger](evidence/09_dxvk_memory_charger-cropped.jpg)](evidence/09_dxvk_memory_charger-cropped.jpg) |

### What changed with the shim

I removed the DXVK overrides before trying the fake-battery workaround. The photos above are from my baseline and DXVK runs.

## Download or build

### Download a release

Download `steam-deck-fake-battery-linux-x86_64.tar.gz` and `SHA256SUMS` from [GitHub Releases](https://github.com/ninjarlz/steam-deck-fake-battery/releases). The archive contains the library, launcher, and license. GitHub Actions builds it on Ubuntu 22.04 for 64-bit Linux. The runtime must provide glibc 2.34 or newer.

Run these commands in the directory containing both downloads, then continue with the installation below.

```sh
sha256sum -c SHA256SUMS && tar -xzf steam-deck-fake-battery-linux-x86_64.tar.gz
```

### Build from source

Use x86-64 Linux with GCC, GNU Make, Bash, and glibc development headers. Build on a system with a glibc version compatible with the Proton runtime. A library built on a newer distribution can require symbols unavailable in an older runtime. To inspect the requirements of your build, run `readelf --version-info libfakebattery.so`.

```sh
git clone https://github.com/ninjarlz/steam-deck-fake-battery.git
cd steam-deck-fake-battery
make
```

## Install on Steam Deck

With the library and launcher available in the current directory on the Deck, install them as your regular user.

```sh
install -d "$HOME/.local/share/wh3-fakebattery"
install -m 755 launch.sh libfakebattery.so "$HOME/.local/share/wh3-fakebattery/"
```

Keep the installation path free of spaces and colons because the loader uses them as separators. In Steam, open the game's **Properties → General → Launch Options** and enter this command for the default Deck account.

```text
/home/deck/.local/share/wh3-fakebattery/launch.sh %command%
```

If you use GameMode, insert `gamemoderun` immediately before the launcher path. The wrapper enables the library and preserves existing `LD_PRELOAD` entries. To revert, restore your previous Steam launch options and restart the game.

## Deck validation

1. Select the Windows build through Proton. Use the same game settings and stationary campaign-map location for each run. Remove the experimental DXVK frame-latency override and disable the SteamOS per-game frame limit for the comparison.
2. With the shim disabled, record FPS, GPU usage, GPU clock speed, and frame pacing first on battery and then with the original charger connected.
3. Close the game, set the launch option below, and repeat the same scene on the charger. Compare all four readings with the battery baseline.
4. After closing the game, check the Proton log with `grep -F '[fakebattery]' ~/steam-1142710.log`. A message confirms at least one successful substitution in the launch process tree.

```text
FAKE_BATTERY_DEBUG=1 PROTON_LOG=1 /home/deck/.local/share/wh3-fakebattery/launch.sh %command%
```

If the log contains a loader error, check the ELF architecture, glibc requirements, and whether the Steam runtime can see the library. If the library loads but no substitution is logged, inspect the Deck's supply names and types with this read-only command.

```sh
for path in /sys/class/power_supply/*/type; do
    printf '%s: ' "$path"
    cat "$path"
done
```

## Interception scope

When `FAKE_BATTERY=1`, the library interposes glibc `fopen()` and `fopen64()`. It checks that the original file opens and that the path identifies a direct attribute of a device under `/sys/class/power_supply/`. It substitutes `0\n` for `online` on devices reporting type `Mains`, and `Discharging\n` for `status` on devices reporting type `Battery`. Missing or unreadable type files, other device types, and update modes pass through to libc. Supported substitution modes are `r`, `rb`, `re`, `rbe`, and `reb`.

Substituted reads use `fmemopen()` streams. Callers that need `fileno()`, use lower-level APIs such as `open()`, or spell sysfs paths differently fall outside the supported interface. Any compatible process that inherits the launch environment can load the shim. The x86-64 build targets 64-bit Linux processes. Steam runtime visibility and anti-cheat compatibility depend on the target. Use this experiment with the tested game in offline play.

## Publishing a release

After merging to `main`, create a version tag such as `v0.1.0` on the commit to release and push the tag. GitHub Actions builds the archive and publishes it with its checksum. Pull requests and pushes to `main` build the same archive as a workflow artifact.

To retry publication for an existing tag, open **Actions → Build and release → Run workflow**, select `main`, and enter the tag. The workflow builds from that tag and can complete an existing draft or add missing downloads to a published release.

License is [MIT](LICENSE).

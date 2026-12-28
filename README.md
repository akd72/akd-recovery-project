# AKD Recovery Project

> Because if your phone is bricked, you might as well beat your high score.

**AKD Recovery Project** is an open-source custom Android recovery built for the moments you mess up. Whether you flashed the wrong `boot.img`, broke `vbmeta`, installed a cursed Magisk/KernelSU module, or just triggered a bootloop at 2 AM, AKD Recovery aims to give you two things: a **one-tap Pre-Flash Undo system** to roll back your last mistake, and **built-in framebuffer mini-games** (starting with Snake) to keep you sane while your PC downloads a 6 GB stock ROM.

---

## Disclaimer (Read Carefully Before Flashing)

/*
 * Your warranty is now void.
 *
 * I am not responsible for bricked devices, dead SD cards, dead eMMC/UFS
 * chips, corrupted partitions, lost IMEIs, thermonuclear war, or you getting
 * fired because the alarm app failed. Please do some research if you have any
 * concerns about features included in this recovery before flashing it!
 *
 * YOU are choosing to make these modifications, and if you point the finger
 * at me for messing up your device, I will laugh at you.
 *
 * Always keep a full, verified backup of your stock boot, dtbo, vbmeta,
 * vbmeta_system, vbmeta_vendor, and critical device-specific partitions
 * (nvram, nvdata, proinfo, persist, efs) before flashing anything.
 * Do not test experimental builds on your daily driver without a rescue plan.
 */

---

## Why This Exists

Traditional custom recoveries are great at flashing zips and making huge Nandroid backups, but they have two major flaws:
1. **No quick safety net:** If you forget to back up `boot` before flashing a questionable zip or kernel tweak, you're stuck digging through fastboot and stock archives.
2. **Staring at a progress bar is boring:** When a flash goes wrong and you're stuck in recovery waiting for a download or a rescue tool, you have nothing to do except stare at the console log.

AKD Recovery Project fixes both with minimal overhead.

---

## Repository Structure

akd-recovery/
├── .github/
│   └── workflows/
│       └── build.yml          # GitHub Actions cloud build workflow
├── games/
│   └── snake.cpp              # Standalone framebuffer Snake game (minuitwrp)
├── undo/
│   └── akd_undo.sh            # POSIX shell A/B slot pre-flash backup & rollback script
├── LICENSE                    # GNU General Public License v2.0
└── README.md                  # You are here

---

## Features & How They Work

### 1. Pre-Flash Undo System (`undo/akd_undo.sh`)
Designed specifically for modern A/B partition devices (like the **Xiaomi Redmi Note 11 Pro 4G / `viva`**), the Undo system acts as a lightweight, fast snapshot hook before you flash anything dangerous.

- **Automatic Active Slot Detection:** Uses `getprop ro.boot.slot_suffix` to detect whether your device is currently using `_a` or `_b` so you never accidentally restore a backup to the wrong slot.
- **Pre-Flash Backup (`backup`):** Runs `dd` (`bs=4M`) to dump the clean partition (e.g., `boot`, `dtbo`, `vbmeta`) from `/dev/block/by-name/<partition><slot>` into `/data/recovery_undo/<partition>_last.img`. It also records the partition name (`last_part.txt`) and slot suffix (`last_slot.txt`).
- **One-Tap Rollback (`restore`):** If a flash causes a bootloop, triggering **Undo** reads the saved metadata, flashes the clean `.img` back onto the exact original slot via `dd`, runs `sync` to flush filesystem buffers, and lets you reboot immediately.
- **Zero Bloat:** Pure POSIX shell (`#!/sbin/sh`), relying only on standard recovery utilities (`dd`, `getprop`, `sync`).

Manual usage (via recovery terminal or ADB shell):
  sh undo/akd_undo.sh backup boot
  sh undo/akd_undo.sh restore

### 2. Built-in Framebuffer Mini-Games (`games/snake.cpp`)
Because Android recoveries do not boot the Android framework, Java/Kotlin UI, or GPU drivers in the usual sense, AKD Recovery runs games directly on the raw display **framebuffer** using **`minuitwrp`**.

- **Direct Rendering (`minui.h`):** Calls `gr_color()`, `gr_clear()`, `gr_fill()`, and `gr_flip()` to render frames straight to the screen.
- **True-Black OLED Friendly:** Uses pure `#000000` backgrounds to save battery and prevent burn-in on AMOLED panels.
- **Dynamic Grid Scaling:** Automatically queries `gr_fb_width()` and `gr_fb_height()` to scale cell sizes (e.g., `36px` blocks tuned for 1080p displays like `viva`).
- **Wrap-Around Physics:** Hitting a screen edge wraps the snake around to the opposite side. You are already stressed about a bootloop—you shouldn't die to a wall.
- **Input Design (WIP):** Built to hook into Linux input events (`/dev/input/event*` via `linux/input.h` / `ev_get_input`) supporting:
  - **Touchscreen:** Tap zones (Up/Down/Left/Right) or swipe gestures (`ABS_MT_POSITION_X` / `ABS_MT_POSITION_Y`).
  - **Hardware Keys (Fallback):** `KEY_VOLUMEUP` / `KEY_VOLUMEDOWN` for relative turning and `KEY_POWER` for pause/exit, in case the touchscreen driver isn't working.
- **Low Footprint:** Pure C++ with zero external dependencies.

---

## Testing Without Bricking Your Phone

You can test the logic of both core components safely before integrating them into a full recovery build:

### Testing `undo/akd_undo.sh` (Safe Dry-Run)
1. Test the backup flow on a rooted shell (Termux + `su`):
     su
     sh undo/akd_undo.sh backup boot
     ls -lh /data/recovery_undo/
   Verify that `boot_last.img`, `last_part.txt`, and `last_slot.txt` are created properly.
2. **Never test `restore` directly on a live partition** until verified. Temporarily point `TARGET` to a dummy file in `/data/local/tmp/fake_boot.img` created with `dd if=/dev/zero of=/data/local/tmp/fake_boot.img bs=1M count=1`, run `restore`, and compare sizes/checksums.

### Testing `games/snake.cpp`
To verify game physics, food spawning, wrap-around, and self-collision without compiling a full recovery image, replace the `minuitwrp` draw calls (`gr_fill`, `gr_color`, `gr_flip`) in a temporary test file with terminal ASCII output (`printf`), then compile and run locally:
  g++ test_snake.cpp -o snake && ./snake

---

## Built With (Tech Stack)

- **Recovery Foundation:** Open-source custom recovery base (**TWRP** / **OrangeFox** `minuitwrp` framebuffer & GUI framework)
- **Mini-Games:** Pure **C++**, `minuitwrp` (`minui.h`), `linux/input.h`
- **Undo Engine:** **POSIX Shell (`#!/sbin/sh`)** using `dd`, `getprop`, and `sync`
- **CI / Cloud Builds:** **GitHub Actions** (`ubuntu-latest`) for compiling recovery `.img` artifacts without melting local hardware

---

## Target Device & Roadmap

**Initial Development Target:** Xiaomi Redmi Note 11 Pro 4G (`viva` / `2201116TG`)  
*(Note: No official OrangeFox tree exists for `viva`; initial builds adapt community device trees such as `Emiferpro/android_device_xiaomi_viva`.)*

- [x] Project concept, naming, and repository setup
- [x] Base `games/snake.cpp` framebuffer game engine
- [x] Base `undo/akd_undo.sh` A/B slot backup & restore script
- [ ] Hook `ev_get_input` (touch + volume keys) into `games/snake.cpp`
- [ ] Add `Games` and `Undo` buttons into the recovery GUI XML
- [ ] Working GitHub Actions cloud build outputting flashable `.img`
- [ ] On-device testing on `viva`
- [ ] More mini-games: **Pong** and **BrickFall**

---

## Contributing & Unofficial Builds

Want AKD Recovery on your device?  
Pull requests for device trees, bug fixes, UI tweaks, and new mini-games are always welcome.

- **Device Trees:** Open a PR or fork the repo with your device's `BoardConfig.mk`, `recovery.fstab`, and GitHub Actions workflow.
- **Untested Devices:** I can only physically test devices I own. Unofficial builds for other devices are provided as-is—use at your own risk.

---

## License

This project is open-source and distributed under the **GNU General Public License v2.0 (GPL-2.0)** to stay compatible with upstream Android recovery projects and the Linux kernel. All mini-game implementations and custom shell scripts are written from scratch.
Fact: I vibecoded all off this with Gemini Helium so if something wrong happens to your device. Im not responsible for it.

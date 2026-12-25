# In-Your-Phase

Kick and sub, swinging the same way. When a kick lands on an 808, their low waves often work against each other: the bass drops out for a
moment and the hit gets thin. In-Your-Phase sits on the sub, listens to the kick through the sidechain and turns the low end of the sub so
that both push together. VST3, CLAP and Audio Unit (macOS).

![Aligned](docs/aligned.jpg)
![Before](docs/before.jpg)

## How to use it
1. Put the plug-in on the mixer track of the **sub** or 808.
2. Give it the **kick** as sidechain (see below).
3. Turn up **Align**, or double-click it. When the moon covers the sun, both are in phase.

| Control | What it does |
|---|---|
| **Align** | how far the low end of the sub is turned into the phase of the kick, 0 to 100 % |
| **Below** | only what lies below this frequency is turned, 40 to 300 Hz. Everything above stays as it is |
| **Follow** | 100 %: the sub follows every swing of the kick, its falling pitch too. Lower: it turns more slowly and keeps more of its own pitch during the hit |
| **Offset** | turns the sub further by hand, -180 to 180 degrees |

Double-click brings a control back, Shift makes the mouse finer. A click on *Kick* or *Sub* hides that track.

## What you see
- **Top:** kick (orange) and sub (blue) on top of each other, from 20 ms before the hit to 180 ms after it. The thin line is the sub as it came in.
  Where both run together the light turns white.
- **Together:** the sum of the two, and how much louder it got.
- **The row of eclipses:** how far apart the two are. The hollow ring is the sub as it came in, the line leads to where it is now.

The picture answers to every control even when the song stands still.

## Sidechain in FL Studio
1. In the mixer select the track of the kick. Right-click the small arrow at the bottom of the sub's track and choose *Sidechain to this track*.
2. Open In-Your-Phase on the sub's track, click the gear at the top left, then *Processing*, and choose the kick's track as sidechain input.

Ableton Live, Cubase, Reaper, Bitwig, Logic: choose the kick as the plug-in's sidechain input.

## Good to know
- At Align 0 and Offset 0 the sound passes bit for bit.
- 44 ms of latency, always the same and reported to the host. For mixing that makes no difference; while playing a keyboard live it is noticeable.
- The mathematics: both low ends become rotating vectors (analytic signals through one linear-phase filter of 80 ms). Their angle is the phase.
  While the kick sounds, the sub's vector is turned onto the kick's; its length, the loudness, stays. Afterwards the angle stands still, so the
  sub keeps its own pitch. Each hit is measured anew.
- It does not turn the sub down like a ducker does. Aligned waves add up, so leave some headroom.

## Install
| System | File |
|---|---|
| Windows 10/11 (64-bit) | `In-Your-Phase-x.y.z-Windows-Setup.exe` |
| macOS (Apple and Intel) | `In-Your-Phase-x.y.z-macOS.pkg` |
| Linux | `In-Your-Phase-x.y.z-Linux.tar.gz`, then `./install.sh` |

The installers come out of the *Actions* tab of this repository (open the latest run, *Artifacts*). They are not signed. Windows shows
"Windows protected your PC": *More info*, then *Run anyway*. macOS: *System Settings, Privacy & Security, Open Anyway*.

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target InYourPhase_VST3 InYourPhase_CLAP
```
| Tool | Use |
|---|---|
| `phase_sound_test` | measures the alignment with made-up kicks and subs |
| `phase_host_test`, `phase_clap_test` | load the plug-ins like a DAW |
| `phase_film` | `test`: uses the window like a person; `film`: the preview |
| `installer/windows/build_on_linux.sh` | cross-builds the Windows installer on Linux |

Licence: AGPL-3.0, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

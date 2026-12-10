# Video playback

InkBoy can play videos from the SD card on the e-paper panel, with sound, using the same fast display drive as the games. The board plays files that a script on your computer has already converted, so all the tone mapping and dithering that make a picture look right on e-paper happen on the PC, where you can preview and tune them.

> [!WARNING]
> Video drives the panel continuously at up to 30 updates a second, like gameplay. The warning about custom waveforms and panel life in the README applies here too.

## Convert a video

You need Python 3 with `numpy`, and `ffmpeg` on your PATH.

```sh
python3 tools/video_convert.py movie.mp4 /path/to/sdcard/videos/movie.ibv
```

Put the `.ibv` files in a `videos` folder on the card. The Home menu has a **VIDEOS** entry that lists them.

Useful options (all have defaults that work for typical films):

| Option | What it does |
| --- | --- |
| `--bits 2` (default) / `--bits 1` | Four panel shades (best with the board in grayscale mode) or black and white (sharper motion, works in either mode). |
| `--fit fit` (default) / `--fit fill` | Whole picture with black bars, or crop to fill the screen. |
| `--fps N` | Frames per second, at most 30. Lower rates ghost less and make smaller files. |
| `--start S`, `--duration S` | Convert only part of a video. Good for tuning. |
| `--preview out.mp4` | Also write a simulated panel video, so you can judge the tone settings on a PC screen. |
| `--no-audio` | Leave the sound out. |

Convert 20 seconds first (`--start 60 --duration 20 --preview p.mp4`), check the preview, adjust, then convert the whole thing.

### Getting the contrast right

E-paper has a small contrast range, crushes shadows and shows its grays unevenly. The converter compensates in steps, each with an option:

1. **Auto levels** (`--auto-levels`, `--max-gain`, `--level-smoothing`, `--scene-cut`): every scene is stretched to the panel's full black and white, smoothly over time so brightness does not pump, and reset on cuts. `--max-gain` stops dark noisy scenes from being blown up.
2. **Tone curve** (`--gamma`, `--contrast`, `--brightness`): gamma above 1 lifts shadows; contrast adds an S-curve. Dark films usually want `--gamma 1.3`.
3. **Sharpening** (`--sharpen`, `--sharpen-radius`): detail that survives a 200 pixel screen. Lower it for animation, raise it for text.
4. **Denoise** (`--denoise`): film grain would make every pixel flicker; the converter smooths it over time first.
5. **Dither** (`--dither`, `--gray-levels`, `--panel-gamma`, `--stability`): an ordered dither in linear reflectance, the way neighbouring dots mix on the glass. The panel's two grays are not evenly spaced between black and white: `--gray-levels 0.12,0.42` is the default guess for the dark and light gray. `--stability` keeps a pixel unchanged unless it really changed, which cuts ghosting and flicker.

### Measure your panel's grays

```sh
python3 tools/video_convert.py --calibrate calibrate.ibv
```

Copy `calibrate.ibv` to `/videos`, set Settings to grayscale, and play it. It shows a solid dark gray (rows 1 to 5) and light gray (rows 6 to 10) beside a black and white mix. The script prints each row's mix. Find the row where both halves look alike from arm's length and pass the fractions of the best dark and light rows as `--gray-levels D,L`. Do this once per board.

## Controls

| Action | Board | Controller |
| --- | --- | --- |
| Pause / resume | BOOT | A |
| Seek ahead 10 s | PWR | Right (hold to repeat) |
| Seek back 10 s | | Left (hold to repeat) |
| Seek 60 s | | Up ahead, Down back |
| Exit | both buttons together | B |

The board buttons are enough; no controller is needed. Seeking while paused shows the new picture and stays paused. A strip with the time appears in the black bar below the picture when you pause or seek. Videos that fill the whole screen have no bar, so there is no on-screen indicator.

## How it works

Each video frame is one equal-sized chunk in the file: the picture in the display driver's own format, followed by that frame's sound. The `.ibv` header and layout are described in `main/video_format.h`.

- A reader task fills a ring of 20 chunks from the card, ahead of the clock.
- A clock task shows frame *n* at its time and queues frame *n+1*'s sound half a frame later, so the audio queue stays shallow and the sound is the timing reference. After a stall it restarts the schedule instead of racing to catch up.
- The display task takes the newest picture each 33 ms slot, exactly like the game loop, and drops frames it cannot show in time. In grayscale mode a 2-bit picture goes to the driver's game view; in dithered mode it is turned into the same 4×4 ordered pattern the Game Boy view uses; a 1-bit picture is copied straight to the panel.

At 30 fps a 2-bit film takes about 240 KiB/s and a 1-bit film 210 KiB/s, so a two-hour film is 1.5 to 2 GB. The card is read at 20 MHz in 1-bit mode, several times faster than needed.

## Limits

- The panel is 200×200 and can update about 30 times a second. Fast motion ghosts, and more so in grayscale than in black and white.
- 2-bit pictures are at most 200×180, the size the grayscale planner supports.
- Sound is mono at 31.25 kHz, the board's audio clock.
- Files must be made by `tools/video_convert.py`; the board does not decode other formats.

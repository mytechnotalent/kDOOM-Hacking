# Chapter 25 - Sound

> **Before you start:** [Chapter 24 - Triggers](chapter-24-triggers.md)
>
> **Goal:** turn Doom's DMX sound lumps into raylib sounds and play them with distance
> volume and stereo panning.
>
> **Files:** `src/sound.h` lines 1-69 (the whole file), `src/sound.c` lines 1-132 (the
> whole file)

## What you'll build

Until now kDOOM has been silent. Doors open, monsters die and the pistol fires without a
sound. In this chapter you write the two files that give kDOOM its voice:

- `src/sound.h` - four public functions: open the audio device, close it, say where the
  listener (the player) is, and play a sound from a place in the map.
- `src/sound.c` - finds a sound lump such as `DSPISTOL` in the WAD, hands its samples to
  raylib, keeps four copies ("voices") of each sound so that a fast weapon can overlap
  its own sound, and sets the volume and the left/right balance from the distance and
  direction between the sound and the player.

The whole module is 132 + 69 lines. Every other part of kDOOM that makes a noise calls
just one function, `sound_play`, with a short name like `"PISTOL"` and a map position.

At the end of the chapter you build a small stand-alone program,
`CHAPTERS/examples/ch25`, that loads `doom1.wad`, opens the audio device and plays the
pistol sound three times: in the middle, from the left and from far away on the right.

## New idea: a sound is a list of numbers

A loudspeaker is a paper cone that a magnet pushes forward and pulls back. If the cone
moves back and forth a few hundred times per second you hear a tone. A computer controls
the cone by sending it a list of numbers, one number per tiny moment of time. Each
number says where the cone should be at that moment. Such a number is called a
**sample**.

Three facts describe a list of samples completely:

- **Sample rate** - how many samples are played per second. Doom's sounds use 11025
  samples per second. The id source names this value `SAMPLERATE`:
  `#define SAMPLERATE 11025 // Hz` `[DOOM i_sound.c:99]`.
- **Sample size** - how many bits each sample has. Doom's sounds use 8 bits, so a sample
  is one byte with a value from 0 to 255. The cone's rest position is the middle value,
  128. Values above 128 push the cone one way, values below pull it the other way.
- **Channels** - how many separate lists play at once. One channel is **mono** (one
  speaker signal). Two channels is **stereo** (a left and a right signal). Doom's
  sounds are mono.

A **frame** is one moment of sound: one sample for every channel. A mono sound has one
sample per frame, a stereo sound two. raylib counts sound length in frames.

Worked example: the pistol sound in `doom1.wad` has 5629 playable samples at 11025
samples per second, so it lasts 5629 / 11025 = 0.51 seconds, about half a second.

### Volume and pan

**Volume** is a multiplier on every sample. Volume 1.0 plays the sound as recorded;
volume 0.5 halves every sample's distance from the rest position, which sounds quieter;
volume 0.0 is silence.

**Pan** (short for panorama) decides how much of a mono sound goes to the left speaker
and how much to the right. In raylib, pan 0.5 is the center, and the pan value is the
share given to the left channel (you will see the mixer code below that proves it).

Doom makes far sounds quieter and puts sounds on the side where they happen. kDOOM does
the same with two small formulas, worked out with real numbers later in this chapter.

## The DMX sound lump

Doom's sound effects are lumps whose names start with `DS` ("digital sound"): `DSPISTOL`,
`DSSHOTGN`, `DSDOROPN` (door open) and so on. The format is often called the **DMX**
format after the sound library the original DOS game used. The lump is a small header
followed by raw 8-bit samples.

### What the id source shows

The released Linux source loads a sound effect in the function `getsfx`
`[DOOM i_sound.c:186]`. It builds the lump name from the sound name with a `ds` prefix:

```c
    sprintf(name, "ds%s", sfxname);
```

That line is `[DOOM i_sound.c:201]`. If the lump is missing it falls back to the pistol
sound `[DOOM i_sound.c:213-216]`:

```c
    if ( W_CheckNumForName(name) == -1 )
      sfxlump = W_GetNumForName("dspistol");
    else
      sfxlump = W_GetNumForName(name);
```

It pads the samples with the value 128 (silence, the cone's rest position)
`[DOOM i_sound.c:240-241]`:

```c
    for (i=size ; i<paddedsize+8 ; i++)
        paddedsfx[i] = 128;
```

and returns a pointer that skips the first 8 bytes of the lump, the header
`[DOOM i_sound.c:250]`:

```c
    return (void *) (paddedsfx + 8);
```

So the id source confirms three facts: the name prefix `ds`, an 8-byte header, and
unsigned 8-bit samples whose silence value is 128. The id source does not read the
fields inside the header; it plays everything at the one rate `SAMPLERATE`.

### What the bytes show

The rest of the format can be read straight from the data. Here are the first 40 bytes
of the `DSPISTOL` lump in `doom1.wad` (lump number 110, 5669 bytes long), printed in
hexadecimal:

```
03 00 11 2B 1D 16 00 00 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E
7E 7D 7D 7C 5A 25 12 00 00 00 00 04 23 76 FF FF
```

and the last 24 bytes:

```
7F 7E 7F 7E 7F 7E 7F 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E 7E
```

Decode the header byte by byte. Numbers in a WAD are little-endian: the first byte is
the low part (see Preamble 2).

| Offset | Bytes | Value | Meaning |
|--------|-------|-------|---------|
| 0 | `03 00` | 0x0003 = 3 | format number; 3 means digital samples |
| 2 | `11 2B` | 0x2B11 = 11025 | sample rate in samples per second |
| 4 | `1D 16 00 00` | 0x0000161D = 5661 | number of sample bytes that follow the header |
| 8 | `7E` x 16 | 126 each | 16 padding bytes, a copy of the first sample |
| 24 | `7E 7D 7D 7C 5A ...` | | the real samples |
| size - 16 | `7E` x 16 | | 16 padding bytes, a copy of the last sample |

Check the arithmetic: the lump is 5669 bytes, the header is 8 bytes, and
5669 - 8 = 5661, exactly the count stored at offset 4. That count includes the 16
padding bytes at the front and the 16 at the back, so the playable samples number
5661 - 32 = 5629, and they start at offset 8 + 16 = 24.

kDOOM reads the format with exactly these numbers: format must be 3, the rate is the
16-bit value at offset 2, the count is the 32-bit value at offset 4 minus 32, and the
samples start at offset 24. You will see each of these in `load_sfx` and `find_sfx`.

## How the original Doom placed sounds in space

The original game made a sound quieter with distance and moved it left or right with
direction, in `S_AdjustSoundParams` `[DOOM s_sound.c:753]`. Its constants are at the
top of `s_sound.c`:

```c
#define S_CLIPPING_DIST		(1200*0x10000)
```

`[DOOM s_sound.c:55]` - beyond 1200 map units a sound is not played.

```c
#define S_CLOSE_DIST		(160*0x10000)
```

`[DOOM s_sound.c:61]` - closer than 160 map units a sound plays at full volume.

(The `*0x10000` converts the number to Doom's 16.16 fixed-point format; kDOOM uses
`float` instead, so it simply writes 1200 and 160.)

Between the two distances the volume falls in a straight line
`[DOOM s_sound.c:811-814]`:

```c
	// distance effect
	*vol = (snd_SfxVolume
		* ((S_CLIPPING_DIST - approx_dist)>>FRACBITS))
	    / S_ATTENUATOR; 
```

where `S_ATTENUATOR` is `1200 - 160 = 1040` `[DOOM s_sound.c:64]`. The left/right
separation comes from the sine of the angle between the listener's facing and the
direction to the sound `[DOOM s_sound.c:793]`:

```c
    *sep = 128 - (FixedMul(S_STEREO_SWING,finesine[angle])>>FRACBITS);
```

with `S_STEREO_SWING` 96 `[DOOM s_sound.c:74]` and the center value `NORM_SEP` 128
`[DOOM s_sound.c:71]`. Finally, a sound made by the player himself is always centered
`[DOOM s_sound.c:304-324]`: when the origin is the player (`origin !=
players[consoleplayer].mo` is false) the code takes the `else` branch and sets
`sep = NORM_SEP`.

kDOOM keeps the ideas (silent past 1200, full volume inside 160, a sine for the side,
centered when the sound is at the listener) but uses its own simpler numbers. The
differences are noted line by line below.

## The raylib audio functions kDOOM calls

raylib's audio module is `raudio.c`. Inside, it uses the miniaudio library to talk to
the sound card. Every function below is declared in `raylib.h` and implemented in
`raudio.c`; each one is quoted from the raylib 5.5 source.

### The `Wave` struct: samples in memory

A `Wave` describes a block of samples that you already have in memory
`[raylib.h:449-455]`:

```c
typedef struct Wave {
    unsigned int frameCount;    // Total number of frames (considering channels)
    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
    void *data;                 // Buffer data pointer
} Wave;
```

The five fields are exactly the facts from "a sound is a list of numbers": how many
frames, how fast, how many bits, how many channels, and where the bytes are. The order
matters, because kDOOM fills the struct with a positional initializer (values listed in
field order, `[C11 6.7.9]`).

### The `Sound` struct: a playable sound

A `Sound` is what you pass to `PlaySound` `[raylib.h:474-477]`:

```c
typedef struct Sound {
    AudioStream stream;         // Audio stream
    unsigned int frameCount;    // Total number of frames (considering channels)
} Sound;
```

and its `AudioStream` holds a pointer to raylib's internal buffer `[raylib.h:464-471]`:

```c
typedef struct AudioStream {
    rAudioBuffer *buffer;       // Pointer to internal data used by the audio system
    rAudioProcessor *processor; // Pointer to internal data processor, useful for audio effects

    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
} AudioStream;
```

This matters for kDOOM: a `Sound` is a small value that contains a **pointer** to the
real buffer. Copying a `Sound` into another variable copies the pointer, not the buffer,
so calling `SetSoundVolume` on the copy changes the one shared buffer. `sound_play`
relies on this.

### `InitAudioDevice`

Declared `RLAPI void InitAudioDevice(void);` `[raylib.h:1627]`, implemented at
`[raudio.c:459]`. It creates a miniaudio context, then a playback device with raylib's
fixed output format `[raudio.c:474-481]`:

```c
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = NULL;  // NULL for the default playback AUDIO.System.device
    config.playback.format = AUDIO_DEVICE_FORMAT;
    config.playback.channels = AUDIO_DEVICE_CHANNELS;
    config.capture.pDeviceID = NULL;  // NULL for the default capture AUDIO.System.device
    config.capture.format = ma_format_s16;
    config.capture.channels = 1;
    config.sampleRate = AUDIO_DEVICE_SAMPLE_RATE;
```

The format constants are set in `config.h` `[config.h:256-258]`:

```c
#define AUDIO_DEVICE_FORMAT    ma_format_f32    // Device output format (miniaudio: float-32bit)
#define AUDIO_DEVICE_CHANNELS              2    // Device output channels: stereo
#define AUDIO_DEVICE_SAMPLE_RATE           0    // Device sample rate (device default)
```

So the device always plays 32-bit floating-point stereo, at whatever rate the sound card
prefers (0 means "the device default"). On the machine used to test this book the log
said `Sample rate: 48000 -> 48000`. Every sound you load is converted to that format.

If any step fails, the function prints a warning and returns early, for example
`[raudio.c:466-468]`:

```c
        TRACELOG(LOG_WARNING, "AUDIO: Failed to initialize context");
        return;
    }
```

Only at the very end, after everything worked, does it set the ready flag
`[raudio.c:521]`:

```c
    AUDIO.System.isReady = true;
```

That is why a game must not assume the audio device opened: a computer with no sound
card, or a sound card in use, makes `InitAudioDevice` return without setting the flag.

### `IsAudioDeviceReady`

Declared `RLAPI bool IsAudioDeviceReady(void);` `[raylib.h:1629]`, implemented at
`[raudio.c:544-547]`:

```c
bool IsAudioDeviceReady(void)
{
    return AUDIO.System.isReady;
}
```

It just reports the flag that `InitAudioDevice` set. kDOOM stores the answer in its own
variable `ready` and refuses to load or play anything when it is false.

### `CloseAudioDevice`

Declared `RLAPI void CloseAudioDevice(void);` `[raylib.h:1628]`, implemented at
`[raudio.c:525-541]`:

```c
void CloseAudioDevice(void)
{
    if (AUDIO.System.isReady)
    {
        ma_mutex_uninit(&AUDIO.System.lock);
        ma_device_uninit(&AUDIO.System.device);
        ma_context_uninit(&AUDIO.System.context);

        AUDIO.System.isReady = false;
        RL_FREE(AUDIO.System.pcmBuffer);
        AUDIO.System.pcmBuffer = NULL;
        AUDIO.System.pcmBufferSize = 0;

        TRACELOG(LOG_INFO, "AUDIO: Device closed successfully");
    }
    else TRACELOG(LOG_WARNING, "AUDIO: Device could not be closed, not currently initialized");
}
```

Calling it when the device is not open only prints a warning. kDOOM avoids even that
warning by checking `ready` first.

### `LoadSoundFromWave`

Declared `RLAPI Sound LoadSoundFromWave(Wave wave);` `[raylib.h:1638]`, implemented at
`[raudio.c:924-962]`. The important part:

```c
        ma_format formatIn = ((wave.sampleSize == 8)? ma_format_u8 : ((wave.sampleSize == 16)? ma_format_s16 : ma_format_f32));
        ma_uint32 frameCountIn = wave.frameCount;

        ma_uint32 frameCount = (ma_uint32)ma_convert_frames(NULL, 0, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, NULL, frameCountIn, formatIn, wave.channels, wave.sampleRate);
        if (frameCount == 0) TRACELOG(LOG_WARNING, "SOUND: Failed to get frame count for format conversion");

        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, frameCount, AUDIO_BUFFER_USAGE_STATIC);
```

(`[raudio.c:939-945]`). Read it slowly:

1. `wave.sampleSize == 8` selects `ma_format_u8`, unsigned 8-bit. That is exactly
   Doom's format: bytes 0..255 with silence at 128. kDOOM passes 8.
2. The first `ma_convert_frames` call, with a `NULL` output, only computes how many
   frames the converted sound will have at the device's rate and channel count.
   For the pistol at 48000 Hz that is about 5629 x 48000 / 11025 = 24507 frames.
3. `LoadAudioBuffer` allocates a new buffer of that size, in raylib's own memory.

Then the samples are converted into that new buffer `[raudio.c:952]`:

```c
        frameCount = (ma_uint32)ma_convert_frames(audioBuffer->data, frameCount, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, wave.data, frameCountIn, formatIn, wave.channels, wave.sampleRate);
```

The conversion reads `wave.data` and writes `audioBuffer->data`. The input is never
written and never freed (the comment above the function says
`// NOTE: Wave data must be unallocated manually` `[raudio.c:923]`). That is why kDOOM
can point `wave.data` straight into the WAD file's bytes: raylib makes its own copy, and
the WAD bytes stay untouched.

`LoadAudioBuffer` also sets the starting volume and pan of every new buffer
`[raudio.c:593-595]`:

```c
    audioBuffer->volume = 1.0f;
    audioBuffer->pitch = 1.0f;
    audioBuffer->pan = 0.5f;
```

### `LoadSoundAlias`

Declared `RLAPI Sound LoadSoundAlias(Sound source);` with the comment "Create a new sound
that shares the same sample data as the source sound, does not own the sound data"
`[raylib.h:1639]`, implemented at `[raudio.c:967-993]`:

```c
    if (source.stream.buffer->data != NULL)
    {
        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, 0, AUDIO_BUFFER_USAGE_STATIC);
```

The size argument is `0`, so no sample memory is allocated (`if (sizeInFrames > 0)
audioBuffer->data = RL_CALLOC(...)` `[raudio.c:577]`). Then the alias borrows the
source's data pointer `[raudio.c:981-983]`:

```c
        audioBuffer->sizeInFrames = source.stream.buffer->sizeInFrames;
        audioBuffer->volume = source.stream.buffer->volume;
        audioBuffer->data = source.stream.buffer->data;
```

An **alias** is therefore a second playback head on the same samples. It has its own
position, volume and pan, but no samples of its own. This is how kDOOM plays the same
sound up to four times at once with only one copy of the converted samples.

Note the first line: `source.stream.buffer->data` reads through `source.stream.buffer`.
If the source sound failed to load, `buffer` is `NULL` and this would crash. kDOOM only
calls `LoadSoundAlias` after `IsAudioDeviceReady` said yes and on a lump it has checked.

### `UnloadSound` and `UnloadSoundAlias`

Declared `RLAPI void UnloadSound(Sound sound);` `[raylib.h:1643]` and
`RLAPI void UnloadSoundAlias(Sound alias);` `[raylib.h:1644]`. `UnloadSound`
`[raudio.c:1018-1022]` frees the buffer through `UnloadAudioBuffer`, which frees the
samples too `[raudio.c:621-630]`:

```c
void UnloadAudioBuffer(AudioBuffer *buffer)
{
    if (buffer != NULL)
    {
        UntrackAudioBuffer(buffer);
        ma_data_converter_uninit(&buffer->converter, NULL);
        RL_FREE(buffer->data);
        RL_FREE(buffer);
    }
}
```

`UnloadSoundAlias` `[raudio.c:1024-1033]` frees only the alias's own buffer record, not
the shared samples:

```c
void UnloadSoundAlias(Sound alias)
{
    // Untrack and unload just the sound buffer, not the sample data, it is shared with the source for the alias
    if (alias.stream.buffer != NULL)
    {
        UntrackAudioBuffer(alias.stream.buffer);
        ma_data_converter_uninit(&alias.stream.buffer->converter, NULL);
        RL_FREE(alias.stream.buffer);
    }
}
```

So the rule is: unload every alias with `UnloadSoundAlias`, and the source with
`UnloadSound`, never the other way round. Calling `UnloadSound` on an alias would free
the shared samples while the source still uses them.

### `PlaySound`

Declared `RLAPI void PlaySound(Sound sound);` `[raylib.h:1649]`, implemented at
`[raudio.c:1172-1175]` as a call to `PlayAudioBuffer`, which is
`[raudio.c:645-655]`:

```c
void PlayAudioBuffer(AudioBuffer *buffer)
{
    if (buffer != NULL)
    {
        ma_mutex_lock(&AUDIO.System.lock);
        buffer->playing = true;
        buffer->paused = false;
        buffer->frameCursorPos = 0;
        ma_mutex_unlock(&AUDIO.System.lock);
    }
}
```

Two facts follow. First, `PlaySound` does not wait: it sets a flag and returns
immediately, and miniaudio's own thread mixes the sound into the output while your game
keeps running. Second, `frameCursorPos = 0` restarts the buffer from the beginning. If
you call `PlaySound` on a sound that is still playing, the old playback is cut off. That
is the reason kDOOM keeps four voices per sound: a chaingun firing every few ticks plays
voice 0, then voice 1, then voice 2, so each shot finishes instead of being cut off.

### `SetSoundVolume`

Declared `RLAPI void SetSoundVolume(Sound sound, float volume);` "(1.0 is max level)"
`[raylib.h:1654]`, implemented at `[raudio.c:1206-1209]` as a call to
`SetAudioBufferVolume`, `[raudio.c:688-696]`:

```c
void SetAudioBufferVolume(AudioBuffer *buffer, float volume)
{
    if (buffer != NULL)
    {
        ma_mutex_lock(&AUDIO.System.lock);
        buffer->volume = volume;
        ma_mutex_unlock(&AUDIO.System.lock);
    }
}
```

### `SetSoundPan`

Declared `RLAPI void SetSoundPan(Sound sound, float pan);` "(0.5 is center)"
`[raylib.h:1656]`, implemented at `[raudio.c:1218-1221]` as a call to
`SetAudioBufferPan`, `[raudio.c:717-728]`:

```c
void SetAudioBufferPan(AudioBuffer *buffer, float pan)
{
    if (pan < 0.0f) pan = 0.0f;
    else if (pan > 1.0f) pan = 1.0f;

    if (buffer != NULL)
    {
        ma_mutex_lock(&AUDIO.System.lock);
        buffer->pan = pan;
        ma_mutex_unlock(&AUDIO.System.lock);
    }
}
```

The value is clamped to 0..1.

### The mixer: what volume and pan actually do

When miniaudio needs more output it calls raylib's callback, which adds every playing
buffer into the output with `MixAudioFrames` `[raudio.c:2585]`. For a stereo device:

```c
    const float localVolume = buffer->volume;
    const ma_uint32 channels = AUDIO.System.device.playback.channels;

    if (channels == 2)  // We consider panning
    {
        const float left = buffer->pan;
        const float right = 1.0f - left;

        // Fast sine approximation in [0..1] for pan law: y = 0.5f*x*(3 - x*x);
        const float levels[2] = { localVolume*0.5f*left*(3.0f - left*left), localVolume*0.5f*right*(3.0f - right*right) };
```

(`[raudio.c:2587-2596]`), followed by `frameOut[0] += (frameIn[0]*levels[0]);` and
`frameOut[1] += (frameIn[1]*levels[1]);` `[raudio.c:2603-2604]`. Channel 0 of a stereo
stream is the front left speaker in miniaudio's standard channel map
(`case 0: return MA_CHANNEL_FRONT_LEFT;` `[external/miniaudio.h:55141]`). So
`buffer->pan` is the **left** share: pan 1.0 is fully left, pan 0.0 fully right. That is
why `sound.c` documents its pan as "0.5 center, 1.0 left".

Worked example: pan 0.5, volume 1.0 gives
`levels = 0.5 x 0.5 x (3 - 0.25) = 0.6875` for both speakers. Pan 0.9, volume 0.6667
gives `left = 0.6667 x 0.5 x 0.9 x (3 - 0.81) = 0.657` and
`right = 0.6667 x 0.5 x 0.1 x (3 - 0.01) = 0.0997`: the sound is almost entirely in the
left speaker.

## The code

`sound.h` is the public interface. Nobody outside `sound.c` needs to know about `Sound`,
`Wave` or raylib, so the header does not even include `raylib.h`.

**`src/sound.h` lines 1-28**

```c
/**
 * @file sound.h
 * @brief Header for sound effects API (DMX lumps played through raylib)
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

**`src/sound.h` lines 30-69**

```c
#ifndef SOUND_H
#define SOUND_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Open the audio device
 */
void sound_init(void);

/**
 * @brief Close the audio device and free every loaded sound
 */
void sound_close(void);

/**
 * @brief Set where the listener is, for volume and panning
 *
 * @param x listener x
 * @param y listener y
 * @param angle listener facing in radians
 */
void sound_listener(float x, float y, float angle);

/**
 * @brief Play a sound effect from a position
 *
 * @param name sound name without the DS prefix (for example PISTOL), or NULL
 * @param x source x
 * @param y source y
 */
void sound_play(const char *name, float x, float y);

#ifdef __cplusplus
}
#endif

#endif // SOUND_H
```

`sound.c` is the implementation.

**`src/sound.c` lines 1-28**

```c
/**
 * @file sound.c
 * @brief Implementation of sound effects (DMX lumps played through raylib)
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

**`src/sound.c` lines 30-56**

```c
#include "sound.h"
#include "wad.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Copies of each sound that may play at the same time.
#define VOICES 4
// Distance at which a sound becomes silent.
#define CLIP_DIST 1200.0f

/**
 * @brief A loaded sound effect and its overlapping voices
 */
typedef struct {
  Sound voice[VOICES]; // Base sound followed by aliases.
  int next;            // Voice to use next.
  bool loaded;         // Voices are valid.
} sfx_t;

// Loaded sounds indexed by lump.
static sfx_t *sfx = NULL;
// Listener position and facing.
static float lx, ly, la;
// Audio device is open.
static bool ready = false;
```

**`src/sound.c` lines 58-101**

```c
/**
 * @brief Decode a DMX sound lump into raylib voices
 *
 * @param s destination
 * @param l DMX lump: format 3, rate, sample count, 16 pad bytes, samples
 */
static void load_sfx(sfx_t *s, const lump_t *l) {
  int count = wad_i32(l->data + 4) - 32;
  Wave w = {(unsigned)(count > 0 ? count : 0),
            (unsigned)(wad_i16(l->data + 2) & 0xFFFF), 8, 1,
            (void *)(l->data + 24)};
  s->voice[0] = LoadSoundFromWave(w);
  for (int i = 1; i < VOICES; ++i)
    s->voice[i] = LoadSoundAlias(s->voice[0]);
  s->loaded = true;
}

/**
 * @brief Find, and load on first use, a sound by name
 *
 * @param name sound name without the DS prefix
 * @return sound or NULL if missing
 */
static sfx_t *find_sfx(const char *name) {
  char lump[16];
  snprintf(lump, sizeof(lump), "DS%s", name);
  int i = wad_find(lump);
  if (i < 0 || wad_lump(i)->size < 32 || wad_i16(wad_lump(i)->data) != 3)
    return NULL;
  if (!sfx[i].loaded)
    load_sfx(&sfx[i], wad_lump(i));
  return &sfx[i];
}

/**
 * @brief Stereo pan of a position relative to the listener
 *
 * @param x source x
 * @param y source y
 * @return raylib pan, 0.5 center, 1.0 left
 */
static float pan_for(float x, float y) {
  return 0.5f + 0.4f * sinf(atan2f(y - ly, x - lx) - la);
}
```

**`src/sound.c` lines 103-132**

```c
void sound_init(void) {
  InitAudioDevice();
  ready = IsAudioDeviceReady();
  sfx = calloc((size_t)wad_count(), sizeof(sfx_t));
}

void sound_close(void) {
  for (int i = 0; ready && i < wad_count(); ++i)
    for (int k = VOICES - 1; sfx[i].loaded && k >= 0; --k)
      k ? UnloadSoundAlias(sfx[i].voice[k]) : UnloadSound(sfx[i].voice[k]);
  if (ready)
    CloseAudioDevice();
}

void sound_listener(float x, float y, float angle) {
  lx = x;
  ly = y;
  la = angle;
}

void sound_play(const char *name, float x, float y) {
  sfx_t *s = ready && name ? find_sfx(name) : NULL;
  float d = hypotf(x - lx, y - ly), vol = 1.0f - d / CLIP_DIST;
  if (!s || vol <= 0.0f)
    return;
  Sound v = s->voice[s->next++ % VOICES];
  SetSoundVolume(v, d < 160.0f ? 1.0f : vol);
  SetSoundPan(v, d < 1.0f ? 0.5f : pan_for(x, y));
  PlaySound(v);
}
```

## Line by line

### `sound.h`: the license header (lines 1-28)

```c
/**
 * @file sound.h
 * @brief Header for sound effects API (DMX lumps played through raylib)
 * @author Kevin Thomas
 * @date 2026
```

`/**` opens a comment that ends at `*/` on line 28 `[C11 6.4.9]`. Because it begins with
two stars, Doxygen (the documentation tool from Preamble 23) reads it. `@file` names the
file, `@brief` gives a one-line summary: this header is the API (the set of public
functions) for sound effects, where the sounds are DMX lumps and raylib plays them.
`@author` and `@date` say who wrote it and when.

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

A blank comment line, then the license name and the copyright line. The MIT License
lets anyone use, copy and change the code as long as this notice stays.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The permission sentence: anyone who gets the code may use, copy, modify, merge,
publish, distribute, sublicense and sell it, under the condition that follows.

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

The condition: keep the copyright notice and this permission notice in every copy.

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

The warranty disclaimer, in capitals as the license requires: the software comes "as
is", and the authors are not liable for any damage. Line 28, ` */`, ends the comment.
The compiler ignores all 28 lines; a comment is replaced by one space
`[C11 5.1.1.2]` (translation phase 3).

Line 29 is blank and separates the header comment from the code.

### `sound.h`: the include guard (lines 30-31 and 69)

```c
#ifndef SOUND_H
#define SOUND_H
```

`#ifndef SOUND_H` means "compile what follows only if the macro `SOUND_H` is not
defined yet" `[C11 6.10.1]`. The next line defines it `[C11 6.10.3]`. The first time a
file includes `sound.h`, `SOUND_H` is undefined, so the body is read and the macro is
set. If the same file includes `sound.h` a second time (directly or through another
header), `SOUND_H` is already defined and everything up to the matching `#endif` is
skipped. This is called an **include guard**; it stops the same declarations from being
read twice.

Line 32 is blank.

### `sound.h`: the C++ wrapper (lines 33-35 and 65-67)

```c
#ifdef __cplusplus
extern "C" {
#endif
```

`__cplusplus` is a macro that C++ compilers define and C compilers must not
(`The implementation shall not predefine the macro __cplusplus` `[C11 6.10.8]`). When a
C compiler reads this header, `#ifdef __cplusplus` is false and `extern "C" {` is
skipped. When a C++ compiler reads it, `extern "C" {` tells C++ that the functions
inside use C names, so a C++ program could link against kDOOM's C code. kDOOM itself is
pure C, so for us these lines do nothing, but they are part of the project's header
style (see Chapter 2).

Line 36 is blank.

### `sound.h`: `sound_init` (lines 37-40)

```c
/**
 * @brief Open the audio device
 */
void sound_init(void);
```

A Doxygen block with a `@brief` and then the **prototype**: the declaration of a
function without its body `[C11 6.7.6.3]`. `void` before the name means it returns
nothing; `(void)` in the parentheses means it takes no arguments (an empty `()` would
mean "unspecified arguments" in C, which is why kDOOM always writes `void`). The body is
in `sound.c` line 103.

Line 41 is blank.

### `sound.h`: `sound_close` (lines 42-45)

```c
/**
 * @brief Close the audio device and free every loaded sound
 */
void sound_close(void);
```

The opposite of `sound_init`: closes the device and frees the sounds. Called once when
the game quits.

Line 46 is blank.

### `sound.h`: `sound_listener` (lines 47-54)

```c
/**
 * @brief Set where the listener is, for volume and panning
 *
 * @param x listener x
 * @param y listener y
 * @param angle listener facing in radians
 */
void sound_listener(float x, float y, float angle);
```

The **listener** is the ears: the place the sounds are heard from. In kDOOM that is the
player. Three `@param` lines document the three `float` parameters: the map x and y of
the listener and the direction it faces, in **radians** (a full turn is 2 x pi = 6.2832
radians; see Preamble 21). kDOOM measures angles with 0 pointing east (positive x) and
counterclockwise positive, so pi/2 = 1.5708 faces north (positive y). `sound.c` keeps
these three numbers and uses them in every `sound_play`.

Line 55 is blank.

### `sound.h`: `sound_play` (lines 56-63)

```c
/**
 * @brief Play a sound effect from a position
 *
 * @param name sound name without the DS prefix (for example PISTOL), or NULL
 * @param x source x
 * @param y source y
 */
void sound_play(const char *name, float x, float y);
```

The one function the rest of the game calls. `name` is a pointer to a C string such as
`"PISTOL"`; `const char *` promises that `sound_play` will only read the characters
`[C11 6.7.3]`. The comment says the name is given **without** the `DS` prefix, and that
`NULL` is allowed: many things in the thing table (Chapter 10) have no sound for some
event, and their sound name pointer is `NULL`. Passing it straight to `sound_play`
plays nothing. `x` and `y` are the map position the sound comes from.

Line 64 is blank.

```c
#ifdef __cplusplus
}
#endif
```

The closing half of the C++ wrapper: for a C++ compiler, `}` closes the `extern "C" {`
block opened on line 34. A C compiler skips it.

Line 68 is blank.

```c
#endif // SOUND_H
```

Ends the `#ifndef SOUND_H` from line 30. The comment `// SOUND_H` just reminds the
reader which `#if` this `#endif` closes.

### `sound.c`: the license header (lines 1-28)

```c
/**
 * @file sound.c
 * @brief Implementation of sound effects (DMX lumps played through raylib)
 * @author Kevin Thomas
 * @date 2026
```

The same header comment as `sound.h`, except `@file sound.c` and the `@brief` says
"Implementation" instead of "Header". Lines 6-28 are the same MIT license text as in
`sound.h` lines 6-28, explained above:

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

Line 29 is blank.

### `sound.c`: the includes (lines 30-35)

```c
#include "sound.h"
#include "wad.h"
#include "raylib.h"
```

`#include "name"` copies the named file into this one before compiling
`[C11 6.10.2]`. The quoted form looks next to the current file first, then in the
include paths given with `-I` (the Makefile passes `-I$(RAYLIB)/include`).

- `sound.h` first: a source file always includes its own header first, so the compiler
  checks that the definitions below match the prototypes.
- `wad.h` for `lump_t`, `wad_find`, `wad_lump`, `wad_count`, `wad_i16` and `wad_i32`
  (Chapters 2 and 3). It also includes `<stdbool.h>`, which is where this file gets
  `bool`, `true` and `false` `[C11 7.18]`.
- `raylib.h` for `Wave`, `Sound` and the audio functions above.

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
```

`#include <name>` with angle brackets looks only in the system's include folders.

- `<math.h>` for `sinf`, `atan2f` and `hypotf` `[C11 7.12.4.6]`, `[C11 7.12.4.4]`,
  `[C11 7.12.7.3]`. The `f` suffix means the `float` version.
- `<stdio.h>` for `snprintf` `[C11 7.21.6.5]`.
- `<stdlib.h>` for `calloc` `[C11 7.22.3.2]`.

Line 36 is blank.

### `sound.c`: the constants (lines 37-40)

```c
// Copies of each sound that may play at the same time.
#define VOICES 4
```

A `//` comment (it runs to the end of the line `[C11 6.4.9]`) and a macro
`[C11 6.10.3]`. Wherever `VOICES` appears below, the preprocessor puts `4`. Four voices
means the same sound can be heard up to four times at once. A fifth `sound_play` of the
same sound restarts the oldest voice. Four is a kDOOM choice; it is enough for the
chaingun and plasma rifle to overlap their own shots.

```c
// Distance at which a sound becomes silent.
#define CLIP_DIST 1200.0f
```

`1200.0f` is a `float` constant (the `f` suffix makes it `float` instead of `double`
`[C11 6.4.4.2]`). At distance 1200 a sound's volume reaches 0. It is the same distance
as Doom's `S_CLIPPING_DIST` `[DOOM s_sound.c:55]`.

Line 41 is blank.

### `sound.c`: the `sfx_t` type (lines 42-49)

```c
/**
 * @brief A loaded sound effect and its overlapping voices
 */
```

A Doxygen comment for the type below: one loaded sound effect plus its overlapping
voices.

```c
typedef struct {
```

`typedef` gives a name to a type `[C11 6.7.8]`; here the type is an unnamed `struct`
`[C11 6.7.2.1]` and the name, given on line 49, is `sfx_t`.

```c
  Sound voice[VOICES]; // Base sound followed by aliases.
```

An array of four raylib `Sound` values. `voice[0]` is the **base** sound that owns the
converted samples (made by `LoadSoundFromWave`); `voice[1]`, `voice[2]` and `voice[3]`
are aliases that share them (made by `LoadSoundAlias`).

```c
  int next;            // Voice to use next.
```

The index of the voice to use for the next play. It only ever counts up; `sound_play`
takes it modulo 4.

```c
  bool loaded;         // Voices are valid.
```

`true` once `load_sfx` has filled `voice`. Before that the four `Sound` values are all
zero bytes and must not be played or unloaded.

```c
} sfx_t;
```

Closes the struct and names the type `sfx_t`. On a 64-bit Windows build a `Sound` is 40
bytes (an `AudioStream` of two pointers and three `unsigned int`, padded, plus a
`frameCount`), so an `sfx_t` is about 168 bytes; the exact size does not matter to the
code, which always uses `sizeof(sfx_t)`.

Line 50 is blank.

### `sound.c`: the file-scope variables (lines 51-56)

```c
// Loaded sounds indexed by lump.
static sfx_t *sfx = NULL;
```

`sfx` is a pointer to an array with **one `sfx_t` per WAD lump**. The index of a sound
in this array is the same as its lump index, so `DSPISTOL`, lump 110 in `doom1.wad`,
lives in `sfx[110]`. Most entries belong to lumps that are not sounds and stay unused;
this wastes some memory (about 1264 x 168 bytes, roughly 200 KB for `doom1.wad`) but
makes lookup trivial. `static` at file scope gives the variable **internal linkage**:
only `sound.c` can see it `[C11 6.2.2]`. It starts as `NULL` (no array) until
`sound_init` allocates it.

```c
// Listener position and facing.
static float lx, ly, la;
```

The listener's x, y and facing angle in radians, set by `sound_listener`. Three
variables declared in one line. File-scope variables without an initializer start at
zero `[C11 6.7.9]` (paragraph 10: objects with static storage duration are initialized
to zero), so before the first `sound_listener` the listener is at (0, 0) facing east.

```c
// Audio device is open.
static bool ready = false;
```

`true` only if `InitAudioDevice` succeeded. Every function checks it before touching
raylib's audio.

Line 57 is blank.

### `sound.c`: `load_sfx` (lines 58-73)

```c
/**
 * @brief Decode a DMX sound lump into raylib voices
 *
 * @param s destination
 * @param l DMX lump: format 3, rate, sample count, 16 pad bytes, samples
 */
```

The Doxygen comment documents a `static` function (static functions are documented in
the `.c` file, public ones in the header). It repeats the DMX layout you decoded above:
format 3, rate, sample count, 16 pad bytes, samples. `s` is the `sfx_t` to fill and `l`
the lump.

```c
static void load_sfx(sfx_t *s, const lump_t *l) {
```

`static` makes the function private to this file `[C11 6.2.2]`. It returns nothing and
takes a pointer to the destination and a pointer to a read-only lump.

```c
  int count = wad_i32(l->data + 4) - 32;
```

`l->data` points at the first byte of the lump. `l->data + 4` is the address of byte 4,
where the 32-bit sample count starts (pointer arithmetic, `[C11 6.5.6]`). `wad_i32`
(Chapter 3, `[kDOOM src/wad.c:112]`) reads 4 little-endian bytes into an `int32_t`.
Subtracting 32 removes the 16 padding bytes at each end.

For `DSPISTOL`: `wad_i32` reads `1D 16 00 00` = 5661, so `count = 5661 - 32 = 5629`.

```c
  Wave w = {(unsigned)(count > 0 ? count : 0),
            (unsigned)(wad_i16(l->data + 2) & 0xFFFF), 8, 1,
            (void *)(l->data + 24)};
```

These three lines declare a `Wave` named `w` and fill it with a brace list. The values
go to the fields in order `[C11 6.7.9]`: `frameCount`, `sampleRate`, `sampleSize`,
`channels`, `data`.

- `frameCount`: `(unsigned)(count > 0 ? count : 0)`. The conditional operator `?:`
  picks `count` if it is positive and `0` otherwise `[C11 6.5.15]`, so a broken lump
  with a count under 32 cannot produce a negative length. The cast `(unsigned)` converts
  the `int` to `unsigned int`, the field's type `[C11 6.5.4]`. For the pistol: 5629.
- `sampleRate`: `wad_i16(l->data + 2)` reads the 16-bit rate at offset 2. `wad_i16`
  (`[kDOOM src/wad.c:110]`) returns the value **sign-extended**, treating it as signed:
  rates up to 32767 come out right, but a rate of 44100 (bytes `44 AC`) would come out
  as 44100 - 65536 = -21436. `& 0xFFFF` keeps only the low 16 bits `[C11 6.5.10]`;
  for an `int` stored in two's complement (as on every machine kDOOM targets,
  `[C11 6.2.6.2]` allows it) that turns -21436 back into 44100. For the pistol:
  `11 2B` = 11025, unchanged by the mask.
- `sampleSize`: `8`, eight bits per sample, which `LoadSoundFromWave` turns into
  `ma_format_u8` `[raudio.c:939]`.
- `channels`: `1`, mono.
- `data`: `(void *)(l->data + 24)`, the address of byte 24, the first real sample. The
  lump data is `const uint8_t *`, but `Wave.data` is a plain `void *`. The cast removes
  `const` `[C11 6.5.4]`; it is safe because `LoadSoundFromWave` only reads from
  `wave.data` (it is the input of `ma_convert_frames`, `[raudio.c:952]`).

```c
  s->voice[0] = LoadSoundFromWave(w);
```

Converts the 8-bit mono 11025 Hz samples into a new 32-bit float stereo buffer at the
device rate and stores the resulting `Sound` in `voice[0]`. `=` copies the whole struct
returned by the function `[C11 6.5.16.1]`.

```c
  for (int i = 1; i < VOICES; ++i)
    s->voice[i] = LoadSoundAlias(s->voice[0]);
```

A `for` loop `[C11 6.8.5.3]` from 1 to 3 (it stops when `i < VOICES`, `i < 4`, is
false). Each turn makes an alias of `voice[0]`: a buffer record of its own that shares
the samples. `++i` adds one to `i` after each turn. The loop body is one statement, so
it needs no braces.

```c
  s->loaded = true;
}
```

Marks the sound as loaded so it is never loaded twice, and closes the function.

Line 74 is blank.

### `sound.c`: `find_sfx` (lines 75-90)

```c
/**
 * @brief Find, and load on first use, a sound by name
 *
 * @param name sound name without the DS prefix
 * @return sound or NULL if missing
 */
static sfx_t *find_sfx(const char *name) {
```

Doxygen for a function that takes a name such as `"PISTOL"` and returns a pointer to its
`sfx_t`, loading it the first time ("on first use", also called lazy loading). It
returns `NULL` if the WAD has no such sound. Loading lazily means starting the game does
not convert all of Doom's sounds; each is converted the first time it is heard.

```c
  char lump[16];
```

A local array of 16 `char` for the lump name. Lump names are at most 8 characters plus
the terminating NUL byte; 16 leaves room.

```c
  snprintf(lump, sizeof(lump), "DS%s", name);
```

`snprintf` writes formatted text into `lump`, never more than `sizeof(lump)` = 16 bytes
including the NUL, and always NUL-terminates it `[C11 7.21.6.5]`. `"DS%s"` means the
letters `DS` followed by the string `name`. `"PISTOL"` becomes `"DSPISTOL"`. This is the
same naming rule as Doom's `sprintf(name, "ds%s", sfxname);` `[DOOM i_sound.c:201]`;
kDOOM uses upper case, and `wad_find` ignores case anyway (Chapter 3).

```c
  int i = wad_find(lump);
```

`wad_find` returns the index of the **last** loaded lump with that name, or -1
(`[kDOOM src/wad.c:128]`). Searching from the end means a PWAD loaded after the IWAD can
replace a sound. For `doom1.wad` and `"DSPISTOL"`, `i = 110`.

```c
  if (i < 0 || wad_lump(i)->size < 32 || wad_i16(wad_lump(i)->data) != 3)
    return NULL;
```

Three reasons to give up, joined with `||` (logical OR). `||` evaluates left to right
and stops at the first true operand `[C11 6.5.14]`, which matters here: if `i < 0`, the
other two tests, which would read `wad_lump(-1)`, are never evaluated.

- `i < 0`: no such lump.
- `wad_lump(i)->size < 32`: too short to hold the 8-byte header plus 32 padding bytes.
  (A lump of exactly 32 bytes passes and gets a count of at most 0 samples, which the
  `count > 0 ? count : 0` in `load_sfx` handles.)
- `wad_i16(wad_lump(i)->data) != 3`: the first two bytes are not the format number 3.
  This rejects lumps that happen to start with `DS` but are not DMX sounds.

If any is true, return `NULL`: the caller plays nothing. Unlike the original game,
which substituted the pistol for a missing sound `[DOOM i_sound.c:213-214]`, kDOOM
stays silent.

```c
  if (!sfx[i].loaded)
    load_sfx(&sfx[i], wad_lump(i));
```

`sfx[i]` is the entry for lump `i`. `!` is logical NOT `[C11 6.5.3.3]`: if the entry is
not loaded yet, load it now. `&sfx[i]` is the address of the entry `[C11 6.5.3.2]`,
because `load_sfx` needs to write into it.

```c
  return &sfx[i];
}
```

Return the address of the entry, loaded now or earlier. The pointer stays valid because
`sfx` is never reallocated.

Line 91 is blank.

### `sound.c`: `pan_for` (lines 92-101)

```c
/**
 * @brief Stereo pan of a position relative to the listener
 *
 * @param x source x
 * @param y source y
 * @return raylib pan, 0.5 center, 1.0 left
 */
```

Doxygen: given the position of a sound, return the raylib pan, where 0.5 is the center
and 1.0 is fully left (as the mixer code above showed).

```c
static float pan_for(float x, float y) {
  return 0.5f + 0.4f * sinf(atan2f(y - ly, x - lx) - la);
}
```

The whole function is one expression. Take it from the inside out:

1. `y - ly` and `x - lx` are the vector from the listener to the sound.
2. `atan2f(dy, dx)` returns the angle of that vector in radians, from -pi to pi,
   measured counterclockwise from east `[C11 7.12.4.4]`. Note the order: `y` first.
3. `- la` subtracts the listener's facing. The result is the angle of the sound
   **relative to where the player looks**: 0 straight ahead, +pi/2 directly to the left,
   -pi/2 directly to the right (counterclockwise is to the left when you look along the
   facing direction).
4. `sinf(...)` of that angle is 0 ahead or behind, +1 fully left, -1 fully right
   `[C11 7.12.4.6]`.
5. `0.5f + 0.4f * ...` maps -1..+1 to 0.1..0.9. A sound never goes entirely to one
   speaker, so it can always be heard with both ears. Doom did the same with its swing of
   96 out of 128 `[DOOM s_sound.c:74]`, 0.75 of the way; kDOOM uses 0.4 out of 0.5,
   0.8 of the way.

Worked example, listener at (0, 0) facing east (`la = 0`):

| Sound at | atan2f | sinf | pan | heard |
|----------|--------|------|-----|-------|
| (300, 0) | 0 | 0 | 0.5 | center (ahead) |
| (0, 400) | 1.5708 | 1 | 0.9 | left |
| (0, -900) | -1.5708 | -1 | 0.1 | right |
| (100, 100) | 0.7854 | 0.7071 | 0.7828 | front left |
| (-300, 0) | 3.1416 | 0 | 0.5 | center (behind) |

Notice the last row: a sound directly behind is centered, like one in front. Stereo
alone cannot tell front from back.

Line 102 is blank.

### `sound.c`: `sound_init` (lines 103-107)

```c
void sound_init(void) {
```

The definition of the function declared in `sound.h` line 40. It has no `static`, so it
has external linkage and `main.c` can call it `[C11 6.2.2]`. Its Doxygen block is in the
header, so none is repeated here.

```c
  InitAudioDevice();
```

Opens the default playback device (see the raylib section above). kDOOM calls it after
the window is created (`[kDOOM src/main.c:371]`), but raudio does not need a window.

```c
  ready = IsAudioDeviceReady();
```

Asks raylib whether that worked and remembers the answer.

```c
  sfx = calloc((size_t)wad_count(), sizeof(sfx_t));
}
```

Allocates one `sfx_t` per lump with `calloc`, which also sets every byte to zero
`[C11 7.22.3.2]`. Zero bytes make every `loaded` field `false` and every `next` field 0.
`wad_count()` returns an `int`; the cast `(size_t)` converts it to the unsigned type
`calloc` expects. For `doom1.wad`, 1264 entries. The WAD must already be loaded when
`sound_init` runs, otherwise `wad_count()` is 0. The array is allocated even when the
device failed to open; then it simply stays unused. The function returns nothing and
does not check `calloc` for `NULL`: on failure, the first `find_sfx` would crash.

Line 108 is blank.

### `sound.c`: `sound_close` (lines 109-115)

```c
void sound_close(void) {
```

The definition of `sound_close` from `sound.h` line 45.

```c
  for (int i = 0; ready && i < wad_count(); ++i)
```

The outer loop walks every lump index `i`. Its condition is `ready && i < wad_count()`:
`&&` stops at the first false operand `[C11 6.5.13]`, so if the device never opened the
loop does not run even once, and no raylib unload function is called on sounds that were
never made.

```c
    for (int k = VOICES - 1; sfx[i].loaded && k >= 0; --k)
```

The inner loop walks the voices backwards: `k` = 3, 2, 1, 0, while the entry is loaded.
For an entry that was never loaded, `sfx[i].loaded` is false and the inner loop does not
run. Going backwards unloads the three aliases first and the base sound last.

```c
      k ? UnloadSoundAlias(sfx[i].voice[k]) : UnloadSound(sfx[i].voice[k]);
```

A conditional expression used as a statement. If `k` is not zero (an alias), call
`UnloadSoundAlias`; if `k` is 0 (the base), call `UnloadSound`. Both functions return
`void`, and C allows the second and third operands of `?:` to both have `void` type
`[C11 6.5.15]` (constraint: "both operands have void type"). The result is discarded;
only the call matters. This is the order raylib requires: the aliases borrow the base's
samples, so the base, whose `UnloadAudioBuffer` frees them `[raudio.c:627]`, must go
last.

```c
  if (ready)
    CloseAudioDevice();
}
```

Close the device, only if it was opened. The `sfx` array itself is not freed: the
program is about to exit, and the operating system reclaims all of its memory.

Line 116 is blank.

### `sound.c`: `sound_listener` (lines 117-121)

```c
void sound_listener(float x, float y, float angle) {
  lx = x;
  ly = y;
  la = angle;
}
```

Copies the three arguments into the file-scope variables `lx`, `ly` and `la`. `main.c`
calls it every frame with the camera position before rendering
(`[kDOOM src/main.c:703]`), so `sound_play` always measures from the latest position of
the player's eyes. Each assignment is one statement; four lines plus the braces keep the
function within the eight-line limit of the code style.

Line 122 is blank.

### `sound.c`: `sound_play` (lines 123-132)

```c
void sound_play(const char *name, float x, float y) {
```

The definition of the function declared at `sound.h` line 63.

```c
  sfx_t *s = ready && name ? find_sfx(name) : NULL;
```

Find the sound, or `NULL`. The condition `ready && name` is true only if the audio
device is open **and** `name` is not a null pointer (a pointer used as a condition is
true when it is not null, `[C11 6.5.13]`). Only then is `find_sfx(name)` called;
otherwise `s` is `NULL` `[C11 6.5.15]`. This is the line that makes `sound_play(NULL,
...)` safe and makes kDOOM run silently on a computer without sound.

```c
  float d = hypotf(x - lx, y - ly), vol = 1.0f - d / CLIP_DIST;
```

Two `float` variables in one declaration:

- `d` is the straight-line distance from the listener to the sound, computed with
  `hypotf`, which returns the square root of `dx*dx + dy*dy` without overflow
  `[C11 7.12.7.3]`. The original game used a fast approximation instead,
  `approx_dist = adx + ady - ((adx < ady ? adx : ady)>>1);` `[DOOM s_sound.c:771]`.
- `vol` is `1 - d / 1200`: 1 at distance 0, 0.5 at 600, 0 at 1200, negative beyond.
  `d` is already declared when `vol`'s initializer is evaluated, because each declarator
  is complete before the next one starts `[C11 6.2.1]` (scope begins just after the
  declarator).

```c
  if (!s || vol <= 0.0f)
    return;
```

Nothing to play if the sound was not found, or if it is 1200 units away or more. This
matches Doom refusing to start a sound beyond `S_CLIPPING_DIST`
`[DOOM s_sound.c:773-777]`.

```c
  Sound v = s->voice[s->next++ % VOICES];
```

Pick a voice. `s->next++` uses the current value of `next` and then adds one to it
`[C11 6.5.2.4]`. `% VOICES` takes the remainder after division by 4 `[C11 6.5.5]`, so
successive plays use voices 0, 1, 2, 3, 0, 1, ... The `Sound` is copied into the local
variable `v`; because a `Sound` holds a pointer to its buffer (see `AudioStream` above),
the volume, pan and play calls below act on the real voice.

`next` is an `int` that only increases. After 2147483647 plays of one sound it would
overflow, which C leaves undefined `[C11 6.5]` (paragraph 5). At 35 plays per second
that is about two years of nonstop chaingun fire, so kDOOM accepts it.

```c
  SetSoundVolume(v, d < 160.0f ? 1.0f : vol);
```

Set the volume. Closer than 160 units, full volume, as Doom's `S_CLOSE_DIST`
`[DOOM s_sound.c:61]`. Otherwise `vol`. The difference from Doom is the slope: Doom
falls from full at 160 to 0 at 1200 (`(1200 - d) / 1040`), while kDOOM uses
`1 - d / 1200`, which steps from 1.0 to 0.867 at 160 and then falls in a line to 0 at
1200. At distance 400 Doom gives 0.769 and kDOOM 0.667.

```c
  SetSoundPan(v, d < 1.0f ? 0.5f : pan_for(x, y));
```

Set the pan. Closer than one map unit the direction is meaningless (the player's own
sounds come from exactly the player's position, where `atan2f(0, 0)` would give an
arbitrary angle relative to the facing), so the sound is centered, as Doom centers the
player's own sounds `[DOOM s_sound.c:321-324]`. Otherwise `pan_for` computes the side.

```c
  PlaySound(v);
}
```

Start the voice from its beginning and return immediately; miniaudio's thread does the
rest (see `PlayAudioBuffer` above).

### The worked example: four sounds, one listener

Listener at (0, 0) facing east. The table applies `sound_play` step by step, and then
the mixer formula from `MixAudioFrames`:

| Source | d | vol | volume set | pan | left level | right level |
|--------|---|-----|------------|-----|------------|-------------|
| (0, 0) | 0 | 1.0 | 1.0 | 0.5 (d < 1) | 0.6875 | 0.6875 |
| (100, 100) | 141.4 | 0.882 | 1.0 (d < 160) | 0.7828 | 0.9344 | 0.3206 |
| (300, 0) | 300 | 0.75 | 0.75 | 0.5 | 0.5156 | 0.5156 |
| (0, 400) | 400 | 0.667 | 0.667 | 0.9 | 0.657 | 0.0997 |
| (0, -900) | 900 | 0.25 | 0.25 | 0.1 | 0.0374 | 0.2464 |
| (1200, 0) | 1200 | 0.0 | - | - | not played | not played |

## How it fits

- `main.c` loads the WADs, opens the window, then calls `sound_init()`
  (`[kDOOM src/main.c:371]`). Each frame it builds the camera and calls
  `sound_listener(cam.x, cam.y, cam.angle)` (`[kDOOM src/main.c:703]`). On exit it calls
  `sound_close()` before `CloseWindow()` (`[kDOOM src/main.c:732]`).
- Everything that makes noise calls `sound_play` with a name and a position:
  - monsters and missiles in `mobj.c` (for example `sound_play(mo->info->snd[0], mo->x,
    mo->y);` at `[kDOOM src/mobj.c:628]`, where the sound names come from the thing
    table in Chapter 10 and may be `NULL`);
  - the player's weapons and pickups in `player.c` (`[kDOOM src/player.c:432]`,
    `[kDOOM src/player.c:299]`) and the "no way" grunt when using a wall
    (`[kDOOM src/player.c:597]`);
  - doors, lifts, switches and teleports in `spec.c` (`[kDOOM src/spec.c:230]`,
    `[kDOOM src/spec.c:1059]`, `[kDOOM src/spec.c:962]`);
  - the cheat toggle in `main.c` (`[kDOOM src/main.c:575]`).
- `sound.c` uses only `wad.c` and raylib. It knows nothing about maps, objects or the
  renderer, which is why it can be built and tested alone, as you do next.

## Try it

The example in `CHAPTERS/examples/ch25/` is a console program (no window). It uses the
real `src/wad.c` and `src/sound.c` unchanged; `sound.c` needs nothing but `wad.c` and
raylib, so **no stub files are needed**. Here is `main.c`:

```c
#include "raylib.h"
#include "sound.h"
#include "wad.h"
#include <stdio.h>
#include <time.h>

/**
 * @brief Wait for a number of seconds using the C11 wall clock
 *
 * @param seconds time to wait
 */
static void wait_seconds(double seconds) {
  struct timespec a, b;
  timespec_get(&a, TIME_UTC);
  do
    timespec_get(&b, TIME_UTC);
  while ((double)(b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9 <
         seconds);
}

/**
 * @brief Play one shot, report it and wait for it to finish
 *
 * @param what text to print
 * @param x source x (the listener is at 0, 0 facing east)
 * @param y source y
 */
static void shot(const char *what, float x, float y) {
  printf("PISTOL %s at (%.0f, %.0f)\n", what, x, y);
  sound_play("PISTOL", x, y);
  wait_seconds(0.8);
}

/**
 * @brief Load doom1.wad, open audio and play DSPISTOL from three places
 *
 * @param argc argument count
 * @param argv argv[1] is an optional WAD path
 * @return 0 on success, 1 if the WAD cannot be loaded
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "../../../wad/doom1.wad";
  if (!wad_add(path))
    return printf("cannot load %s\n", path), 1;
  int i = wad_find("DSPISTOL");
  printf("DSPISTOL is lump %d, %d bytes\n", i, (int)wad_lump(i)->size);
  sound_init();
  sound_listener(0.0f, 0.0f, 0.0f);
  shot("center", 0.0f, 0.0f);
  shot("left", 0.0f, 400.0f);
  shot("right, far", 0.0f, -900.0f);
  sound_close();
  return 0;
}
```

(Lines 1-28 of the file are the same MIT license header as every kDOOM file.)

Three things to notice:

- The listener stands at (0, 0) facing east, so (0, 400) is to the left and (0, -900)
  is far to the right, exactly the rows of the worked example.
- `sound_play` returns at once, so the program must wait for each shot to be heard.
  `wait_seconds` loops until the C11 wall clock `timespec_get` `[C11 7.27.2.5]` says
  0.8 seconds have passed.
- Why not raylib's `WaitTime`? Because without a window it never returns. `WaitTime`
  `[rcore.c:1715]` computes `destinationTime = GetTime() + seconds` and, since
  `SUPPORT_PARTIALBUSY_WAIT_LOOP` is enabled `[config.h:60]`, finishes with
  `while (GetTime() < destinationTime) { }` `[rcore.c:1751]`. `GetTime` returns
  `glfwGetTime()` `[raylib platforms/rcore_desktop_glfw.c:1050]`, and GLFW returns 0.0
  when it was never initialized (`_GLFW_REQUIRE_INIT_OR_RETURN(0.0);`,
  `external/glfw/src/input.c:1475`). With no `InitWindow`, `GetTime()` is always 0, and
  `0 < 0.8` stays true forever. The first version of this example did exactly that and
  hung until `timeout` killed it.

The Makefile, in the project's style:

```makefile
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the Chapter 25 example: play DSPISTOL with sound.c.
#
# BRIEF:
# Compiles main.c with kDOOM's wad.c and sound.c into one
# console program that loads doom1.wad and plays the pistol
# sound from the center, the left and the far right.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# kDOOM source and raylib locations
KDOOM ?= ../../..
RAYLIB ?= $(KDOOM)/vendor/raylib-5.5_win64_mingw-w64

# Sources and header dependencies
SRC := main.c $(KDOOM)/src/wad.c $(KDOOM)/src/sound.c
HEADERS := $(KDOOM)/src/wad.h $(KDOOM)/src/sound.h

# Default WAD for the run target
IWAD ?= $(KDOOM)/wad/doom1.wad

# Executable, link flags and shell commands per platform
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch25.exe
  INCLUDES := -I$(KDOOM)/src -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch25
  INCLUDES := -I$(KDOOM)/src
  LDFLAGS := -lraylib -lm
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
```

Build and run it from the example folder (in PowerShell, `make` may be called
`mingw32-make`, see Preamble 0):

```sh
cd CHAPTERS/examples/ch25
mingw32-make
timeout 5 ./ch25.exe
```

(`timeout 5` is the Git Bash command that stops the program after 5 seconds if it hangs;
in PowerShell just run `.\ch25.exe`.) Expected output, from the machine this book was
tested on:

```
DSPISTOL is lump 110, 5669 bytes
INFO: AUDIO: Device initialized successfully
INFO:     > Backend:       miniaudio | WASAPI
INFO:     > Format:        32-bit IEEE Floating Point -> 32-bit IEEE Floating Point
INFO:     > Channels:      2 -> 2
INFO:     > Sample rate:   48000 -> 48000
INFO:     > Periods size:  1440
PISTOL center at (0, 0)
PISTOL left at (0, 400)
PISTOL right, far at (0, -900)
INFO: AUDIO: Device closed successfully
```

You hear three pistol shots: one in the middle, one louder in the left ear, and one
quiet in the right ear. The `INFO:` lines are printed by `InitAudioDevice`
`[raudio.c:513-518]` and `CloseAudioDevice` `[raudio.c:538]`; your backend, sample rate
and period size may differ. On a computer with no audio device you will see
`WARNING: AUDIO: ...` instead, no shots, and the program still exits normally, because
`ready` is false and every call is skipped.

## Checkpoint

You can now:

- decode the 8-byte header of a DMX sound lump and find its samples at offset 24;
- explain what a `Wave` is and why kDOOM can point it into the WAD's bytes;
- explain the difference between a sound and a sound alias, and why aliases are
  unloaded before the base;
- compute the volume and pan `sound_play` gives a sound at any position;
- build and run a program that plays a Doom sound with `wad.c` and `sound.c`.

## Exercises

1. The lump `DSSHOTGN` in `doom1.wad` is 10325 bytes long and its rate is 11025. How
   many playable samples does kDOOM give raylib, and how long does the sound last?
2. A PWAD contains a sound lump whose bytes 0-7 are `03 00 22 56 28 00 00 00`. What
   `sampleRate` and `frameCount` does `load_sfx` put in the `Wave`?
3. The listener is at (0, 0) facing north (`la` = pi/2 = 1.5708). A sound plays at
   (500, 0). Compute `d`, the volume set, and the pan. Which ear hears it more?
4. What would happen if `sound_close` counted `k` upwards from 0 to 3 instead?
5. Change `VOICES` to 1 in your copy. What do you hear when the chaingun fires, and why?
6. Why does `find_sfx` not need its own `ready` check, while `sound_close` does?
7. Change the example so the listener faces west (`sound_listener(0, 0, 3.14159f)`).
   Which ear hears the shot at (0, 400) now? Predict, then run it.

## Answers

1. The count is `10325 - 8 = 10317`, minus 32 padding bytes = 10285 samples.
   10285 / 11025 = 0.93 seconds.
2. Bytes `22 56` are 0x5622 = 22050, so `sampleRate` is 22050 (positive as a signed
   16-bit value, so `& 0xFFFF` changes nothing). Bytes `28 00 00 00` are 0x28 = 40;
   40 - 32 = 8, so `frameCount` is 8.
3. `d = hypotf(500, 0) = 500`, `vol = 1 - 500/1200 = 0.5833`, and since 500 >= 160 the
   volume set is 0.5833. `atan2f(0, 500) = 0`; `0 - 1.5708 = -1.5708`;
   `sinf(-1.5708) = -1`; pan = 0.5 - 0.4 = 0.1. The right ear: facing north, east is to
   the right.
4. `k = 0` would call `UnloadSound` on the base first, which frees the shared sample
   buffer `[raudio.c:627]`. The aliases would then still point at freed memory. Their
   own unload does not free `data` again, so it might not crash, but if the mixer thread
   were still playing an alias it would read freed memory: the order matters.
5. Every shot restarts the single voice from its first frame (`frameCursorPos = 0`
   `[raudio.c:652]`), so each shot cuts off the previous one and you hear a stutter of
   short clicks instead of overlapping bangs.
6. `find_sfx` is only called from `sound_play`, and only when `ready` is true (line 124).
   `sound_close` is called unconditionally by `main.c`, so it must check by itself.
7. Facing west, `la = pi`. `atan2f(400, 0) - pi = 1.5708 - 3.1416 = -1.5708`, sine -1,
   pan 0.1: the right ear. North is on your right when you face west.

> **Next:** [Chapter 26 - render.h and the Frame](chapter-26-the-frame.md)

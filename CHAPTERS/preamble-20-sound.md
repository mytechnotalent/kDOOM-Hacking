# Preamble 20 - Sound

> **Before you start:** [Preamble 19 - Images and Textures](preamble-19-images-and-textures.md)
>
> **Goal:** understand digital sound (samples, sample rate, sample size, channels),
> raylib's audio device, waves, sounds and sound aliases, volume and pan, and the
> layout of a Doom sound lump, so that Chapter 25 can turn Doom's sounds into raylib
> sounds.

## Why this matters

Every gunshot, door and monster growl in kDOOM comes from a **lump** (a named block of
data, Preamble 22) inside the WAD file. Those lumps are in the original game's own format, which
raylib does not know. kDOOM reads the few header bytes itself, describes the raw
samples to raylib by filling in a `Wave` struct by hand, and lets raylib convert and
play them. It then sets volume and left/right balance from where the sound happened in
the map.

To follow that code you need to know what the numbers in a sound mean, what each raylib
audio function does with them, and what is in a Doom sound lump. That is this preamble.

## What digital sound is

### Samples

Sound is a quick back-and-forth change of air pressure. A microphone turns it into a
voltage that rises and falls with the pressure. To store it, a computer measures that
voltage many times per second and keeps each measurement as a number, a **sample**. A
loudspeaker does the reverse: it moves according to the numbers, one after another.

### Sample rate

The **sample rate** is how many samples there are per second, measured in hertz (Hz).
CD audio uses 44100 Hz. Doom's sound effects use 11025 Hz: the id source defines
`#define SAMPLERATE 11025 // Hz` `[DOOM i_sound.c:99]`.

Worked example: a sound of 5629 samples at 11025 Hz lasts 5629 / 11025 = 0.51 seconds.

### Sample size

The **sample size** (bit depth) is how many bits each sample has: 8, 16 or 32. More bits
mean finer steps between quiet and loud. Doom's effects are **8-bit unsigned**: each
sample is a byte from 0 to 255, and the middle value 128 means "speaker at rest",
silence. You can see this in the id source: when it pads a sound to a longer length, it
fills the extra bytes with 128 `[DOOM i_sound.c:240]` - `[DOOM i_sound.c:241]`:

```c
    for (i=size ; i<paddedsize+8 ; i++)
        paddedsfx[i] = 128;
```

Values above 128 push the speaker one way, values below pull it the other.

### Channels and frames

A **channel** is one stream of samples for one speaker. Mono sound has 1 channel,
stereo has 2 (left and right). A **frame** is one sample for every channel at one
moment: a mono frame is 1 sample, a stereo frame is 2. raylib counts sound length in
frames.

### Mixing

Several sounds often play at once: a shotgun, a door, an imp. The sound card has one
output, so the program adds the samples of all playing sounds together at each moment.
That is **mixing**. raylib does it for you on a separate thread (a part of the program
that runs at the same time as your game loop), as the comment in `InitAudioDevice`
says `[raudio.c:493]`: "Mixing happens on a separate thread which means we need to
synchronize."

## The audio device

### InitAudioDevice

Declared at `[raylib.h:1627]`:

```c
RLAPI void InitAudioDevice(void);                                     // Initialize audio device and context
```

Implemented at `[raudio.c:459]`. The heart of it `[raudio.c:472]` - `[raudio.c:485]`:

```c
    // Init audio device
    // NOTE: Using the default device. Format is floating point because it simplifies mixing
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = NULL;  // NULL for the default playback AUDIO.System.device
    config.playback.format = AUDIO_DEVICE_FORMAT;
    config.playback.channels = AUDIO_DEVICE_CHANNELS;
    config.capture.pDeviceID = NULL;  // NULL for the default capture AUDIO.System.device
    config.capture.format = ma_format_s16;
    config.capture.channels = 1;
    config.sampleRate = AUDIO_DEVICE_SAMPLE_RATE;
    config.dataCallback = OnSendAudioDataToDevice;
    config.pUserData = NULL;

    result = ma_device_init(&AUDIO.System.context, &config, &AUDIO.System.device);
```

raylib asks miniaudio (Preamble 16) for the computer's default output device with the
settings from `config.h` `[config.h:256]` - `[config.h:258]`:

```c
#define AUDIO_DEVICE_FORMAT    ma_format_f32    // Device output format (miniaudio: float-32bit)
#define AUDIO_DEVICE_CHANNELS              2    // Device output channels: stereo
#define AUDIO_DEVICE_SAMPLE_RATE           0    // Device sample rate (device default)
```

So the device always plays **32-bit float stereo** at **whatever rate the device
prefers** (0 means "device default"). `dataCallback` names the function the audio
thread calls whenever the sound card needs more samples; that function mixes all
playing sounds.

Then the device is started `[raudio.c:505]` and, if everything worked, raylib logs the
result and sets a flag `[raudio.c:514]` - `[raudio.c:521]`:

```c
    TRACELOG(LOG_INFO, "AUDIO: Device initialized successfully");
    TRACELOG(LOG_INFO, "    > Backend:       miniaudio | %s", ma_get_backend_name(AUDIO.System.context.backend));
    ...
    AUDIO.System.isReady = true;
```

If any step fails, the function logs a warning and returns early (for example
`[raudio.c:486]` - `[raudio.c:491]`), and `isReady` stays false. It does **not** stop the
program. A computer with no sound card, or a sound card in use, still runs kDOOM, just
silently.

### IsAudioDeviceReady

Declared at `[raylib.h:1629]`, implemented at `[raudio.c:544]` - `[raudio.c:547]`:

```c
bool IsAudioDeviceReady(void)
{
    return AUDIO.System.isReady;
}
```

kDOOM opens the device and records the answer in `sound_init`
`[kDOOM src/sound.c:103]` - `[kDOOM src/sound.c:107]`:

```c
void sound_init(void) {
  InitAudioDevice();
  ready = IsAudioDeviceReady();
  sfx = calloc((size_t)wad_count(), sizeof(sfx_t));
}
```

Every other function in `sound.c` checks `ready` first, so a failed device simply means
no sound.

### CloseAudioDevice

Declared at `[raylib.h:1628]`, implemented at `[raudio.c:525]` - `[raudio.c:541]`. If the
device is ready it shuts down miniaudio and clears `isReady`; otherwise it only logs a
warning `[raudio.c:540]`. kDOOM calls it only when `ready` is true
`[kDOOM src/sound.c:113]` - `[kDOOM src/sound.c:114]`.

## Waves and sounds

### The Wave struct

A `Wave` describes raw sample data in RAM `[raylib.h:449]` - `[raylib.h:456]`:

```c
// Wave, audio wave data
typedef struct Wave {
    unsigned int frameCount;    // Total number of frames (considering channels)
    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
    void *data;                 // Buffer data pointer
} Wave;
```

Exactly the four ideas from the start of this preamble, plus a pointer to the samples.
A Doom sound is: `frameCount` = number of samples (mono, so frames = samples),
`sampleRate` = 11025, `sampleSize` = 8, `channels` = 1, `data` = the first sample byte.

### LoadWaveFromMemory, and why kDOOM does not use it

raylib can make a `Wave` from a file already in memory `[raylib.h:1635]`:

```c
RLAPI Wave LoadWaveFromMemory(const char *fileType, const unsigned char *fileData, int dataSize); // Load wave from memory buffer, fileType refers to extension: i.e. '.wav'
```

The `fileType` selects a decoder. The implementation is a chain of `if`s, one per
supported format, for example `[raudio.c:791]` - `[raudio.c:796]`:

```c
    if (false) { }
#if defined(SUPPORT_FILEFORMAT_WAV)
    else if ((strcmp(fileType, ".wav") == 0) || (strcmp(fileType, ".WAV") == 0))
    {
        drwav wav = { 0 };
        bool success = drwav_init_memory(&wav, fileData, dataSize, NULL);
```

The formats switched on in `config.h` are WAV, OGG and MP3 `[config.h:246]` -
`[config.h:248]` (plus others such as QOA). A Doom sound lump is none of these: it has
its own small header (below). So kDOOM skips `LoadWaveFromMemory` and **builds the
`Wave` by hand**, pointing `data` straight into the lump bytes. No decoding, no copy.

### LoadSoundFromWave: convert once, at load time

A `Sound` is a playable sound owned by the audio system `[raylib.h:463]` -
`[raylib.h:477]`:

```c
// AudioStream, custom audio stream
typedef struct AudioStream {
    rAudioBuffer *buffer;       // Pointer to internal data used by the audio system
    rAudioProcessor *processor; // Pointer to internal data processor, useful for audio effects

    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
} AudioStream;

// Sound
typedef struct Sound {
    AudioStream stream;         // Audio stream
    unsigned int frameCount;    // Total number of frames (considering channels)
} Sound;
```

`rAudioBuffer` is **opaque**: `raylib.h` only says it exists
(`typedef struct rAudioBuffer rAudioBuffer;` `[raylib.h:460]`), and its fields are
private to `raudio.c`. You can hold a pointer to one, but not look inside.

`LoadSoundFromWave` is declared at `[raylib.h:1638]` and implemented at
`[raudio.c:924]` - `[raudio.c:963]`. Its comment explains the design choice
`[raudio.c:930]` - `[raudio.c:938]`:

```c
        // When using miniaudio we need to do our own mixing
        // To simplify this we need convert the format of each sound to be consistent with
        // the format used to open the playback AUDIO.System.device. We can do this two ways:
        //
        //   1) Convert the whole sound in one go at load time (here)
        //   2) Convert the audio data in chunks at mixing time
        //
        // First option has been selected, format conversion is done on the loading stage
        // The downside is that it uses more memory if the original sound is u8 or s16
```

and the code that follows `[raudio.c:939]` - `[raudio.c:952]`:

```c
        ma_format formatIn = ((wave.sampleSize == 8)? ma_format_u8 : ((wave.sampleSize == 16)? ma_format_s16 : ma_format_f32));
        ma_uint32 frameCountIn = wave.frameCount;

        ma_uint32 frameCount = (ma_uint32)ma_convert_frames(NULL, 0, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, NULL, frameCountIn, formatIn, wave.channels, wave.sampleRate);
        if (frameCount == 0) TRACELOG(LOG_WARNING, "SOUND: Failed to get frame count for format conversion");

        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, frameCount, AUDIO_BUFFER_USAGE_STATIC);
        if (audioBuffer == NULL)
        {
            TRACELOG(LOG_WARNING, "SOUND: Failed to create buffer");
            return sound; // early return to avoid dereferencing the audioBuffer null pointer
        }

        frameCount = (ma_uint32)ma_convert_frames(audioBuffer->data, frameCount, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, wave.data, frameCountIn, formatIn, wave.channels, wave.sampleRate);
```

Step by step:

1. `sampleSize == 8` is taken to mean `ma_format_u8`, **unsigned** 8-bit, exactly
   Doom's format.
2. The first `ma_convert_frames` call (with a `NULL` output) only asks "how many frames
   will this be at the device's rate?"
3. A new buffer of that size is allocated, in the device format (float, stereo, device
   rate).
4. The second call converts: unsigned bytes to floats, mono to stereo (the same value in
   both channels), and 11025 Hz to the device rate.

Worked example with the device rate we measured (48000 Hz): Doom's pistol sound has
5629 samples. 5629 x 48000 / 11025 = 24507.5, so the converted sound has about 24508
frames, each 2 floats of 4 bytes: about 196 KB, from a 5.6 KB lump. That is the
"downside" the comment mentions.

Important: the comment above the function says `// NOTE: Wave data must be unallocated
manually` `[raudio.c:923]`. `LoadSoundFromWave` copies; it never frees `wave.data`. That
is exactly what kDOOM needs, since its `data` points into the WAD file buffer, which
must not be freed. kDOOM never calls `UnloadWave` (`[raylib.h:1642]`, which does
`RL_FREE(wave.data)` `[raudio.c:1013]`); calling it on a pointer into the middle of the
WAD buffer would be a serious bug.

### Playing: PlaySound restarts

`PlaySound` is declared at `[raylib.h:1649]` and simply forwards to the internal buffer
`[raudio.c:1172]` - `[raudio.c:1175]`:

```c
void PlaySound(Sound sound)
{
    PlayAudioBuffer(sound.stream.buffer);
}
```

which does `[raudio.c:645]` - `[raudio.c:655]`:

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

It marks the sound as playing from frame 0. The **mutex** (`ma_mutex_lock` /
`ma_mutex_unlock`) makes sure the mixing thread does not read the buffer while these
fields are half changed.

Note `frameCursorPos = 0`: playing a `Sound` that is already playing **restarts** it.
One `Sound` can only be heard once at a time. If an imp fires twice quickly, the
second `PlaySound` would cut off the first fireball sound.

### LoadSoundAlias: more voices, shared samples

The answer is an **alias**: another `Sound` that has its own play position, volume and
pan, but shares the converted sample data. Declared at `[raylib.h:1639]`:

```c
RLAPI Sound LoadSoundAlias(Sound source);                             // Create a new sound that shares the same sample data as the source sound, does not own the sound data
```

Implemented at `[raudio.c:967]` - `[raudio.c:993]`. The key lines
`[raudio.c:973]` and `[raudio.c:981]` - `[raudio.c:983]`:

```c
        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, 0, AUDIO_BUFFER_USAGE_STATIC);
```

```c
        audioBuffer->sizeInFrames = source.stream.buffer->sizeInFrames;
        audioBuffer->volume = source.stream.buffer->volume;
        audioBuffer->data = source.stream.buffer->data;
```

A new buffer of size 0 is made (so no sample memory is allocated), and its `data`
pointer is set to the source's data. Cheap: a few dozen bytes per alias instead of
another 196 KB.

kDOOM gives every sound 4 **voices**: the original plus 3 aliases
`[kDOOM src/sound.c:37]` - `[kDOOM src/sound.c:38]` and
`[kDOOM src/sound.c:64]` - `[kDOOM src/sound.c:73]`:

```c
// Copies of each sound that may play at the same time.
#define VOICES 4
```

```c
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
```

Look at the `Wave` built with a brace initializer (fields in declaration order,
`[C11 6.7.9]`): `frameCount` = count, `sampleRate` from the lump, `sampleSize` 8,
`channels` 1, `data` 24 bytes into the lump. The offsets 2, 4 and 24 and the "- 32" are
explained in "The Doom sound lump" below. When a sound plays, kDOOM uses the voices in
turn, `s->voice[s->next++ % VOICES]` `[kDOOM src/sound.c:128]`, so up to four copies of
the same sound can overlap.

### Unloading: aliases first

`[raylib.h:1643]` - `[raylib.h:1644]`:

```c
RLAPI void UnloadSound(Sound sound);                                  // Unload sound
RLAPI void UnloadSoundAlias(Sound alias);                             // Unload a sound alias (does not deallocate sample data)
```

`UnloadSound` frees the buffer **and its sample data**: `UnloadAudioBuffer` does
`RL_FREE(buffer->data);` `[raudio.c:627]`. `UnloadSoundAlias` frees only the alias's own
buffer `[raudio.c:1024]` - `[raudio.c:1033]`:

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

So an alias must be unloaded with `UnloadSoundAlias` (never `UnloadSound`, which would
free the shared samples a second time), and the aliases should go before the original.
kDOOM's `sound_close` counts `k` down from 3 to 0, using `UnloadSoundAlias` for
`k` = 3, 2, 1 and `UnloadSound` for `k` = 0 `[kDOOM src/sound.c:109]` -
`[kDOOM src/sound.c:115]`:

```c
void sound_close(void) {
  for (int i = 0; ready && i < wad_count(); ++i)
    for (int k = VOICES - 1; sfx[i].loaded && k >= 0; --k)
      k ? UnloadSoundAlias(sfx[i].voice[k]) : UnloadSound(sfx[i].voice[k]);
  if (ready)
    CloseAudioDevice();
}
```

## Volume and pan

### SetSoundVolume

Declared at `[raylib.h:1654]`:

```c
RLAPI void SetSoundVolume(Sound sound, float volume);                 // Set volume for a sound (1.0 is max level)
```

It stores the number in the buffer under the mutex (`buffer->volume = volume;`
`[raudio.c:693]`). Every new buffer starts at volume 1.0 and pan 0.5
`[raudio.c:594]` - `[raudio.c:596]`. The volume is a multiplier: 0.5 makes every sample
half as large.

### SetSoundPan

Declared at `[raylib.h:1656]`:

```c
RLAPI void SetSoundPan(Sound sound, float pan);                       // Set pan for a sound (0.5 is center)
```

It clamps the value to 0..1 and stores it `[raudio.c:717]` - `[raudio.c:728]`:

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

Which end is left? The mixer answers it `[raudio.c:2590]` - `[raudio.c:2604]`:

```c
    if (channels == 2)  // We consider panning
    {
        const float left = buffer->pan;
        const float right = 1.0f - left;

        // Fast sine approximation in [0..1] for pan law: y = 0.5f*x*(3 - x*x);
        const float levels[2] = { localVolume*0.5f*left*(3.0f - left*left), localVolume*0.5f*right*(3.0f - right*right) };

        float *frameOut = framesOut;
        const float *frameIn = framesIn;

        for (ma_uint32 frame = 0; frame < frameCount; frame++)
        {
            frameOut[0] += (frameIn[0]*levels[0]);
            frameOut[1] += (frameIn[1]*levels[1]);
```

`left = pan`: **pan 1.0 is fully left, 0.0 fully right, 0.5 centre.** Channel 0 is the
left speaker. Note the `+=`: this is the mixing, each playing sound adding its samples
into the output.

Worked examples with volume 1.0, using `level = 0.5 * x * (3 - x * x)`:

| pan | left x | left level | right x | right level |
|-----|--------|------------|---------|-------------|
| 1.0 | 1.0 | 0.5 x 1 x 2 = 1.0 | 0.0 | 0.0 |
| 0.9 | 0.9 | 0.5 x 0.9 x 2.19 = 0.9855 | 0.1 | 0.5 x 0.1 x 2.99 = 0.1495 |
| 0.5 | 0.5 | 0.5 x 0.5 x 2.75 = 0.6875 | 0.5 | 0.6875 |
| 0.0 | 0.0 | 0.0 | 1.0 | 1.0 |

At the centre each side gets 0.6875 rather than 0.5. This "pan law" keeps a sound
roughly as loud when it moves across as when it sits at one side.

### How kDOOM uses volume and pan

kDOOM plays every effect at a map position and sets volume and pan from the listener
(the player) `[kDOOM src/sound.c:123]` - `[kDOOM src/sound.c:132]`:

```c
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

The idea (Chapter 25 goes line by line):

- `d` is the distance (`hypotf`, Preamble 21). The volume falls linearly from 1 at the
  listener to 0 at `CLIP_DIST` = 1200 map units `[kDOOM src/sound.c:39]` -
  `[kDOOM src/sound.c:40]`, and is full within 160 units. These two numbers are Doom's:
  `#define S_CLIPPING_DIST (1200*0x10000)` `[DOOM s_sound.c:55]` and
  `#define S_CLOSE_DIST (160*0x10000)` `[DOOM s_sound.c:61]` (the `*0x10000` is Doom's
  fixed-point format, Preamble 21). Doom also scales volume linearly between them
  `[DOOM s_sound.c:812]` - `[DOOM s_sound.c:814]`.
- Example: a door 600 units away plays at 1 - 600/1200 = 0.5. An imp 1500 units away is
  not played at all.
- The pan comes from the angle between where the player looks and where the sound is
  `[kDOOM src/sound.c:99]` - `[kDOOM src/sound.c:101]`:

```c
static float pan_for(float x, float y) {
  return 0.5f + 0.4f * sinf(atan2f(y - ly, x - lx) - la);
}
```

  A sound straight to the player's left gives sin(90 degrees) = 1, so pan 0.9: mostly
  left (0.9855 vs 0.1495 in the table above). Straight ahead gives sin(0) = 0, pan 0.5.
  Doom does the same with a sine: `*sep = 128 - (FixedMul(S_STEREO_SWING,finesine[angle])>>FRACBITS);`
  `[DOOM s_sound.c:793]`.

## The Doom sound lump

### What the id source tells us

In the WAD, a sound effect named `PISTOL` is stored in a lump called `DSPISTOL`: the id
code builds the name with `sprintf(name, "ds%s", sfxname);` `[DOOM i_sound.c:201]`
(lump names are compared without regard to case: `W_CheckNumForName` converts the
name to upper case first, `strupr (name8.s);` `[DOOM w_wad.c:370]`). It then loads the whole lump, copies
it into a padded buffer, and returns a pointer **8 bytes** past the start
`[DOOM i_sound.c:250]`:

```c
    return (void *) (paddedsfx + 8);
```

and it plays every sound at the fixed 11025 Hz rate (`SAMPLERATE`,
`[DOOM i_sound.c:99]`). So the id source shows that a sound lump has an 8-byte header
followed by unsigned 8-bit samples at 11025 Hz. It does not name the header's fields.
The DOS game played its sounds through a library called DMX, which id had licensed and
could not release: the source's ChangeLog says "Because of the legal issues involved
with the DMX sound library id licensed for DOS DOOM, Linuxdoom is the only code base
that has sound support at all" `[DOOM ChangeLog:368]` - `[DOOM ChangeLog:370]`. That is
why these lumps are often called "DMX sounds", and why kDOOM's comments call them "DMX
lumps" `[kDOOM src/sound.c:59]`. To learn the header we read the bytes themselves.

### Decoding a real lump byte by byte

Here are the first 32 bytes of `DSPISTOL` from `doom1.wad`, read from the file for this
book (the lump is 5669 bytes long):

```
03 00 11 2b 1d 16 00 00 7e 7e 7e 7e 7e 7e 7e 7e
7e 7e 7e 7e 7e 7e 7e 7e 7e 7d 7d 7c 5a 25 12 00
```

All numbers in a WAD are **little-endian** (Preamble 2): the low byte comes first.

| Bytes | Hex | Value | Meaning |
|-------|-----|-------|---------|
| 0-1 | `03 00` | 0x0003 = 3 | Format number: 3 means digitized samples |
| 2-3 | `11 2b` | 0x2b11 = 11025 | Sample rate in Hz, the same as `SAMPLERATE` |
| 4-7 | `1d 16 00 00` | 0x0000161d = 5661 | Number of sample bytes that follow the header |
| 8-23 | `7e` x 16 | | 16 padding bytes, all equal to the first real sample |
| 24- | `7e 7d 7d 7c 5a 25 12 00 ...` | | The samples |

Checks that this reading is right:

- 8 + 5661 = 5669, exactly the lump size. So bytes 4-7 count everything after the
  8-byte header, the same 8 bytes the id code skips.
- Rate 11025 matches the id source's fixed rate.
- The last 16 bytes of the lump are also all the same value (`7e`), the last real
  sample repeated. We found the same pattern in other lumps: `DSSHOTGN` (rate 11025,
  count 9445, 16 x `65` at the start, 16 x `7e` at the end) and `DSITEMUP` (rate 11025,
  count 2263, 16 x `7c` at the start, 16 x `77` at the end).

So the playable samples are the count minus 16 at the start and 16 at the end:
5661 - 32 = **5629** samples, starting at byte **24**. At 11025 Hz that is 0.51 seconds.

### Matching kDOOM's code

Now every number in `load_sfx` makes sense:

```c
  int count = wad_i32(l->data + 4) - 32;
```

read bytes 4-7 as a little-endian 32-bit integer (5661), drop the 32 padding bytes
(5629). And:

```c
  Wave w = {(unsigned)(count > 0 ? count : 0),
            (unsigned)(wad_i16(l->data + 2) & 0xFFFF), 8, 1,
            (void *)(l->data + 24)};
```

- `frameCount` = 5629 (and 0 if a broken lump gives a negative count);
- `sampleRate` = bytes 2-3. `wad_i16` returns a *signed* 16-bit value; `& 0xFFFF` keeps
  the low 16 bits so that a rate above 32767 would still come out positive. For 11025
  it changes nothing.
- `sampleSize` = 8 and `channels` = 1: unsigned 8-bit mono, as the id source shows;
- `data` = byte 24, the first real sample.

`find_sfx` also checks the format before loading `[kDOOM src/sound.c:85]`:

```c
  if (i < 0 || wad_lump(i)->size < 32 || wad_i16(wad_lump(i)->data) != 3)
    return NULL;
```

no lump, a lump too small to hold the header and padding, or a format other than 3:
no sound.

## Try it

This program reads `DSPISTOL` from `doom1.wad`, prints its header, builds a `Wave` by
hand exactly like kDOOM, and plays it twice: first fully left, then, one second later,
through an alias, fully right at half volume.

1. Create `sound.c` in your experiment folder:

   ```c
   #include "raylib.h"
   #include <stdint.h>
   #include <stdio.h>
   #include <stdlib.h>
   #include <string.h>

   static int32_t i32(const uint8_t *p) {
     return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                      ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
   }

   static int u16(const uint8_t *p) { return p[0] | (p[1] << 8); }

   static uint8_t *read_all(const char *path) {
     FILE *f = fopen(path, "rb");
     if (!f)
       return NULL;
     fseek(f, 0, SEEK_END);
     long size = ftell(f);
     fseek(f, 0, SEEK_SET);
     uint8_t *buf = malloc((size_t)size);
     if (buf && fread(buf, 1, (size_t)size, f) != (size_t)size)
       buf = (free(buf), NULL);
     fclose(f);
     return buf;
   }

   static const uint8_t *find_lump(const uint8_t *wad, const char *name,
                                   int32_t *size) {
     int32_t count = i32(wad + 4), dir = i32(wad + 8);
     for (int32_t i = 0; i < count; ++i) {
       const uint8_t *e = wad + dir + i * 16;
       if (strncmp((const char *)e + 8, name, 8) == 0) {
         *size = i32(e + 4);
         return wad + i32(e);
       }
     }
     return NULL;
   }

   int main(int argc, char **argv) {
     uint8_t *wad = read_all(argc > 1 ? argv[1] : "doom1.wad");
     int32_t size = 0;
     const uint8_t *l = wad ? find_lump(wad, "DSPISTOL", &size) : NULL;
     if (!l) {
       fprintf(stderr, "cannot find DSPISTOL\n");
       return 1;
     }
     printf("lump size %d, format %d, rate %d, count %d\n", size, u16(l),
            u16(l + 2), i32(l + 4));
     Wave w = {(unsigned)(i32(l + 4) - 32), (unsigned)u16(l + 2), 8, 1,
               (void *)(l + 24)};
     InitWindow(320, 200, "Preamble 20: sound");
     InitAudioDevice();
     printf("audio ready: %s\n", IsAudioDeviceReady() ? "yes" : "no");
     Sound s = LoadSoundFromWave(w);
     Sound alias = LoadSoundAlias(s);
     printf("sound frames %u at %u Hz, %u channels\n", s.frameCount,
            s.stream.sampleRate, s.stream.channels);
     SetSoundPan(s, 1.0f);
     PlaySound(s);
     bool second = false;
     while (!WindowShouldClose() && GetTime() < 2.5) {
       if (!second && GetTime() > 1.0) {
         SetSoundPan(alias, 0.0f);
         SetSoundVolume(alias, 0.5f);
         PlaySound(alias);
         second = true;
       }
       BeginDrawing();
       ClearBackground(BLACK);
       EndDrawing();
     }
     UnloadSoundAlias(alias);
     UnloadSound(s);
     CloseAudioDevice();
     CloseWindow();
     free(wad);
     return 0;
   }
   ```

   The WAD reading (`read_all`, `find_lump`) is a tiny version of what kDOOM's
   `wad.c` does; Preamble 22 explains the header and directory it walks. The small
   window is there only so that the loop and `GetTime` have a running raylib core.

2. Compile:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra sound.c -o sound.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

3. Run it with the path of the shareware WAD (in Git Bash, prefix `timeout 5`):

   ```sh
   ./sound.exe C:/Users/you/Desktop/kDOOM/wad/doom1.wad
   ```

4. What you should hear: the pistol in the left speaker, then about a second later a
   quieter pistol in the right speaker. The window closes after 2.5 seconds.

   What the program printed for us (raylib's log lines trimmed):

   ```
   lump size 5669, format 3, rate 11025, count 5661
   INFO: AUDIO: Device initialized successfully
   INFO:     > Backend:       miniaudio | WASAPI
   INFO:     > Format:        32-bit IEEE Floating Point -> 32-bit IEEE Floating Point
   INFO:     > Channels:      2 -> 2
   INFO:     > Sample rate:   48000 -> 48000
   audio ready: yes
   sound frames 24508 at 48000 Hz, 2 channels
   INFO: AUDIO: Device closed successfully
   ```

   The header line matches the byte table above. The `Sound` has 24508 frames at
   48000 Hz in 2 channels: the 5629 mono 11025 Hz samples converted to the device
   format, as computed earlier. Your sample rate may be 44100 instead of 48000,
   depending on your sound card's default; then the frame count is about
   5629 x 44100 / 11025 = 22516.

5. Experiments:
   - In the loop, replace `alias` with `s` and change `GetTime() > 1.0` to
     `GetTime() > 0.1`. The second `PlaySound` on the same `Sound` restarts it while the
     first shot (0.51 s long) is still playing, so the first shot is cut off after 0.1 s
     and starts again from the beginning on the right. With the alias, two copies
     would overlap instead.
   - Change the lump name to `DSSHOTGN` or `DSITEMUP`.
   - Set `w.sampleRate` to 22050. The sound plays twice as fast and an octave higher,
     because raylib believes each sample lasts half as long.

## Checkpoint

You can now:

- explain samples, sample rate, sample size, channels and frames;
- say what format raylib's audio device uses and why it converts sounds at load time;
- describe a `Wave` and build one by hand over existing bytes;
- explain why `LoadWaveFromMemory` cannot read a Doom sound lump;
- use sound aliases for overlapping copies and unload them correctly;
- compute raylib's left and right levels for a pan value;
- decode the header of a Doom sound lump and explain kDOOM's offsets 2, 4 and 24 and
  the "- 32".

## Exercises

1. `DSITEMUP` in `doom1.wad` starts with `03 00 11 2b d7 08 00 00` and is 2271 bytes
   long. Decode the header, and compute the number of playable samples and the
   duration.
2. Why must kDOOM never call `UnloadWave` on the `Wave` it builds in `load_sfx`?
3. An imp fires three fireballs in quick succession, all within 0.3 seconds, and the
   sound lasts 0.5 seconds. How many overlapping copies can kDOOM play? What happens on
   a fourth and fifth shot?
4. With volume 1.0 and pan 0.25, compute the left and right levels used by the mixer.
5. A barrel explodes 900 units from the player. What volume does `sound_play` set?
   And at 100 units?
6. What does `SetSoundPan(v, 1.7f)` do?
7. What happens if the audio device fails to open? Which line in kDOOM handles it?

## Answers

1. Format 3; rate 0x2b11 = 11025 Hz; count 0x000008d7 = 2263, and 8 + 2263 = 2271 (the
   lump size). Playable samples: 2263 - 32 = 2231. Duration 2231 / 11025 = 0.20
   seconds.
2. `UnloadWave` frees `wave.data` with `RL_FREE` `[raudio.c:1013]`. kDOOM's `data`
   points 24 bytes into a lump, which is inside the whole-WAD buffer allocated by
   `wad.c`. Freeing a pointer that did not come from `malloc` (and in the middle of a
   block) is undefined behaviour `[C11 7.22.3.3]`, and the WAD buffer must stay valid
   for the whole game anyway.
3. Four voices (`VOICES` is 4), so all three shots play overlapped. A fourth shot uses
   the fourth voice. A fifth wraps around (`s->next++ % VOICES`) to voice 0 and restarts
   it, because `PlayAudioBuffer` sets `frameCursorPos = 0` `[raudio.c:652]`, cutting
   off the oldest copy.
4. left = 0.25: 0.5 x 0.25 x (3 - 0.0625) = 0.3672; right = 0.75: 0.5 x 0.75 x
   (3 - 0.5625) = 0.9141. Mostly right, as expected for pan below 0.5.
5. 900 units: `vol` = 1 - 900/1200 = 0.25, and since 900 is not below 160, volume 0.25.
   100 units: below 160, so volume 1.0.
6. It is clamped to 1.0 `[raudio.c:720]`: fully left.
7. `InitAudioDevice` logs a warning and returns without setting `isReady`
   (`[raudio.c:486]` - `[raudio.c:491]` and similar), so `IsAudioDeviceReady()` returns
   false. kDOOM stores that in `ready` `[kDOOM src/sound.c:105]`; `sound_play` then
   finds no sound (`ready && name ? find_sfx(name) : NULL`) and returns, and
   `sound_close` skips unloading and `CloseAudioDevice`. The game runs silently.

> **Next:** [Preamble 21 - Maths for a 3D Game](preamble-21-maths-for-a-3d-game.md)

# TERRA

All-in-one reggaeton VST3 instrument for FL Studio. **1024 distinct sounds**
across BASS, PAD, SYNTH, BELL, LEAD, ARP, TEXTURE, PIANO, CHORDS, STRINGS,
TRUMPET and GUITAR.

v2: each category has 4 sub-engines (48 engines total — e.g. strings:
ensemble / solo / pizzicato / tremolo; trumpet: bright / muted /
flugelhorn-style / section; guitar: nylon / steel / muted / electric-style;
piano: grand-style / electric / toy / dark; bell: FM / glass / metal /
music box), and every sound has its own deterministic configuration across
oscillator waveforms and pulse width, FM ratio/index/decay, additive
harmonic partials, detune stack, sub and noise colour, filter type
(LP/BP/HP/blend), envelope, vibrato/tremolo, glide, chorus/delay/reverb
character and stereo width. Sounds are synthesized, not sampled recordings
of real instruments.

Macros CALOR / BRILLO / MOVIMIENTO / ESPACIO + MASTER, chorus, ping-pong
delay, reverb and saturation. Tropical Night interface, resizable window.

Build: CMake + JUCE 8. Windows build via GitHub Actions produces
TERRA-Windows-VST3.zip containing a ready TERRA.vst3 folder; copy it to
C:\Program Files\Common Files\VST3 and add TERRA on a channel in FL Studio.

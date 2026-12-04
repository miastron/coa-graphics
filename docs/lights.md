# Local lights

**Local lights.** The captured diffuse includes the M2 light's animated intensity (see
[World lights](engine-lights-shadows.md)), so a light brighter than 1 carries it in its colour. In linear light, a
colour whose brightest channel is above 1 decodes only its chromaticity, `(c/peak)^2.2 · peak`, since the modern client
scales light colours linearly. This is a choice; the kit lacks its CPU packing. `DecodeLightColours=0` skips the decode
for every colour. The logged torch colour, about (1, 0.27, 0.03) after the decode, is what an authored (1, 0.55, 0.20)
becomes under it. Every point light scatters with one Henyey–Greenstein phase, normalised to 1 toward the light, with g
= `LocalLightPhase`. The modern fog-light kernel 6227851 reads one g for all local lights. The lights scatter with a
gain of the region's intensity (`AzerothLocalLights`, `OutlandLocalLights`, `NorthrendLocalLights`) over its density
(`AzerothDensity`, `OutlandDensity`, `NorthrendDensity`, at least 0.05), here and in the fitted stock fog of see-through
models, so a region thinned to 0.15 keeps the glow of its lamps. Outland and Northrend start at 8: their converted
layers are far thinner than the old world's (Borean Tundra at night 0.00013/yd of ground fog against Tirisfal's 0.0045
in a tester's log), and upstream's testers settled on eight times the old world's intensity there (3 before; not seen in
game here). The region's intensity also scales each lamp's cutoff radius, as for a lamp that much brighter, so the glow
reaches further with the slider (a tester found Outland's lamps at 24 barely stronger than at 8 before); Azeroth at 1
keeps its radius. The region values range to 128 in the INI, and the settings window's sliders are logarithmic up to 96.

The eight uploaded lights are chosen by a stabiliser rather than re-ranked from scratch each frame:

- **Candidates.** Each capture ranks the lights whose sphere meets the view frustum, at any distance, by their
  irradiance at the camera, into a pool of up to 24 candidates. Equal irradiance ranks the nearer light first. The view
  test comes before the ranking, so a light whose sphere lies wholly outside the view takes no slot. Spell lights have a
  pool and seats of their own (Spell seats, below), so a lamp never competes with a spell. A light behind or beside the
  camera still competes while its sphere reaches into the view, which a sphere of up to 200 yd does from far away. A
  candidate is the nearest light already known with the same node address within 2 yd plus 40 yd for each second since
  the last capture that was not held (see Gaps and frames), so a colour or attenuation that animates between captures
  stays one light, and so does a light that moves at up to 40 yd/s at any frame rate, also across held captures that
  span up to 1 s, while an address the client reuses 10 yd away within one frame at 60 fps is a new light. Before the
  stabiliser, lamp candidates within 2.5 yd of each other whose attenuation coefficients agree within 10 % and whose
  chromaticity agrees within 0.15 merge into one light at their brightness-weighted position with their summed colour
  and the lowest node address, unless the group spans more than 5 yd (LuxVelum 0b91911: each torch at Light's Hope
  Chapel carries two such lights 0.01 to 1.82 yd apart and took two slots). Spell lights never merge. LuxVelum's 48
  light capture pool, which also merges a pair at the edge of the 24, is not taken.
- **Taking a slot.** A free slot goes first to a challenger that evicted its holder, otherwise to the visible candidate
  with the highest smoothed priority (0.3 s). An occupied slot changes hands only when a candidate's smoothed priority
  exceeds 1.5 times the weakest slot's, for three captures in a row.
- **Fades.** A light that takes a slot fades in over 1 s along a smoothstep curve, so neither end of the fade jumps. It
  shines at once in the first capture after a reset (map change, start, a gap of more than 1 s), and when it enters the
  candidates with its centre outside the view. Its sphere then reaches in from the edge, as when the camera turns back
  toward it. A light that leaves the client's table, is evicted, dims to nothing or is crowded out of the candidate pool
  fades out over 1 s along the same curve instead of vanishing.
- **Swaps.** The evicted light fades out before its challenger takes the slot and fades in. Swaps run side by side while
  every fading-out slot has a challenger waiting, so a light that left holds back further swaps until its slot is free.
  An eviction that no challenger waits for any more, because the challenger left or took a slot freed elsewhere first,
  passes to the strongest other visible candidate whose smoothed priority exceeds 1.5 times the evicted light's, such as
  the challenger back after missing a capture; with no such candidate for three captures in a row it is called off, and
  the evicted light ramps back up instead of fading out and in again. A slotted light that is not evicted keeps its slot
  through two missed captures in a row even at nothing, so a light that has just taken a slot and drops out of one
  capture does not hand it back to the light it replaced. A
  light that has faded keeps its smoothed priority while it is still captured inside the view, and fades back in if it
  wins a slot again. The slot it lost goes to its challenger, so the challenger is not undercut by its momentary rank.
- **Forgetting.** A slotted light whose last captured sphere lies more than 5 yd outside the view is forgotten at once,
  freeing its slot in the same step, and re-enters later as a new light. One that only jitters across the view's edge,
  or moves out of the view while its last captured position still meets it, dims over 1 s and ramps back if it returns
  within that time. So a sphere on the edge does not hand its slot back and forth.
- **Gaps and frames.** A capture that walked nothing (damaged table, table changed, read fault) keeps the previous set
  for up to eight captures; they do not advance the clock of the identity radius and the priority smoothing, which
  counts the time since the last capture that was not held (at most 1 s), while the fades keep the frame time. The
  stabiliser steps once per captured world frame. When the frame inputs are read a second time in
  the same frame (the early composite and the whole-frame pass can both read them), the stabilised set is replayed. So
  hysteresis and holds count frames.
- **Range.** There is no camera-distance bound: a light stays while its sphere meets the view and the client keeps it in
  its table, which the client's own doodad loading bounds. The march evaluates a far light's scattering only on the
  steps where the ray crosses its sphere. `LightStay` keeps the client from disabling a light whose model is not drawn
  (see [World lights](engine-lights-shadows.md)). Otherwise that would also end its fog glow the moment the source
  leaves the frame.
- **Spell seats.** Spell lights run through a second set of the same seats (`LightSeatSet`): `SpellLightSlots` seats
  instead of eight, ranked by their light at the character instead of the camera, a 0.05 s fade-in and 0.15 s
  fade-out, 2 yd plus 150 yd/s of identity radius, and one capture instead of three to win a swap; the 1.5 margin,
  the 0.3 s smoothing, the brief misses and the view exit are the lamps'. A spell 1.5 times stronger than the weakest
  seated one takes its seat on the next capture while the replaced light fades out beside it, so up to eight spell
  lights are uploaded during fades and `SpellLightSlots` of them shine; a held capture holds only the lamps.

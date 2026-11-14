# Log

When the fog shaders are created the log says how long it took, for example `fog shaders: 42 pixel shaders created in
18.2 ms` (native Direct3D 9 on the Radeon 780M; the figure under DXVK, which translates each shader at that call, has
not been measured).

At `LogLevel=1` the log holds a frame summary on the first frame, whenever the viewport or far clip changes, and every
60 s (`LogLevel=2` adds one every 600 frames). Its first line ends with the median GPU time of the fog passes since the
previous summary, for example
`frame 3600: viewport 0,0 1920x1080 ... maxdist 5000, fog gpu 2.31 ms (median of 3542 frames, 0 skipped)`.
The time covers the fog passes alone, god rays included, without the client's own rendering or any CPU work. Compare it
with the frame time to see the fog's share of a GPU-bound frame. `skipped` counts frames whose timing was lost, and
`fog gpu no samples` means none finished in the interval. Without timestamp queries the log says so once and the
summaries omit the time. At `LogLevel=0` no queries are issued. With Classic data the summary adds the resolved glow,
three points of the grading curve and each noisy layer.

Every 60 s the water adds a line such as
`water gpu 1.24 ms (median of 3500 frames, 0 skipped), classes lake+ocean, waves 256 (7 tiles)`: its GPU time without
the client's own water draws. `water:` lines name each liquid type the first time it is classified. Idle states (no
water in view, water hidden behind the scene, camera under water) are logged once, and repeated only at `LogLevel=2`.
Each settled change from the settings window, an INI reload or Revert is logged as one line, for example
`settings: WaterFoam 1 -> 1.5, WaterWind 2 -> 4`. The water line goes on with the ripples
(`ripples 512 at 0.125 yd, 30 Hz, up to 3 contacts, 0 steps dropped`, or `ripples idle`/`off`).
`water: the client's splash and wake sprites are hidden` or `shown again` reports the hold.

Every 60 s a `frame copies over N frames, per frame:` line gives the colour copies per frame at each site
(water begin, surface lights, god-ray source, fog composite, late god rays, grading, image; full-screen but for the
surface lights, which copy their rectangle), then the depth refreshes
per frame at water begin, water end and fog. Each refresh is followed in brackets by how many of them came with no depth
write by the client since the previous refresh (a draw with depth writes on or a depth clear counts, whatever the depth
test; the DLL's own passes do not) and how many issued a multisampled depth copy. A multisampled device issues no copy
for a refresh that follows no client depth write, since the INTZ copy still holds the depth (harness check; the flag is
set again by any Reset or depth release). Single-sampled devices count the refreshes too, though they copy nothing.

The depth probe logs raw depth, distance and fog opacity at 25 points on frame 60, then every 60 s up to five times
(every 30 s without limit at `LogLevel=2`). Its rows are read back on a later frame. The first reason a fog draw is
skipped is logged as `fog skipped: <reason>`, and a camera under water is logged once as `fog idle`. With
`LightShafts=1`, `terrain shadows: 4096 of 4096 chunks around the camera loaded on map 0` is logged when terrain appears
around the camera, and the same line with 0 chunks when the last of it unloads.

Each device creation and `Reset` logs the adapter, the sample count requested and used, the depth format bound, and the
depth copy method with its self-test result, or why multisampling is off. Guarded client bytes that differ are logged
with the feature they switch off.

The DLL writes `CoAGraphics.log` next to itself, and holds it open for writing, so a second client started from the same
folder cannot truncate it. A client that finds it held writes the first free one of `CoAGraphics-2.log` to
`CoAGraphics-8.log` instead, and its first line names that file and the client's process id. A slot held by a running
client is left as it is; a free one is reused and overwritten, so the clients of one folder share at most eight log
files. A ninth client running beside eight others writes no log. Other programs can still read the log while the client
runs.

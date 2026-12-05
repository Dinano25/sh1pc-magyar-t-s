# Volumetric fog

**Not in release builds yet.** The setting is held back while it is being
finished; this page describes it for dev builds made with `-DSH_VOLFOG=ON`.

An optional layer of real 3D fog near the camera, on top of the game's own
fog. It drifts with a light wind and lies thickest as a knee-high mist over
the floor, broken into wisps and banks. Harry and every monster and character
push it aside as they move: a moving body clears a path the width of its own
collision cylinder and throws the mist to its sides, where it curls back in
behind it and closes again over a few seconds. Standing still clears nothing,
so the mist settles back round their feet.

By day the mist takes the map's fog colour, shaded where more mist lies above
it and brighter where it is open to the sky, so the banks stand out against
the background fog. In dark places, indoors and out at night, where the
game's own fog is black, the ground mist gets a dim cool light of its own so
it can be seen without a lamp; the thin haze above it does not, so the far
edges of the view stay dark. The flashlight's beam lights the mist it crosses,
with either flashlight style: brightest looking along the beam toward the
lamp, still visible from behind, and anything standing in the beam casts a
dark shaft through it. A lit match warms the mist around Harry with a soft,
flickering glow.

## Turning it on

| Where | How |
|---|---|
| Presets | on in **High Quality**, **Ultra Quality**, **RT High** and **RT Ultra** |
| Quick menu | **Graphics 2** page (Advanced): **Volumetric Fog**, **Volumetric Fog Density** |
| `config.cfg` | `vol_fog = 1`, `vol_fog_density = 1.0` |

| Key | Default | Meaning |
|---|---|---|
| `vol_fog` | 0 | 1 = the fog layer is drawn |
| `vol_fog_density` | 1.0 | how thick it is, 0.1 to 3 |

It needs the native OpenGL renderer (`renderer = gl`). On the other renderers,
on phones and in browsers the setting does nothing and the quick menu leaves the
rows out. The full effect described here needs PGXP (`use_pgxp = 1`, on in
those presets); without it a simpler, thinner version is drawn (see below).

## How it works

**The simulation.** The fog is a grid around Harry, 32 m across and 8 m high in
quarter-metre cells, anchored to the world: walking moves which part of the
world the grid covers, not the fog in it. The mist lies on the floor under it,
read from the game's own ground data a metre at a time, so it follows stairs,
slopes and kerbs; the tops of cars and other obstacles are left out of that
floor. Each frame the GPU moves the fog one step: it drifts with the wind,
settles back toward the mist's resting shape, and is cleared, pushed and
stirred wherever a body moves through it. The game hands over each character's
feet, speed and collision radius every frame (`pc_port/src/pc_volfog.c`).

**Drawing it (with PGXP).** Once the 3D world is drawn and before the HUD,
one pass goes over the picture (`PsyX_volfog_post.inc`). For each pixel the
depth buffer gives the point the camera sees, and the ray to it is marched
through the grid in 64 steps, at half resolution. Each step takes the grid's
density times a finer detail noise that moves with the grid's flow (so a push
shows as the wisps moving, not only thinning), lights it, and adds it up:
what lies behind the fog dims, and the fog adds its own light. The lamp's
part uses its cone, its reach, the flashlight's shadow map and a two-lobed
phase function, as real fog scatters light mostly forward. The result is
brought up to full size with a filter that keeps the fog of a near body from
bleeding onto what is behind it. Rays that reach the sky run on through the
grid, so a beam shows against empty air too. It runs before the frame
generator takes the world layer, so with frame generation on it moves with
the world.

**Without PGXP** the depth buffer does not hold real distances, so every 3D
surface fogs itself instead (14 samples): thinner, and the empty air in front
of the sky is not fogged.

Cost measured in the school on an RTX 5060 at 1280x720: about 1.2 ms a frame.
The fog's shaders are built at start-up when the setting is on.

## Limits

- Where the game has no ground loaded yet (far parts of the map, the inside of
  a building seen from the street), the mist's floor is the height Harry
  stands at until the ground loads.
- What clears the mist is each body's collision cylinder, not its limbs:
  legs and arms move it as one column.
- The grid's cells are a quarter metre, so a cleared path is never narrower
  than about 20 cm.
- The match's glow passes through whatever stands near it: it casts no shafts.
- Transparent effects (snow, blood, sparks) are drawn without depth and are
  not fogged by the pass.

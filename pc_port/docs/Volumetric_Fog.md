# Volumetric fog

**Not in release builds yet.** The setting is held back while it is being
finished; this page describes it for dev builds made with `-DSH_VOLFOG=ON`.

An optional layer of real 3D fog around the camera, on top of the game's own
fog: an even, heavy haze that fills the air, a little thicker toward the
floor, like a room nobody has opened in decades mixed with the town's fog. It
has no shapes of its own, no clouds or billows, only a faint grain that drifts
with a light wind.

Harry and every monster and character push it aside as they move. A moving
body empties the fog it passes through, the width of its own collision
cylinder, and shoves it to its sides, where it bunches up for a moment and is
carried off. The path stays open behind it and fills in again over a few
seconds. Standing still clears nothing.

By day the haze takes the map's fog colour. In dark places, where the game's
own fog is black, it gets a dim, cool grey light of its own, the same
everywhere, so a dark room reads as one full of dust. The flashlight's beam
lights the fog it crosses, with either flashlight style, and anything standing
in the beam casts a dark shaft through it. What the beam lights throws some of
that light back into the room, so the fog behind Harry and outside the beam
glows softly too, more the nearer it is to where the beam lands. A lit match warms the fog around
Harry with a soft, flickering glow.

## Turning it on

| Where | How |
|---|---|
| Presets | on in **High Quality**, **Ultra Quality**, **RT High** and **RT Ultra** (streets by day only) |
| Quick menu | **Graphics 2** page (Advanced): **Volumetric Fog**, **Volumetric Fog Density**; with the fog on, also **Volumetric Fog Indoors** and **Volumetric Fog at Night** |
| `config.cfg` | `vol_fog = 1`, `vol_fog_density = 1.0`, `vol_fog_indoor = 0`, `vol_fog_night = 0` |

| Key | Default | Meaning |
|---|---|---|
| `vol_fog` | 0 | 1 = the fog is drawn on the streets by day |
| `vol_fog_density` | 1.0 | how thick it is, 0.1 to 3 |
| `vol_fog_indoor` | 0 | 1 = indoors too |
| `vol_fog_night` | 0 | 1 = on the streets where the map fogs to black too (the night town, the late game) |

Indoors means the map is an interior. A house entered from a street map (the
Levin house) counts as the street. No preset turns on the indoor or night
settings.

It needs the native OpenGL renderer (`renderer = gl`). On the other renderers,
on phones and in browsers the setting does nothing and the quick menu leaves the
rows out. The full effect described here needs PGXP (`use_pgxp = 1`, on in
those presets); without it a simpler version is drawn (see below).

## In place of the game's fog

With the game's fog lowered below 1.0 and **World Visibility** at **Full**
(the whole town drawn), on the streets by day the volumetric fog takes over
from the game's own: the game's fog is switched off and the haze runs on past
the grid, evenly, as far as the eye goes, with the sky fully fogged. How far
you can see is then set by **Volumetric Fog Density**: at 1.0 about a third of
the light is gone over 4 m and almost all of it by 25 m. Lower it to see
further down the street. This needs PGXP; without it the game's fog stays. The
dark streets and interiors keep the game's fog.

## How it works

**The simulation.** The fog is a grid around Harry, 32 m across and 8 m high in
quarter-metre cells, anchored to the world: walking moves which part of the
world the grid covers, not the fog in it. The fog stands on the floor under it,
read from the game's own ground data a metre at a time, so it follows stairs,
slopes and kerbs; the tops of cars and other obstacles are left out of that
floor. Each frame the GPU moves the fog one step: it drifts with the wind,
settles back toward its resting haze over about six seconds, and is cleared
and pushed wherever a body moves through it. The game hands over each
character's feet, speed and collision radius every frame
(`pc_port/src/pc_volfog.c`).

**Drawing it (with PGXP).** Once the 3D world is drawn and before the HUD,
one pass goes over the picture (`PsyX_volfog_post.inc`). For each pixel the
depth buffer gives the point the camera sees, and the ray to it is marched
through the grid in 64 steps, at half resolution. Each step takes the grid's
density with a faint grain that moves with the grid's flow, lights it evenly,
and adds it up: what lies behind the fog dims, and the fog adds its own light.
The lamp's part uses its cone, its reach, the flashlight's shadow map and a
phase function that scatters a little more light forward than back. The
result is brought up to full size with a filter that keeps the fog of a near
body from bleeding onto what is behind it. Rays that reach the sky run on
through the grid, so a beam shows against empty air too. It runs before the
frame generator takes the world layer, so with frame generation on it moves
with the world.

**Without PGXP** the depth buffer does not hold real distances, so every 3D
surface fogs itself instead (14 samples), and the empty air in front of the
sky is not fogged.

Cost measured in the school on an RTX 5060 at 1280x720: about 1.2 ms a frame.
The fog's shaders are built at start-up when the setting is on.

## Limits

- Where the game has no ground loaded yet (far parts of the map, the inside of
  a building seen from the street), the fog's floor is the height Harry stands
  at until the ground loads.
- What clears the fog is each body's collision cylinder, not its limbs:
  legs and arms move it as one column.
- The grid's cells are a quarter metre, so a cleared path is never narrower
  than about 20 cm.
- The match's glow passes through whatever stands near it: it casts no shafts.
- Transparent effects (snow, blood, sparks, foliage cards) are drawn without
  depth and are not fogged by the pass.
- The setting switches with the map's fog colour: where a scene fades the
  fog from grey to black, the night setting decides from the moment it is
  dark.

# Volumetric fog

An optional layer of fog near the camera, on top of the game's own fog. It
drifts with a light wind, lies thickest as a knee-high mist over the floor,
and is pushed aside by Harry and by every monster and character that walks
through it: a moving body clears a path that closes again over a few seconds.
In dark places, where the game has no fog of its own, it shows where the
flashlight's beam crosses it.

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
rows out.

## How it works

The fog is a grid around Harry, 40 m across and 10 m high in half-metre cells,
anchored to the world: walking moves which part of the world the grid covers,
not the fog in it. Each frame the GPU moves the fog one step: it drifts with
the wind, settles back toward the mist's resting shape, and is cleared and
pushed sideways wherever a body moves through it. The game hands over each
character's feet and speed every frame (`pc_port/src/pc_volfog.c`).

Every 3D surface is then fogged by the stretch of grid between it and the
camera (14 samples, up to 30 m): what lies behind the fog dims, and the fog
adds its own light, the map's fog colour plus the flashlight's beam where the
beam reaches it. Menus, the HUD and 2D screens are not fogged.

Cost measured in the school at 1080p on an RTX 5060: 172 fps without, 136 fps
with (about 1.6 ms a frame). The fog's shader is built at start-up when the
setting is on.

## Limits

- The mist's floor is the height Harry stands at: on stairs or a slope it sits
  at his level, not the ground's.
- Add-on characters drawn as replacement models (skins) are not fogged by it yet.
- The beam is not shadowed in the fog yet: anything standing in the beam
  should cut a dark shaft through it. That is the next step, with ray tracing
  where it is on.

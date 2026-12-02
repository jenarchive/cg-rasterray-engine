## Keyboard Controls

The application starts automatically in rasterisation mode with camera animation enabled.

### Rendering Modes

| Key | Function |
|---|---|
| `1` | Wireframe |
| `2` | Rasterisation |
| `3` | Ray Tracing – Flat Shading |
| `4` | Ray Tracing – Gouraud Shading |
| `5` | Ray Tracing – Phong Shading |

### Rendering Features

| Key | Function |
|---|---|
| `S` | Toggle hard/soft shadows |
| `R` | Toggle mirror reflections |
| `G` | Toggle glass refraction and caustics |
| `M` | Toggle metallic materials |
| `E` | Toggle environment mapping |
| `F` | Toggle depth of field |

### Camera Controls

| Key | Function |
|---|---|
| `↑` `↓` `←` `→` | Translate camera |
| `=` / `-` | Move camera forwards/backwards |
| `A` / `D` | Rotate camera (yaw) |
| `W` / `Shift + S` | Rotate camera (pitch) |
| `,` / `.` | Orbit around the origin |
| `L` | Toggle LookAt mode |
| `Space` | Pause/resume automatic animation |

### Application Controls

| Key | Function |
|---|---|
| `Tab` | Start/stop saving PPM frames |
| `Enter` | Toggle fullscreen |
| `Esc` | Exit application |

### Notes

- Advanced optical effects are visible in ray tracing modes (`3`–`5`).
- Rendering modes and feature toggles operate independently.
- Manual camera movement pauses automatic animation.
- `Shift + S` is used for downward pitch to avoid conflicting with the shadow toggle.
- Exported frames are saved in `saved-frames/` at 640×480 resolution.

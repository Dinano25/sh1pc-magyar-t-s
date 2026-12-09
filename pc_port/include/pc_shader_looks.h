#ifndef PC_SHADER_LOOKS_H
#define PC_SHADER_LOOKS_H

/* The post-process looks: RetroArch shader presets run through librashader
 * where it is available (desktop OpenGL), else the built-in filters.
 *
 * post_process keeps its numbers across both: 1-8 are the same looks either
 * way, so a player's saved choice moves to the new version of its look on its
 * own. post_process_legacy = 1 keeps the built-in filters. */

/* Number of looks the Post Process row cycles through right now. */
int         PcShaderLooks_Count(void);
/* Options-screen label (underscores for spaces) of look `idx`. */
const char* PcShaderLooks_Label(int idx);
/* Step g_PcConfig.postProcess by `dir`, save it and apply it. */
void        PcShaderLooks_Step(int dir);
/* Push the current look to the renderer. */
void        PcShaderLooks_Apply(void);
/* Once a frame: re-applies when the renderer's state changed under it. */
void        PcShaderLooks_Tick(void);
/* Config: a "shader.<look>.<param>" key, with the "shader." already cut. */
void        PcShaderLooks_ConfigKey(const char* key, const char* value);

/* Quick menu rows for the current look: 0 = its scanline resolution, 1.. its
 * own settings. Label NULL = no such row for this look. */
#define PC_SHADER_ROWS 6
const char* PcShaderLooks_RowName(int row);
const char* PcShaderLooks_RowValue(int row, char* buf, int bufsz);
void        PcShaderLooks_RowAdjust(int row, int dir);
void        PcShaderLooks_ResetSettings(void);
/* Whether the current look runs as a shader preset. */
int         PcShaderLooks_IsPreset(void);

#endif

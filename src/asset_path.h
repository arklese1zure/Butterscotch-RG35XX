// From the UFO 50 RG35XX port's runtime (UFO50-RG35XX-Port/runtime/src/asset_path.h, AGPL-3.0 like Butterscotch).
#ifndef BUTTERSCOTCH_ASSET_PATH_H
#define BUTTERSCOTCH_ASSET_PATH_H
// Return an owned path to an existing file/directory. Exact names win; otherwise
// resolve unique ASCII case-insensitive components without renaming anything.
char* AssetPath_resolveRead(const char* path);
#endif

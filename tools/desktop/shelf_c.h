// The Earth of the application (Shelf.h) for GENESIS.swift. 0: it did not open.
#ifdef __cplusplus
extern "C" {
#endif
int genesis_relief_open(const char *path);
int genesis_towns_open(const char *path);
/// The tile as the archive of the heights has it: red, green, blue of 256 x 256 pixels, 1/256 m from -32768 m on; `names`: 64 bytes, its sources.
void genesis_relief(int z, int x, int y, unsigned char *rgb, char *names);
/// theme 0 houses, 1 ways, 2 ground. Returns 0 nothing there, 1 as the map has it, 2 houses set up along the ways; `bytes` is freed by the caller.
int genesis_town(int theme, int z, int x, int y, unsigned char **bytes, long *size);
#ifdef __cplusplus
}
#endif

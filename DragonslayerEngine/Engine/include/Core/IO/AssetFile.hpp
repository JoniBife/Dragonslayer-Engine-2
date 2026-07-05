#pragma once

#include "BufferedFile.hpp"
#include "Core/InlineString.hpp"

#if WITH_EDITOR
    using AssetFile = BufferedFile<FreeListAllocator>;
#else
    using AssetFile = BufferedFile<FreeListAllocator>;
    // TODO @Refactor Implement a format like .pak files that groups all asset data together
#endif

FORCE_INLINE constexpr PathString CreatePath(const PathString& virtualPath) {
#if WITH_EDITOR
    return PathString("..") / ".." / ".." / ".." / virtualPath;
#else
    // TODO @Refactor implement correctly
    return PathString("..") / ".." / ".." / ".." / virtualPath;
#endif
}

inline constexpr PathString gEngineBasePath = CreatePath(PathString("DragonslayerEngine") / "Engine" / "assets");
inline constexpr PathString gGameBasePath = CreatePath(PathString("Game") / "assets");

FORCE_INLINE AssetFile LoadAssetFile(const char* absolutePath) {
#if WITH_EDITOR
    return AssetFile::OpenOrCreate(absolutePath);
#else
    // TODO @Refactor implement correctly
    return AssetFile::OpenOrCreate(absolutePath);
#endif
}

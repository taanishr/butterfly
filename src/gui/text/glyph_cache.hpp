#pragma once

#include "common/hash_combine.hpp"
#include "glyphs.hpp"
#include <shared_mutex>

struct FontMetrics {
    float ascent;
    float descent;
    float lineHeight;
    float spaceAdvance;
};

struct GlyphQuery {
    uint32_t glyphId;
    uint32_t font;
    
    bool operator==(const GlyphQuery& other) const;
};

struct GlyphQueryHash {
    std::size_t operator()(const GlyphQuery& queryKey) const;
};


struct GlyphCache {
    GlyphCache();
    
    ~GlyphCache();
    
    const Glyph& retrieve(const GlyphQuery& glyphQuery);
    const Glyph& retrieve(uint32_t font, uint32_t glyphId);
    float lineHeight(uint32_t font);
    FontMetrics metrics(uint32_t font, float fontSize);

    std::shared_mutex cacheMutex;
    FT_Library ft;
    std::unordered_map<uint32_t, FT_Face> fontFaces;
    std::unordered_map<GlyphQuery, Glyph, GlyphQueryHash> cache;

private:
    FT_Face getFace(uint32_t font);
};

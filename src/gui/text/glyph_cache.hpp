#pragma once

#include "common/hash_combine.hpp"
#include "glyphs.hpp"
#include <shared_mutex>

using FontName = std::string;

struct FontMetrics {
    float ascent;
    float descent;
    float lineHeight;
    float spaceAdvance;
};

struct GlyphFaceHash {
    std::size_t operator()(const FontName& fontName) const;
};

struct GlyphQuery {
    uint32_t glyphId;
    FontName fontName;
    
    bool operator==(const GlyphQuery& other) const;
};

struct GlyphQueryHash {
    std::size_t operator()(const GlyphQuery& queryKey) const;
};


struct GlyphCache {
    GlyphCache();
    
    ~GlyphCache();
    
    const Glyph& retrieve(const GlyphQuery& glyphQuery);
    const Glyph& retrieve(const FontName& font, uint32_t glyphId);
    float lineHeight(const FontName& font);
    FontMetrics metrics(const FontName& font, float fontSize);

    std::shared_mutex cacheMutex;
    FT_Library ft;
    std::unordered_map<FontName, FT_Face, GlyphFaceHash> fontFaces;
    std::unordered_map<GlyphQuery, Glyph, GlyphQueryHash> cache;

private:
    FT_Face getFace(const FontName& font);
};

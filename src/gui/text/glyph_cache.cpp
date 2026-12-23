//
//  glyph_cache.cpp
//  gui
//
//  Created by Taanish Reja on 9/12/25.
//

#include "glyph_cache.hpp"
#include "gui/context/context_manager.hpp"
#include <print>

bool GlyphQuery::operator==(const GlyphQuery& other) const {
    return glyphId == other.glyphId
        && font == other.font;
}



std::size_t GlyphQueryHash::operator()(const GlyphQuery& queryKey) const
{
    std::size_t hv = 0;
    
    hash_combine(hv, queryKey.glyphId);
    hash_combine(hv, queryKey.font);
    
    return hv;
}


GlyphCache::GlyphCache()
{
    FT_Init_FreeType(&(this->ft));

}


GlyphCache::~GlyphCache() {
    for (auto& pair : fontFaces)
        FT_Done_Face(pair.second.face);

    FT_Done_FreeType(this->ft);
}

const Glyph& GlyphCache::retrieve(const GlyphQuery& glyphQuery) {
    return GlyphCache::retrieve(glyphQuery.font, glyphQuery.glyphId);
}
                                  
FontFace GlyphCache::getFace(uint32_t font)
{
    if (auto found = fontFaces.find(font); found != fontFaces.end()) {
        return found->second;
    }

    FT_Face face = nullptr;
    FT_New_Face(ft, gui::ContextManager::getContext().fontMap.paths[font].c_str(), 0, &face);
    FT_Set_Pixel_Sizes(face, 0, BASE_PIXEL_HEIGHT);
    FT_Load_Glyph(face, FT_Get_Char_Index(face, ' '), FT_LOAD_NO_HINTING);

    const auto& metrics = face->size->metrics;
    FontFace fontFace {
        .face = face,
        .metrics = {
            .ascent = static_cast<float>(metrics.ascender),
            .descent = static_cast<float>(-metrics.descender),
            .lineHeight = static_cast<float>(metrics.height),
            .spaceAdvance = static_cast<float>(face->glyph->advance.x)
        }
    };
    fontFaces[font] = fontFace;
    return fontFace;
}

FontMetrics GlyphCache::metrics(uint32_t font, float fontSize) {
    std::unique_lock<std::shared_mutex> lock(cacheMutex);
    const auto metrics = getFace(font).metrics;
    const float scale = fontSize / BASE_PIXEL_HEIGHT / FT_PIXEL_CF;

    return {
        .ascent = metrics.ascent * scale,
        .descent = metrics.descent * scale,
        .lineHeight = metrics.lineHeight * scale,
        .spaceAdvance = metrics.spaceAdvance * scale
    };
}

const Glyph& GlyphCache::retrieve(uint32_t font, uint32_t glyphId)
{
    GlyphQuery query{glyphId, font};

    {
        std::shared_lock<std::shared_mutex> readLock(cacheMutex);
        auto it = cache.find(query);
        if (it != cache.end()) {
            return it->second;
        }
    }
    
    {
        std::unique_lock<std::shared_mutex> writeLock(cacheMutex);

        auto it = cache.find(query);
        if (it != cache.end()) {
            return it->second;
        }
        
        auto fontFace = getFace(font).face;
        FT_Load_Glyph(fontFace, glyphId, FT_LOAD_DEFAULT);
        
        if (fontFace->glyph->format == FT_GLYPH_FORMAT_OUTLINE &&
            fontFace->glyph->outline.n_contours > 0) {
            auto glyph = processContours(fontFace);
            glyph.metrics = fontFace->glyph->metrics;
            glyph.lineHeight = fontFace->size->metrics.height;
            cache[query] = glyph;
        } else {
            Glyph glyph;
            glyph.numContours = 0;
            glyph.contourSizes = {};
            glyph.metrics = fontFace->glyph->metrics;
            glyph.lineHeight = fontFace->size->metrics.height;
            glyph.points = {};
            glyph.quad = {
                .topLeft = {0,0},
                .bottomRight = simd_float2{(float)fontFace->glyph->metrics.horiAdvance, (float)fontFace->glyph->metrics.height},
            };
            cache[query] = glyph;
        }  

        return cache[query];
    }
}

#pragma once
#include <ReZeroGui/ReZeroLib.h>
#include <ReZeroGui/FontAssets/ProggyForever-Regular.h>
#include <ReZeroTrueType/ReZeroTrueType.h>
namespace ReZeroGui {
    using FontId = std::uint32_t;
    constexpr FontId InvalidFont = std::numeric_limits<FontId>::max();

    constexpr float defaultFontSizePixels = 22.0f;
    /// Device space placement of one glyph.
    ///
    /// position0/position1 are the top-left and bottom-right corners of the quad
    /// in UI pixels; uv0/uv1 are the matching corners inside the font atlas. Both
    /// are spelled as (minimum, maximum) so they can be handed straight to
    /// DrawList::addTexturedQuad.
    struct GlyphQuad {
        Vector2 position0;
        Vector2 position1;
        Vector2 uv0;
        Vector2 uv1;
    };

    /// Owns the CPU side of the glyph atlases and answers every text query.
    ///
    /// 字形不再"一次性打包一段码点"，而是**按需加载**：只预加载一小段（默认 ASCII），
    /// 其余字符（比如中文）在第一次被绘制时栅格化进固定尺寸的图集。图集满了以后，
    /// 新字符回退到 .notdef（豆腐块），而不是塌成零宽或消失。
    ///
    /// 一次性的字体数据（TrueType 字节）只是借用，必须**活到 FontAtlas 析构**：
    /// 按需加载会在之后的任意一帧回读这些字节（查 cmap、解析 glyf），不是只看 build()。
    /// 图集本身由这里持有，并通过 atlasImage() 暴露给后端上传纹理。
    struct FontAtlas {
        struct FontParams {
            /// TTF/OTF 字节，借用。必须活到 FontAtlas 析构：按需栅格化会反复读它。
            /// 注意只支持单个字体的 .ttf/.otf；Windows 的 .ttc 是字体集合，不支持。
            const std::uint8_t *data = nullptr;
            std::size_t size = 0;
            float sizePixels = defaultFontSizePixels;
            /// 栅格化质量：每像素每边的采样点数 = 1 << subpixelBits。
            /// 4 是默认档（16×16 = 256 采样，最平滑也最慢）；小字号用 2（4×4 = 16）就足够，
            /// 大字号用 3（8×8 = 64）。这是加载字体时最大的开销。
            std::uint32_t subpixelBits = 4;
            /// 预加载范围。**不是上限**：范围外的字符会在用到时按需栅格化。
            std::uint32_t firstCodepoint = 0x20;
            std::uint32_t lastCodepoint = 0x7E;
            /// 图集边长（像素，正方形），固定不变。
            ///
            /// 扩容会改变侧长、让已经发射出去的 UV 全部失效，所以运行时不做扩容；
            /// 按需要选一个够大的值（22px 下 1024² 大约放得下 1800 个字形）。
            std::uint32_t atlasSide = 1024;
        };

        struct Font {
            FontParams params;
            /// Distance from the baseline to the top of the line, in pixels.
            float ascent = 0.0f;
            /// Distance from the baseline to the bottom of the line. Negative for
            /// the usual TrueType vertical metrics.
            float descent = 0.0f;
            /// ascent - descent + lineGap, i.e. the baseline to baseline distance.
            float lineHeight = 0.0f;
            /// 字体装载完成（TrueType 已解析、解码器已打开、预加载范围已进图集）。
            bool ready = false;

            /// 字体字节解析出来的 TrueType 视图；装载失败时没有值。
            Option<ReZeroTrueType::TrueType> type;
            ReZeroTrueType::GlyphRasterizer rasterizer;
            ReZeroTrueType::AtlasBuilder atlas;
            /// 栅格化复用的缓冲，避免每个字形都分配一次。
            ReZeroTrueType::GlyphRaster raster;
            /// 已加载的字形，按码点升序排列（查找用二分）。
            ReZeroTrueType::ArrayList<ReZeroTrueType::GlyphMetric> glyphs;
            /// 图集放不下时用的回退字形（.notdef），第一次需要时才栅格化。
            ReZeroTrueType::GlyphMetric fallback;
            bool hasFallback = false;
            bool atlasFull = false;

            explicit Font(ReZeroTrueType::AllocatorView source, const FontParams &inParams) noexcept
                : params(inParams), rasterizer(source),
                  atlas(source, inParams.atlasSide != 0 ? inParams.atlasSide : 128u, 2), raster(source), glyphs(source) {}
        };
        /// The TrueType library has its own AllocatorView, so the UI allocator is
        /// wrapped once here. `source` has to outlive the atlas, which is why the
        /// view is built from the member below rather than from the constructor
        /// argument.
        explicit FontAtlas(AllocatorView allocatorView) noexcept : allocator(allocatorView), ttfAllocator(allocator) {}

        FontAtlas(const FontAtlas &) = delete;
        FontAtlas &operator=(const FontAtlas &) = delete;

        /// Registers a face. Nothing is rasterized until build(), so a batch of
        /// faces only pays for one loading round.
        auto addFont(const FontParams &params) noexcept -> FontId {
            if (params.data == nullptr || params.size == 0) {
                return InvalidFont;
            }
            if (params.lastCodepoint < params.firstCodepoint) {
                return InvalidFont;
            }
            fonts.emplace_back(ttfAllocator, params);
            return static_cast<FontId>(fonts.size() - 1);
        }

        auto loadDefaultFont(float sizePixel = defaultFontSizePixels, std::uint32_t subpixelBits = 4) {
            FontParams params;
            params.data = ProggyForever_Regular_ttf;
            params.size = ProggyForever_Regular_ttf_len;
            params.sizePixels = sizePixel;
            params.subpixelBits = subpixelBits;
            defaultFontId = addFont(params);
        }

        auto build() noexcept -> bool {
            if (built) {
                return true;
            }
            if (fonts.empty()) {
                return false;
            }
            for (Font &font : fonts) {
                if (!ready(font)) {
                    return false;
                }
            }
            if (defaultFontId == InvalidFont) {
                defaultFontId = 0;
            }
            built = true;
            return true;
        }
        auto isBuilt() const noexcept -> bool { return built; }
        auto defaultFont() const noexcept -> FontId { return defaultFontId; }
        /// 已注册的字体数量（含还没 build() 的）。
        auto fontCount() const noexcept -> std::size_t { return fonts.size(); }

        /// 每成功加入一个新字形就 +1；后端据此决定要不要重传图集。
        auto revision() const noexcept -> std::uint32_t { return atlasRevision; }

        auto ascent(FontId id) const noexcept -> float {
            const Font *font = fontFor(id);
            return font != nullptr ? font->ascent : 0.0f;
        }

        auto descent(FontId id) const noexcept -> float {
            const Font *font = fontFor(id);
            return font != nullptr ? font->descent : 0.0f;
        }

        auto lineHeight(FontId id) const noexcept -> float {
            const Font *font = fontFor(id);
            REZERO_ASSERT(font != nullptr);
            return font != nullptr ? font->lineHeight : 0.0f;
        }

        /// Horizontal pen movement for one code point, in pixels. Zero for
        /// code points the face does not carry.
        ///
        /// 未加载的字形不会触发像素工作——前进量直接读字体的 hmtx 表，取整规则与
        /// 栅格化时完全相同（ReZeroTrueType::roundAdvance）。排版因此可以先于绘制
        /// 拿到正确的宽度。
        auto glyphAdvance(FontId id, std::uint32_t codepoint) const noexcept -> float {
            const Font *font = fontFor(id);
            if (font == nullptr || !font->ready) {
                return 0.0f;
            }
            if (const auto *glyph = findGlyph(*font, codepoint)) {
                return static_cast<float>(glyph->advance);
            }
            // 图集满了以后，未加载的字符会画成 .notdef，前进量必须跟着它走，
            // 否则排版和绘制会对不上。
            if (font->atlasFull) {
                return static_cast<float>(fallbackAdvance(*font));
            }
            return static_cast<float>(metricAdvance(*font, codepoint));
        }

        /// Places one glyph and advances the pen.
        ///
        /// On entry `penX` is the pen position and `baselineY` the baseline the
        /// glyph sits on. On success `penX` is advanced by the glyph's advance
        /// width while `baselineY` is left alone.
        ///
        /// 未加载的字符在这里**按需栅格化**并加入图集（这也是唯一会分配像素的入口，
        /// 所以只画看得见的内容就不会白占图集）。
        auto getGlyphQuad(FontId id, std::uint32_t codepoint, float *penX, float *baselineY,
                          GlyphQuad &quad) noexcept -> bool {
            Font *font = mutableFontFor(id);
            if (font == nullptr || penX == nullptr || baselineY == nullptr) {
                return false;
            }

            const ReZeroTrueType::GlyphMetric *glyph = ensureGlyph(*font, codepoint);
            if (glyph == nullptr) {
                return false;
            }

            const float pen = *penX;
            *penX = pen + static_cast<float>(glyph->advance);
            quad = GlyphQuad{};

            if (glyph->blank || glyph->w == 0 || glyph->h == 0) {
                return true;
            }

            // Snap the glyph origin to whole pixels. The atlas was rasterized at
            // exactly sizePixels, so a 1:1 texel-to-pixel quad resamples nothing
            // and every pixel centre lands on a texel centre. The pen keeps its
            // fractional part, so snapping the drawn quad does not make advances
            // drift.
            const float originX = std::round(pen);
            const float originY = std::round(*baselineY);
            quad.position0 = Vector2(originX + static_cast<float>(glyph->ox), originY + static_cast<float>(glyph->oy));
            quad.position1 = Vector2(quad.position0.x + static_cast<float>(glyph->w),
                                     quad.position0.y + static_cast<float>(glyph->h));
            quad.uv0 = Vector2(glyph->u0, glyph->v0);
            quad.uv1 = Vector2(glyph->u1, glyph->v1);
            return true;
        }

        /// The atlas image backing a face, or null when it is not built yet.
        /// Pixels are RGBA8 with white RGB and coverage in alpha.
        auto atlasImage(FontId id) const noexcept -> const ReZeroTrueType::Image * {
            const Font *font = fontFor(id);
            if (font == nullptr) {
                return nullptr;
            }
            const ReZeroTrueType::Image &grid = font->atlas.image();
            if (grid.width == 0 || grid.height == 0 || grid.data() == nullptr) {
                return nullptr;
            }
            return &grid;
        }

        /// 某个字体当前已加载多少个字形（调试/统计用）。
        auto glyphCount(FontId id) const noexcept -> std::size_t {
            const Font *font = fontFor(id);
            return font != nullptr ? font->glyphs.size() : 0;
        }

      private:
        auto isValid(FontId id) const noexcept -> bool {
            return id != InvalidFont && static_cast<std::size_t>(id) < fonts.size();
        }

        auto fontFor(FontId id) const noexcept -> const Font * {
            return isValid(id) ? &fonts[static_cast<std::size_t>(id)] : nullptr;
        }
        auto mutableFontFor(FontId id) noexcept -> Font * {
            return isValid(id) ? &fonts[static_cast<std::size_t>(id)] : nullptr;
        }

        /// 装载字体并预加载 params 里那一段码点。
        auto ready(Font &font) noexcept -> bool {
            // The TrueType reader only reads the font bytes but still asks for a
            // mutable span, while FontParams deliberately keeps the caller's data
            // const so registration never implies write access.
            auto *bytes = const_cast<std::uint8_t *>(font.params.data);
            auto truetype = ReZeroTrueType::TrueType::loadTrueTyperomMemory(ttfAllocator, {bytes, font.params.size});
            if (!truetype) {
                return false;
            }
            font.type = Option<ReZeroTrueType::TrueType>(std::move(*truetype));
            auto &type = font.type.value();

            if (!font.rasterizer.open(type)) {
                return false;
            }

            const float pixelSize = font.params.sizePixels;
            font.ascent = type.unitsToPixel(static_cast<float>(type.ascent), pixelSize);
            font.descent = type.unitsToPixel(static_cast<float>(type.descent), pixelSize);
            font.lineHeight = type.lineHeight(pixelSize);

            // 先把 ready 置上：ensureGlyph() 对未装载的字体会直接返回，预加载自己也得走同一条路径。
            font.ready = true;

            // 预加载只是"提前栅格化"，不是"允许的码点范围"：范围外的字符照样按需加载。
            for (std::uint32_t cp = font.params.firstCodepoint; cp <= font.params.lastCodepoint; cp += 1) {
                ensureGlyph(font, cp);
            }
            return true;
        }

        /// 二分查找已加载的字形。
        auto findGlyph(const Font &font, std::uint32_t codepoint) const noexcept
            -> const ReZeroTrueType::GlyphMetric * {
            std::size_t low = 0;
            std::size_t high = font.glyphs.size();
            while (low < high) {
                const std::size_t mid = (low + high) / 2;
                if (font.glyphs[mid].cp < codepoint) {
                    low = mid + 1;
                } else {
                    high = mid;
                }
            }
            if (low < font.glyphs.size() && font.glyphs[low].cp == codepoint) {
                return &font.glyphs[low];
            }
            return nullptr;
        }

        /// 前进量的"未加载"路径：只读 hmtx，不做像素工作。
        auto metricAdvance(const Font &font, std::uint32_t codepoint) const noexcept -> std::int32_t {
            if (!font.type.has_value()) {
                return 0;
            }
            const ReZeroTrueType::TrueType &type = font.type.value();
            // 字体里没有这个字时用 .notdef（字形 0），和栅格化的回退一致。
            std::uint16_t glyphId = 0;
            const auto looked = type.glyphIndexForCodepoint(codepoint);
            if (looked && *looked != 0) {
                glyphId = *looked;
            }
            const float scale = font.params.sizePixels / static_cast<float>(type.unitsPerEm);
            return ReZeroTrueType::roundAdvance(type.advanceWidth(glyphId), scale);
        }

        auto fallbackAdvance(const Font &font) const noexcept -> std::int32_t {
            if (!font.type.has_value()) {
                return 0;
            }
            const ReZeroTrueType::TrueType &type = font.type.value();
            const float scale = font.params.sizePixels / static_cast<float>(type.unitsPerEm);
            return ReZeroTrueType::roundAdvance(type.advanceWidth(0), scale);
        }

        /// 图集满了：回退到 .notdef（豆腐块），第一次用到时才栅格化。
        auto fallbackGlyph(Font &font) noexcept -> const ReZeroTrueType::GlyphMetric * {
            if (!font.hasFallback) {
                ReZeroTrueType::GlyphMetric metric;
                ReZeroTrueType::RasterizeParams fallbackParams;
                fallbackParams.subpixelBits = font.params.subpixelBits;
                const auto rasterized =
                    font.rasterizer.rasterizeGlyph(0, 0, font.params.sizePixels, fallbackParams, font.raster);
                if (!rasterized || !font.atlas.add(font.raster, metric)) {
                    // 连 .notdef 都放不下：退化成空白，但保留前进量，排版不会塌。
                    metric = ReZeroTrueType::GlyphMetric{};
                    metric.blank = true;
                    metric.advance = fallbackAdvance(font);
                }
                font.fallback = metric;
                font.hasFallback = true;
            }
            return &font.fallback;
        }

        /// 拿到一个字形，没有就现栅格化进图集。
        auto ensureGlyph(Font &font, std::uint32_t codepoint) noexcept -> const ReZeroTrueType::GlyphMetric * {
            if (const auto *existing = findGlyph(font, codepoint)) {
                return existing;
            }
            if (!font.ready) {
                return nullptr;
            }
            if (font.atlasFull) {
                return fallbackGlyph(font);
            }

            // 失败的栅格化也要缓存一个空白：否则同一个坏码点会每帧重试。
            ReZeroTrueType::RasterizeParams rasterParams;
            rasterParams.subpixelBits = font.params.subpixelBits;
            const bool rasterized = static_cast<bool>(
                font.rasterizer.rasterize(codepoint, font.params.sizePixels, rasterParams, font.raster));
            ReZeroTrueType::GlyphMetric metric;
            if (!rasterized) {
                metric.cp = codepoint;
                metric.blank = true;
                metric.advance = metricAdvance(font, codepoint);
                return insertGlyph(font, metric);
            }

            if (!font.atlas.add(font.raster, metric)) {
                font.atlasFull = true;
                return fallbackGlyph(font);
            }
            atlasRevision += 1;
            return insertGlyph(font, metric);
        }

        /// 按码点有序插入，返回插入后的元素地址。
        auto insertGlyph(Font &font, const ReZeroTrueType::GlyphMetric &metric) noexcept
            -> const ReZeroTrueType::GlyphMetric * {
            if (!font.glyphs.push_back(metric)) {
                return nullptr;
            }
            std::size_t index = font.glyphs.size() - 1;
            while (index > 0 && font.glyphs[index - 1].cp > font.glyphs[index].cp) {
                const ReZeroTrueType::GlyphMetric moved = font.glyphs[index];
                font.glyphs[index] = font.glyphs[index - 1];
                font.glyphs[index - 1] = moved;
                index -= 1;
            }
            return &font.glyphs[index];
        }

        AllocatorView allocator;
        ReZeroTrueType::AllocatorView ttfAllocator;
        InplaceVector<Font, 8> fonts;
        FontId defaultFontId = InvalidFont;
        std::uint32_t atlasRevision = 0;
        bool built = false;
    };
} // namespace ReZeroGui

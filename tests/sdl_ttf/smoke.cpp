#include <gtest/gtest.h>
#include <memory>
#include <SDL3_ttf/SDL_ttf.h>

namespace {

  class SDL3TtfPackage: public testing::Test {
  protected:
    void SetUp() override {
      ASSERT_TRUE(TTF_Init()) << SDL_GetError();
    }

    void TearDown() override {
      TTF_Quit();
    }
  };

  TEST_F(SDL3TtfPackage, RendersTrueTypeGlyphs) {
    const std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)> font(
      TTF_OpenFont("D:\\vegur-regular.ttf", 24.0f),
      TTF_CloseFont
    );
    ASSERT_NE(font, nullptr) << SDL_GetError();

    const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> text(
      TTF_RenderText_Blended(font.get(), "Xbox", 0, SDL_Color {255, 255, 255, 255}),
      SDL_DestroySurface
    );
    ASSERT_NE(text, nullptr) << SDL_GetError();
    ASSERT_GT(text->w, 0);
    ASSERT_GT(text->h, 0);

    Uint8 alpha = 0;
    for (int y = 0; y < text->h && alpha == 0; ++y) {
      for (int x = 0; x < text->w && alpha == 0; ++x) {
        ASSERT_TRUE(SDL_ReadSurfacePixel(text.get(), x, y, nullptr, nullptr, nullptr, &alpha))
          << SDL_GetError();
      }
    }
    EXPECT_GT(alpha, 0);
  }

}  // namespace

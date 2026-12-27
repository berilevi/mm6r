#include "mm6r/assets/smacker_video.h"
#include "mm6r/data/vid_archive.h"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <vector>

#include "support/data_path.h"

using mm6r::assets::SmackerVideo;

TEST_CASE("SmackerVideo refuses bytes that are not a Smacker file") {
    const std::vector<std::byte> junk(64, std::byte{7});
    CHECK_FALSE(SmackerVideo::open(junk).ok());
    CHECK_FALSE(SmackerVideo::open({}).ok());
    CHECK_FALSE(SmackerVideo::sound(junk).ok());
    CHECK_FALSE(SmackerVideo::sound({}).ok());
}

namespace {

std::uint32_t numberAt(const std::vector<std::byte>& bytes, std::size_t at, unsigned count) {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < count; ++i) {
        value |= std::to_integer<std::uint32_t>(bytes.at(at + i)) << (8U * i);
    }
    return value;
}

} // namespace

namespace {

// The header of a made-up video of one 4x4 frame with one sound track, whose
// frame claims to take `frameBytes`; none of them follow.
std::vector<std::byte> videoWithoutItsFrame(std::uint32_t frameBytes) {
    std::vector<std::byte> out;
    const auto put = [&out](std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i) {
            out.push_back(static_cast<std::byte>((value >> (8U * i)) & 0xFFU));
        }
    };
    const auto zeros = [&put](unsigned count) {
        for (unsigned i = 0; i < count; ++i) {
            put(0);
        }
    };
    // Each of the four trees holds the value 0 alone: 73 bits, all clear but
    // the start of the tree and of the trees of its low and its high bytes.
    constexpr unsigned kTrees = 4;
    constexpr unsigned kTreeBits = 73;
    constexpr unsigned kTreeBytes = ((kTrees * kTreeBits) + 7) / 8;
    std::vector<std::byte> trees(kTreeBytes);
    for (unsigned tree = 0; tree < kTrees; ++tree) {
        for (const unsigned start : {0U, 1U, 12U}) {
            const unsigned bit = (tree * kTreeBits) + start;
            trees.at(bit / 8) |= std::byte{1} << (bit % 8);
        }
    }
    constexpr std::uint32_t kSoundBytes = 16;
    constexpr std::uint32_t kSoundExists = 0x40000000U;
    constexpr std::uint32_t kSoundRate = 11025;
    put(0x324B4D53U); // SMK2
    put(4);           // width
    put(4);           // height
    put(1);           // frames
    put(100);         // milliseconds of a frame
    put(0);           // flags
    put(kSoundBytes); // the largest sound of each of the seven tracks
    zeros(6);
    put(kTreeBytes); // the packed trees, and the size of each of the four
    zeros(4);
    put(kSoundExists | kSoundRate); // the seven tracks
    zeros(6);
    put(0);                      // unused
    put(frameBytes);             // the size of the frame
    out.push_back(std::byte{0}); // the kind of the frame
    out.insert(out.end(), trees.begin(), trees.end());
    return out;
}

} // namespace

TEST_CASE("SmackerVideo refuses a video whose frame is empty") {
    const auto bytes = videoWithoutItsFrame(0);
    CHECK_FALSE(SmackerVideo::open(bytes).ok());
    CHECK_FALSE(SmackerVideo::sound(bytes).ok());
}

TEST_CASE("SmackerVideo refuses a video cut short") {
    const auto bytes = videoWithoutItsFrame(16);
    CHECK_FALSE(SmackerVideo::open(bytes).ok());
    CHECK_FALSE(SmackerVideo::sound(bytes).ok());
}

TEST_CASE("data: the intro's video has its sound as long as it is" * doctest::skip(!mm6r::test::hasData())) {
    for (const char* archive : {"Anims1.vid", "Anims2.vid"}) {
        const auto vid = mm6r::data::VidArchive::open(*mm6r::test::dataPath() / "Anims" / archive);
        REQUIRE(vid.ok());
        const auto* entry = vid.value().find("MM6Intro");
        if (entry == nullptr) {
            continue;
        }
        const auto bytes = vid.value().data(*entry);
        const auto video = SmackerVideo::open(bytes);
        const auto sound = SmackerVideo::sound(bytes);
        REQUIRE(video.ok());
        REQUIRE(sound.ok());
        const auto& wave = sound.value();
        REQUIRE(wave.size() > 44);
        CHECK(numberAt(wave, 0, 4) == 0x46464952U); // RIFF
        CHECK(numberAt(wave, 20, 2) == 1);          // PCM
        const auto rate = numberAt(wave, 24, 4);
        const auto perSecond = numberAt(wave, 28, 4);
        CHECK(rate > 0);
        CHECK(numberAt(wave, 40, 4) == wave.size() - 44);
        // As long as the video, within a second.
        const double seconds = static_cast<double>(wave.size() - 44) / perSecond;
        const double length = static_cast<double>(video.value().frameCount()) * video.value().frameSeconds();
        CHECK(std::abs(seconds - length) < 1.0);
        return;
    }
    FAIL("no MM6Intro in Anims*.vid");
}

TEST_CASE("data: the video of the party's death fills the screen" * doctest::skip(!mm6r::test::hasData())) {
    const auto vid = mm6r::data::VidArchive::open(*mm6r::test::dataPath() / "Anims" / "Anims2.vid");
    REQUIRE(vid.ok());
    const auto* entry = vid.value().find("losegame");
    REQUIRE(entry != nullptr);
    const auto video = SmackerVideo::open(vid.value().data(*entry));
    REQUIRE(video.ok());
    CHECK(video.value().width() == 640);
    CHECK(video.value().height() == 480);
    CHECK(video.value().frameCount() == 215);
    const double length = static_cast<double>(video.value().frameCount()) * video.value().frameSeconds();
    CHECK(length == doctest::Approx(14.3).epsilon(0.01));
}

TEST_CASE("data: the video of the stables plays and loops" * doctest::skip(!mm6r::test::hasData())) {
    const auto vid = mm6r::data::VidArchive::open(*mm6r::test::dataPath() / "Anims" / "Anims1.vid");
    REQUIRE(vid.ok());
    const auto* entry = vid.value().find("stables");
    REQUIRE(entry != nullptr);
    auto video = SmackerVideo::open(vid.value().data(*entry));
    REQUIRE(video.ok());
    CHECK(video.value().width() == 460);
    CHECK(video.value().height() == 344);
    CHECK(video.value().frameCount() == 20);
    CHECK(video.value().frameSeconds() == doctest::Approx(0.1));
    // The first frame is a picture, not one colour.
    const auto& first = video.value().frame();
    CHECK(first.at(0, 0) != first.at(230, 172));
    CHECK(first.at(10, 10).a == 255);
    for (std::size_t i = 0; i < video.value().frameCount(); ++i) {
        REQUIRE(video.value().next().ok());
    }
    CHECK(video.value().frameIndex() == 0);
}

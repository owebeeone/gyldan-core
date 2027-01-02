#include <gtest/gtest.h>
#include <gyldan/core/transaction_stream_legacy.h>

namespace {
using namespace gyldan::core;
using namespace gyldan::core::stream;
using namespace gyldan::base;
const auto owner = Uuid::parse("00000000-0000-4000-8000-000000000001");
const auto attempt = Uuid::parse("00000000-0000-4000-8000-000000000002");
const auto zero = ChangeNumber::before_first();

struct Rows : Sequence<Metadata> {
    std::vector<Metadata> rows;

    struct Reader : Cursor<Metadata> {
        std::vector<Metadata> items;
        size_t i{};

        std::optional<Metadata> next() override {
            if (i == items.size()) {
                return {};
            }
            return items[i++];
        }
    };

    std::unique_ptr<Cursor<Metadata>> open() const override {
        auto r = std::make_unique<Reader>();
        r->items = rows;
        return r;
    }
};

TEST(StreamCodec, PackedPages) {
    Commit c{owner, attempt, zero, zero.next(), {32771, 1, 0, 0, 0}};
    Rows rows;
    for (std::uint64_t i = 1; i <= 32771; ++i) {
        rows.rows.emplace_back(
            ReplayDecision{NumericCodec::from_external<OperationNumber>(i),
                           i % 2 ? ReplayEffect::effective : ReplayEffect::dropped});
    }
    rows.rows.emplace_back(Creation{1, owner});
    std::vector<Bytes> pages;
    auto end =
        encode_metadata(c, rows, [&](ByteView b) { pages.emplace_back(b.begin(), b.end()); });
    ASSERT_EQ(pages.size(), 3U);
    EXPECT_EQ(pages[0].back(), 0x55);
    EXPECT_EQ(pages[1].back(), 5);
    auto read = [&]() {
        MetadataDecoder d(end);
        size_t count{};
        for (auto &p : pages) {
            d.consume(p, [&](Metadata) { ++count; });
        }
        d.finish();
        return count;
    };
    EXPECT_EQ(read(), 32772U);
    MetadataDecoder pull(end);
    std::size_t position{};
    for (const auto &page : pages) {
        pull.load(page);
        EXPECT_THROW(pull.finish(), Damaged);
        while (auto item = pull.next()) {
            if (position < 32771) {
                const auto &actual = std::get<ReplayDecision>(*item);
                const auto &expected = std::get<ReplayDecision>(rows.rows.at(position));
                EXPECT_EQ(actual.operation, expected.operation);
                EXPECT_EQ(actual.effect, expected.effect);
            } else {
                EXPECT_EQ(std::get<Creation>(*item).instance, owner);
            }
            ++position;
        }
    }
    EXPECT_EQ(position, 32772U);
    pull.finish();
    MetadataDecoder interrupted(end);
    interrupted.load(pages[0]);
    ASSERT_TRUE(interrupted.next());
    EXPECT_THROW(interrupted.load(pages[1]), Damaged);
    EXPECT_THROW(interrupted.next(), Damaged);
    pages[1].back() |= 8;
    MetadataDecoder corrupt(end);
    corrupt.load(pages[0]);
    while (corrupt.next()) {
    }
    EXPECT_THROW(corrupt.load(pages[1]), Damaged);
    EXPECT_THROW(read(), Damaged);
    pages[1].back() = 5;
    pages[2].pop_back();
    EXPECT_THROW(read(), Damaged);
}
} // namespace

namespace {
TEST(StreamCodec, LegacyGroupsAndPinnedCursors) {
    auto change = zero.next();
    auto view = Version::compose({owner, zero});
    MapActivation a{{owner, change},
                    owner,
                    view,
                    attempt,
                    {owner,
                     attempt,
                     {{{owner, "properties", Key::text("map")}, {owner, change}},
                      {{attempt, "shape", Key::none()}, {owner, change}}}},
                    "map",
                    {{Key::flag(true), {1, owner}, {{1, attempt}, {}}},
                     {Key::flag(false), {2, owner}, {{2, attempt}, {}}}}};
    auto old = std::make_shared<RecordedUnit>(
        attempt, std::vector<Record>{Records::begin(owner, view), Records::create(attempt, owner)},
        Commits::make(change, zero, {{OperationNumber::first(), ReplayEffect::effective}},
                      {attempt}, {a}));
    auto converted = from_encoding5(owner, std::move(old));
    auto ops = converted->operations().open();
    std::vector<Bytes> pages;
    auto end = encode_metadata(converted->commit(), converted->metadata(),
                               [&](ByteView b) { pages.emplace_back(b.begin(), b.end()); });
    converted.reset();
    EXPECT_EQ(ops->next()->number, OperationNumber::first());
    EXPECT_FALSE(ops->next());
    ASSERT_EQ(pages.size(), 7U);
    auto read = [&]() {
        MetadataDecoder d(end);
        size_t count{};
        for (auto &p : pages) {
            d.consume(p, [&](Metadata) { ++count; });
        }
        d.finish();
        return count;
    };
    EXPECT_EQ(read(), 7U);
    MetadataDecoder pull(end);
    for (const auto &page : pages) {
        pull.load(page);
        EXPECT_TRUE(pull.next());
        EXPECT_FALSE(pull.next());
    }
    pull.finish();
    pages[6] = pages[5];
    pages[6][16] = 2;
    EXPECT_THROW(read(), Damaged);
    pages.pop_back();
    EXPECT_THROW(read(), Damaged);
    std::swap(pages[3], pages[4]);
    EXPECT_THROW(read(), Damaged);
}

TEST(StreamCodec, LifecycleAndTerminal) {
    Rows rows;
    Commit c{owner, attempt, zero, {}, {}};
    auto bytes = encode_metadata(c, rows, [](ByteView) { FAIL(); });
    MetadataDecoder(bytes).finish();
    bytes.back()++;
    EXPECT_THROW(MetadataDecoder(bytes).finish(), Damaged);
    c.change = zero.next();
    EXPECT_THROW(encode_metadata(c, rows, [](ByteView) {}), Damaged);
    c.totals.operations = UINT32_MAX;
    EXPECT_THROW(encode_metadata(c, rows, [](ByteView) {}), Damaged);
}
} // namespace

namespace {
TEST(StreamCodec, CreationRangeCoverage) {
    Commit c{owner, attempt, zero, zero.next(), {4097, 4097, 0, 0, 0}};
    Rows rows;
    for (std::uint64_t i = 1; i <= 4097; ++i) {
        rows.rows.emplace_back(ReplayDecision{NumericCodec::from_external<OperationNumber>(i),
                                              ReplayEffect::effective});
    }
    for (std::uint64_t i = 1; i <= 4097; ++i) {
        Uuid::Bytes id{};
        id[0] = static_cast<std::uint8_t>(i >> 8);
        id[1] = static_cast<std::uint8_t>(i);
        rows.rows.emplace_back(Creation{i, Uuid::from_bytes(id)});
    }
    std::vector<Bytes> pages;
    auto end =
        encode_metadata(c, rows, [&](ByteView b) { pages.emplace_back(b.begin(), b.end()); });
    ASSERT_EQ(pages.size(), 3U);
    auto read = [&]() {
        MetadataDecoder d(end);
        std::uint64_t rank{};
        for (const auto &p : pages) {
            d.consume(p, [&](Metadata m) {
                if (auto row = std::get_if<Creation>(&m)) {
                    EXPECT_EQ(row->rank, ++rank);
                    EXPECT_EQ(row->instance, std::get<Creation>(rows.rows[4096 + rank]).instance);
                }
            });
        }
        d.finish();
        return rank;
    };
    EXPECT_EQ(read(), 4097U);
    MetadataDecoder pull(end);
    std::uint64_t ordinal{};
    for (const auto &page : pages) {
        pull.load(page);
        while (auto item = pull.next()) {
            if (const auto *row = std::get_if<Creation>(&*item)) {
                EXPECT_EQ(row->rank, ++ordinal);
                EXPECT_EQ(row->instance, std::get<Creation>(rows.rows[4096 + ordinal]).instance);
            }
        }
    }
    pull.finish();
    EXPECT_EQ(ordinal, 4097U);
    pages[2][8] = 0;
    EXPECT_THROW(read(), Damaged);
    --std::get<Creation>(rows.rows.back()).rank;
    EXPECT_THROW(encode_metadata(c, rows, [](ByteView) {}), Damaged);
}
} // namespace

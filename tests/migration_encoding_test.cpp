#include <iomanip>
#include <string>
#include <gtest/gtest.h>
#include <gyldan/core/migration_encoding.h>

namespace {
namespace c = gyldan::core;
namespace encoding = c::migration_encoding;

c::Uuid identity(char suffix) {
    return c::Uuid::parse(std::string("00000000-0000-4000-8000-00000000000") + suffix);
}

c::MigrationCounts counts(std::uint64_t unchanged, std::uint64_t repair) {
    return {{c::MigrationOutcome::passes_unchanged, unchanged},
            {c::MigrationOutcome::passes_after_conversion, 0},
            {c::MigrationOutcome::repair_required, repair},
            {c::MigrationOutcome::conversion_failed, 0},
            {c::MigrationOutcome::unreadable, 0}};
}

TEST(MigrationEncoding, PreservesTaggedValuesAndCanonicalEscapes) {
    const auto text = encoding::value(c::Value::string("a/b\"\\\n\x01\xc3\xa9"));
    EXPECT_EQ(text, "[\"text\",\"a/b\\\"\\\\\\n\\u0001\xc3\xa9\"]");
    EXPECT_EQ(encoding::hex(encoding::digest(text)),
              "f99b73ed8530539c4ff94207ff653aea874c0e774c901aae98da013ea059a2f8");
    EXPECT_EQ(encoding::key(c::Key::flag(true)), "[\"boolean\",true]");
    EXPECT_EQ(encoding::key(c::Key::integer(c::BigInt::from_int64(1))), "[\"integer\",\"1\"]");
    EXPECT_EQ(encoding::key(c::Key::real(1.0)), "[\"float\",\"3ff0000000000000\"]");
    EXPECT_EQ(encoding::key(c::Key::real(-0.0)), "[\"float\",\"0000000000000000\"]");
    EXPECT_EQ(encoding::value(c::Value::real(-0.0)), "[\"real\",\"8000000000000000\"]");
    EXPECT_EQ(encoding::key(c::Key::text("1")), "[\"text\",\"1\"]");
    EXPECT_EQ(encoding::value(c::Value::bytes({0x00, 0x7f, 0x80, 0xff})),
              "[\"bytes\",\"007f80ff\"]");
    EXPECT_EQ(encoding::value(c::Value::bytes({})), "[\"bytes\",\"\"]");
    EXPECT_THROW(encoding::quoted("\xed\xa0\x80"), c::ValueError);
    EXPECT_THROW(encoding::quoted("\xc0\xaf"), c::ValueError);
    EXPECT_THROW(encoding::quoted("\xf4\x90\x80\x80"), c::ValueError);
}

TEST(MigrationEncoding, MatchesTheCrossProviderEvidenceGoldens) {
    const auto root = identity('1');
    const auto overlay = identity('2');
    const auto record = identity('3');
    const auto step = identity('4');
    const auto property = identity('5');
    const auto initial = c::ChangeNumber::before_first();
    const auto first = initial.next();
    const auto root_version = c::Version::compose({root, first});
    const auto overlay_version = c::Version::compose({overlay, initial}, {{c::HandleMode::overlay, root_version}});

    const auto topology_wire = encoding::topology({{overlay, false, overlay_version},
                                                   {root, false, root_version}});
    EXPECT_EQ(topology_wire,
              "[\"gyldan.migration.topology.v2\",[{" + std::string("\"closed\":false,\"handle\":")
              + encoding::quoted(root.text()) + ",\"version\":" + encoding::quoted(root_version.to_text())
              + "},{\"closed\":false,\"handle\":" + encoding::quoted(overlay.text()) + ",\"version\":"
              + encoding::quoted(overlay_version.to_text()) + "}]]");
    EXPECT_THROW(encoding::topology({{root, false, overlay_version}}), c::ValueError);
    EXPECT_THROW(encoding::topology({{root, false, root_version}, {root, true, root_version}}), c::ValueError);

    const auto slot_digest = encoding::digest(encoding::read("slot", "[null,null,null]"));
    EXPECT_EQ(encoding::hex(slot_digest),
              "9cb6fbfec07844dfc384b6388f4e9209ac87f46114f0920b73e7629d0ca2a889");
    const c::PropertyDefinition definition{
        property,     "parts",      c::PropertyType::string, c::Required::optional, std::nullopt,
        std::nullopt, std::nullopt, std::string("map")};
    const auto origin = "[\"layer\"," + encoding::quoted(root.text()) + "]";
    const auto keys_digest = encoding::digest(
        encoding::read("keys", "[" + encoding::definition(definition) + ",[[[\"text\",\"a\"]," +
                                   origin + "],[[\"text\",\"b\"]," + origin + "]]]"));
    EXPECT_EQ(encoding::hex(keys_digest),
              "894999a70b90dbf7d07df17b66a8dbcc4cb16be143648e8588a4a21862830f66");
    const auto map_definition = encoding::definition(definition);
    const auto ordered = "[" + map_definition + ",[[[\"text\",\"b\"]," + origin +
        ",[\"durable\"," + encoding::quoted(root.text()) + ",\"8\"]],[[\"text\",\"a\"],[\"step\"," +
        encoding::quoted(step.text()) + "],[\"provisional\"," + encoding::quoted(std::string(64, '0')) +
        ",\"1\"]]]]";
    EXPECT_EQ(encoding::hex(encoding::digest(encoding::read("ordered_keys", ordered))),
              "c56114b3bc51be73a2dea270802dfea80f5fd907702d7d68efe152c7a314e32e");
    EXPECT_EQ(encoding::hex(encoding::digest(encoding::read("ordered_keys", "[" + map_definition + ",[]]"))),
              "a8ee6f0dc5d59de15898e5d98ab5f9104c615ba7ea7952302cea9d7c85944cbe");

    const c::MigrationReadEvidence root_read{root,      root_version,   record, std::nullopt,
                                             "missing", c::Key::none(), "slot", step,
                                             "source",  slot_digest};
    const c::MigrationReadEvidence overlay_read{overlay,  overlay_version, record, property,
                                                "parts",  c::Key::none(),  "keys", step,
                                                "source", keys_digest};
    const auto read_set =
        encoding::digest(encoding::read_set({overlay_read, root_read, overlay_read}));
    EXPECT_EQ(encoding::hex(read_set),
              "65188fb23c128e4b35b2d19166fb98d0db9bc0ffc22673213ea96415b9a17151");

    c::MigrationDigest source_graph;
    source_graph.fill(0xee);
    c::MigrationDigest target_graph;
    target_graph.fill(0xff);
    const auto root_scan = encoding::digest(
        encoding::scan(root, root_version, source_graph, target_graph,
                       encoding::digest(encoding::read_set({root_read})), counts(1, 0), 0));
    const auto overlay_scan = encoding::digest(
        encoding::scan(overlay, overlay_version, source_graph, target_graph,
                       encoding::digest(encoding::read_set({overlay_read})), counts(0, 1), 0));
    EXPECT_EQ(encoding::hex(root_scan),
              "8fc2ad3f28335b8d47a80d7898a272a80e238fbaf8bc3d13206eb0d94e839ea4");
    EXPECT_EQ(encoding::hex(overlay_scan),
              "3ec4c1d0fd0f3c60fb2d8a8a2c7e5417e0b23fe57da147ee670c267cd9607199");

    c::MigrationDigest proposal;
    proposal.fill(0xaa);
    c::MigrationDigest topology;
    topology.fill(0xbb);
    const auto assessment = encoding::digest(encoding::assessment(
        proposal, topology, std::nullopt, read_set, {{overlay, overlay_scan}, {root, root_scan}},
        counts(1, 1), 0, true, true));
    EXPECT_EQ(encoding::hex(assessment),
              "1d9bfb18ae302d33e84e4ebf3948534620c74cd2ebf941a2d9f190a6caf3b2cd");
}

TEST(MigrationCallbacks, NestedScopeRestoresMutationPermissionAfterExit) {
    EXPECT_NO_THROW(c::require_outside_migration_callback());
    {
        const c::MigrationCallbackScope outer;
        EXPECT_THROW(c::require_outside_migration_callback(), c::StateError);
        {
            const c::MigrationCallbackScope nested;
            EXPECT_THROW(c::require_outside_migration_callback(), c::StateError);
        }
        EXPECT_THROW(c::require_outside_migration_callback(), c::StateError);
    }
    EXPECT_NO_THROW(c::require_outside_migration_callback());
}
} // namespace

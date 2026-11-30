// Shared value types and detached invocation contracts for schema migration.
#pragma once

#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "gyldan/base/sha256.h"
#include "gyldan/core/cursor.h"
#include "gyldan/core/errors.h"
#include "gyldan/core/map_order.h"

namespace gyldan::core {
using MigrationDigest = base::Sha256::Digest;
enum class TransactionOrigin { explicit_user, migration_read };
enum class MigrationMode { live, assessment, historical };
enum class MigrationFailurePhase { load, copy, execute, validate, attach };
enum class ValidatorRetention { retain_existing, require_repair };
enum class MigrationOutcome {
    passes_unchanged,
    passes_after_conversion,
    repair_required,
    conversion_failed,
    unreadable
};

struct TransactionInfo {
    Uuid attempt;
    TransactionOrigin origin;
    Version base;
    RevisionNumber logical_revision;
    bool rollback_only;
};

struct MigrationSchemaSnapshot {
    Uuid id;
    Uuid subject_concept;
    Version anchor;
    std::vector<ConceptDescriptor> graph;
    MigrationDigest digest;
};

struct PythonMigrationScript {
    std::string source;
    std::string class_name;
    std::string runtime_manifest;
    MigrationDigest source_digest;
};

struct MigrationProposal {
    Uuid subject_concept;
    std::string name;
    std::vector<ConceptDescriptor> target_graph;
    std::optional<PythonMigrationScript> script;
    std::vector<Uuid> depends_on;
    std::vector<Uuid> input_definitions;
    std::vector<Uuid> output_definitions;
    ValidatorRetention validator_policy;
};

struct MigrationReadEvidence {
    Uuid handle;
    Version version;
    Uuid record;
    std::optional<Uuid> definition;
    std::string property;
    Key key;
    std::string kind;
    Uuid step;
    std::string side;
    MigrationDigest digest;
    // Admission keeps each ordered read point until assessment can be sealed.
    // These fields are private evidence and are excluded from canonical JSON.
    std::vector<Key> private_ordered_keys = {};
    bool detached_ordered_binding = false;
};

struct MigrationSlotPatch {
    Uuid definition;
    PropertyRef slot;
    std::optional<Value> value;
    Uuid output_owner;
    struct PlacementIntent {
        Uuid step;
        std::string directive;
        std::uint64_t ordinal;
        std::uint64_t sequence;
        std::optional<PlacementRecipe> recipe = std::nullopt;
        std::uint64_t member = 0;
    };
    std::optional<PlacementIntent> placement = std::nullopt;
};

struct MigrationRecordPatch {
    Uuid record;
    Uuid actual_concept;
    Uuid target_schema;
    std::vector<MigrationSlotPatch> slots;
    std::vector<MigrationReadEvidence> reads;
    std::vector<MigrationReadEvidence> retained;
    std::set<std::pair<Uuid, std::string>> map_outputs = {};
};

struct MigrationInvocation {
    Uuid migration;
    Uuid database_uuid;
    Uuid handle;
    Uuid record;
    Uuid actual_concept;
    ViewIdentity source_capture;
    MigrationSchemaSnapshot source_schema;
    MigrationSchemaSnapshot target_schema;
    PythonMigrationScript script;
    MigrationMode mode;
    std::optional<Uuid> transaction;
};

class MigrationRecordReader {
  public:
    virtual ~MigrationRecordReader() = default;
    virtual Uuid record_id() const = 0;
    virtual Uuid concept_id() const = 0;
    virtual const MigrationSchemaSnapshot &schema() const = 0;
    virtual std::vector<PropertyDefinition> properties() const = 0;
    virtual std::optional<Value> try_get(std::string_view property, const Key &key) const = 0;
    virtual std::vector<Key> keys(std::string_view property) const = 0;
    virtual std::vector<Key> ordered_map_keys(std::string_view) const {
        throw StateError(StateFault::no_provider);
    }
    virtual std::shared_ptr<const MigrationRecordReader> reference(Uuid target) const = 0;
};

class MigrationRecordTarget : public MigrationRecordReader {
  public:
    virtual void set(std::string_view property, const Key &key, const Value &value) = 0;
    virtual void remove(std::string_view property, const Key &key) = 0;
    virtual void set_map_replacement_member(std::string_view, const Key &, const Value &) {
        throw StateError(StateFault::no_provider);
    }
};

struct MigrationFailureDetail {
    Uuid migration;
    Uuid handle;
    std::optional<Uuid> record;
    MigrationFailurePhase phase;
    std::string property;
    std::optional<Key> key;
    std::string reason;
};

class MigrationFailure final : public ValueError {
  public:
    MigrationFailure(ValueFault fault, MigrationFailureDetail detail, std::exception_ptr cause = {})
        : ValueError(fault), detail_(std::move(detail)), cause_(std::move(cause)) {}

    const MigrationFailureDetail &detail() const noexcept {
        return detail_;
    }

    const std::exception_ptr &cause() const noexcept {
        return cause_;
    }

  private:
    MigrationFailureDetail detail_;
    std::exception_ptr cause_;
};

// Context belongs to this rejected target operation, not to other failures
// carrying the same ValueFault after the converter catches the exception.
class MigrationAssignmentError final : public ValueError {
  public:
    MigrationAssignmentError(const ValueError &failure, PropertyRef slot,
                             std::optional<Uuid> definition, std::string report_reason,
                             std::exception_ptr cause = {})
        : ValueError(failure.reason()), slot_(std::move(slot)), definition_(definition),
          report_reason_(std::move(report_reason)), detail_(failure.what()),
          cause_(std::move(cause)) {}

    const PropertyRef &slot() const noexcept {
        return slot_;
    }

    std::optional<Uuid> definition() const noexcept {
        return definition_;
    }

    const std::string &report_reason() const noexcept {
        return report_reason_;
    }

    const std::exception_ptr &cause() const noexcept {
        return cause_;
    }

    const char *what() const noexcept override {
        return detail_.c_str();
    }

  private:
    PropertyRef slot_;
    std::optional<Uuid> definition_;
    std::string report_reason_;
    std::string detail_;
    std::exception_ptr cause_;
};

class MigrationRunner {
  public:
    virtual ~MigrationRunner() = default;
    virtual std::string runtime_manifest() const = 0;
    virtual void invoke(const MigrationInvocation &invocation,
                        const MigrationRecordReader &old_record,
                        MigrationRecordTarget &new_record) = 0;
};

struct MigrationReportRow {
    Uuid database_uuid;
    Uuid handle;
    std::string handle_label;
    Version version;
    std::optional<Uuid> record;
    std::optional<Uuid> actual_concept;
    std::optional<Uuid> definition;
    std::string property;
    std::optional<Key> key;
    std::optional<Uuid> migration;
    std::optional<Uuid> step;
    MigrationOutcome outcome;
    std::string reason;
    bool blocks_publication;
};

using MigrationReportSink = std::function<bool(const MigrationReportRow &)>;
using MigrationVersions = std::vector<std::pair<Uuid, Version>>;
using MigrationCounts = std::vector<std::pair<MigrationOutcome, std::uint64_t>>;

// Providers retain immutable, individually issued preparation state, including
// their read pins. Opaque state is never reconstructed from public digests.
class PreparedMigration {
  public:
    class State {
      public:
        virtual ~State() = default;
        virtual const MigrationProposal &proposal() const = 0;
        virtual const MigrationDigest &proposal_digest() const = 0;
        virtual const MigrationDigest &topology_digest() const = 0;
        virtual const MigrationVersions &versions() const = 0;
    };

    explicit PreparedMigration(std::shared_ptr<const State> state) : state_(std::move(state)) {
        if (!state_) {
            throw ValueError(ValueFault::invalid_migration);
        }
    }

    const MigrationProposal &proposal() const {
        return state()->proposal();
    }

    const MigrationDigest &proposal_digest() const {
        return state()->proposal_digest();
    }

    const MigrationDigest &topology_digest() const {
        return state()->topology_digest();
    }

    const MigrationVersions &versions() const {
        return state()->versions();
    }

    const std::shared_ptr<const State> &state() const {
        if (!state_) {
            throw StateError(StateFault::migration_token_stale);
        }
        return state_;
    }

  private:
    std::shared_ptr<const State> state_;
};

class MigrationAssessment {
  public:
    class State {
      public:
        virtual ~State() = default;
        virtual const MigrationDigest &proposal_digest() const = 0;
        virtual const MigrationDigest &topology_digest() const = 0;
        virtual const std::optional<MigrationDigest> &runtime_digest() const = 0;
        virtual const MigrationDigest &read_set_digest() const = 0;
        virtual const MigrationVersions &versions() const = 0;
        virtual bool complete() const = 0;
        virtual bool eligible() const = 0;
        virtual const MigrationCounts &counts() const = 0;
        virtual std::uint64_t blocking_count() const = 0;
    };

    explicit MigrationAssessment(std::shared_ptr<const State> state) : state_(std::move(state)) {
        if (!state_) {
            throw ValueError(ValueFault::invalid_migration);
        }
    }

    const MigrationDigest &proposal_digest() const {
        return state()->proposal_digest();
    }

    const MigrationDigest &topology_digest() const {
        return state()->topology_digest();
    }

    const std::optional<MigrationDigest> &runtime_digest() const {
        return state()->runtime_digest();
    }

    const MigrationDigest &read_set_digest() const {
        return state()->read_set_digest();
    }

    const MigrationVersions &versions() const {
        return state()->versions();
    }

    bool complete() const {
        return state()->complete();
    }

    bool eligible() const {
        return state()->eligible();
    }

    const MigrationCounts &counts() const {
        return state()->counts();
    }

    std::uint64_t blocking_count() const {
        return state()->blocking_count();
    }

    const std::shared_ptr<const State> &state() const {
        if (!state_) {
            throw StateError(StateFault::migration_token_stale);
        }
        return state_;
    }

  private:
    std::shared_ptr<const State> state_;
};

namespace detail {
inline thread_local bool in_migration_callback = false;
}

// A callback may edit its detached target. Public mutations consult the
// synchronous scope before changing endpoint or facade state.
class MigrationCallbackScope {
  public:
    MigrationCallbackScope() : prior_(std::exchange(detail::in_migration_callback, true)) {}

    MigrationCallbackScope(const MigrationCallbackScope &) = delete;
    MigrationCallbackScope &operator=(const MigrationCallbackScope &) = delete;

    ~MigrationCallbackScope() {
        detail::in_migration_callback = prior_;
    }

  private:
    bool prior_;
};

inline bool in_migration_callback() noexcept {
    return detail::in_migration_callback;
}

inline void require_outside_migration_callback() {
    if (in_migration_callback()) {
        throw StateError(StateFault::migration_transaction_control);
    }
}
} // namespace gyldan::core

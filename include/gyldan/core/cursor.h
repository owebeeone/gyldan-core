// Owned query descriptors and a substitutable cursor boundary (CORE-122/146).
#pragma once
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "gyldan/core/definition.h"
#include "gyldan/core/identities.h"

namespace gyldan::core {
// Backends retain one identity per runtime database, shared across its sessions.
// Persisted UUIDs never determine equality of independently copied databases.
class DatabaseIdentity {
  public:
    static DatabaseIdentity create() {
        return DatabaseIdentity(std::make_shared<const Token>());
    }

    friend bool operator==(const DatabaseIdentity &, const DatabaseIdentity &) noexcept = default;

  private:
    struct Token {};

    explicit DatabaseIdentity(std::shared_ptr<const Token> token) : token_(std::move(token)) {}

    std::shared_ptr<const Token> token_;
};

// The owner checks explicit session close/fork; no filesystem or process policy here.
class ViewGuard {
  public:
    virtual ~ViewGuard() = default;
    virtual void check() const = 0;
};

struct ViewIdentity {
    DatabaseIdentity database;
    Version version;
    // An opaque, session-only pending revision identity; never a reopen token.
    std::optional<Uuid> pending_revision;
    std::optional<Uuid> transaction_uuid = std::nullopt;
    RevisionNumber revision = RevisionNumber::initial();
    friend bool operator==(const ViewIdentity &, const ViewIdentity &) = default;
};

struct ConceptDescriptor {
    Uuid concept_id;
    std::string name;
    std::vector<Uuid> extends;
    std::vector<PropertyDefinition> properties;
    std::optional<std::string> python_name = std::nullopt;
};
// Absence is explicit when a staged concept has no committed class schema.
enum class SchemaAvailability { available, absent };

class QueryMetadata {
  public:
    QueryMetadata(ViewIdentity matching, ViewIdentity schema,
                  std::vector<ConceptDescriptor> concepts, std::shared_ptr<const ViewGuard> guard)
        : matching_(std::move(matching)), schema_(std::move(schema)),
          concepts_(std::move(concepts)), guard_(std::move(guard)) {
        if (!guard_) {
            throw StateError(StateFault::no_provider);
        }
        if (matching_.database != schema_.database) {
            throw StateError(StateFault::invalid_cursor);
        }
        std::set<Uuid> ids;
        for (const auto &descriptor : concepts_) {
            if (!ids.insert(descriptor.concept_id).second) {
                throw StateError(StateFault::invalid_cursor);
            }
        }
        for (const auto &descriptor : concepts_) {
            for (const auto &parent : descriptor.extends) {
                if (!ids.contains(parent)) {
                    throw StateError(StateFault::missing_metadata);
                }
            }
        }
        // A descriptor graph is complete and acyclic before any result escapes.
        std::set<Uuid> active, done;
        const auto visit = [&](const auto &self, const Uuid &id) -> void {
            if (done.contains(id)) {
                return;
            }
            if (!active.insert(id).second) {
                throw StateError(StateFault::invalid_cursor);
            }
            for (const auto &descriptor : concepts_) {
                if (descriptor.concept_id == id) {
                    for (const auto &parent : descriptor.extends) {
                        self(self, parent);
                    }
                }
            }
            active.erase(id);
            done.insert(id);
        };
        for (const auto &descriptor : concepts_) {
            visit(visit, descriptor.concept_id);
        }
    }

    const ViewIdentity &matching_view() const {
        check();
        return matching_;
    }

    const ViewIdentity &schema_view() const {
        check();
        return schema_;
    }

    const std::vector<ConceptDescriptor> &concepts() const {
        check();
        return concepts_;
    }

    const ConceptDescriptor *concept_descriptor(const Uuid &id) const {
        check();
        for (const auto &descriptor : concepts_) {
            if (descriptor.concept_id == id) {
                return &descriptor;
            }
        }
        return nullptr;
    }

    void check() const {
        guard_->check();
    }

  private:
    ViewIdentity matching_;
    ViewIdentity schema_;
    std::vector<ConceptDescriptor> concepts_;
    std::shared_ptr<const ViewGuard> guard_;
};

class QueryResult {
  public:
    QueryResult(Uuid instance, Uuid concept_id, SchemaAvailability schema,
                std::shared_ptr<const QueryMetadata> metadata, bool migration_aware = false)
        : instance_(instance), concept_(concept_id), schema_(schema),
          metadata_(std::move(metadata)), migration_aware_(migration_aware) {
        if (!metadata_) {
            throw StateError(StateFault::no_provider);
        }
        if (schema_ == SchemaAvailability::available && !metadata_->concept_descriptor(concept_)) {
            throw StateError(StateFault::missing_metadata);
        }
        if (schema_ == SchemaAvailability::absent && metadata_->concept_descriptor(concept_)) {
            throw StateError(StateFault::invalid_cursor);
        }
    }

    Uuid instance_uuid() const {
        metadata_->check();
        return instance_;
    }

    Uuid concept_uuid() const {
        metadata_->check();
        return concept_;
    }

    SchemaAvailability schema_availability() const {
        metadata_->check();
        return schema_;
    }

    bool migration_aware() const {
        metadata_->check();
        return migration_aware_;
    }

    const QueryMetadata &metadata() const {
        metadata_->check();
        return *metadata_;
    }

  private:
    Uuid instance_;
    Uuid concept_;
    SchemaAvailability schema_;
    std::shared_ptr<const QueryMetadata> metadata_;
    bool migration_aware_;
};

class CursorProvider {
  public:
    virtual ~CursorProvider() = default;
    virtual std::optional<QueryResult> next() = 0;
};

class InstanceCursor {
  public:
    explicit InstanceCursor(std::unique_ptr<CursorProvider> provider)
        : provider_(std::move(provider)) {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
    }

    InstanceCursor(InstanceCursor &&) noexcept = default;
    InstanceCursor &operator=(InstanceCursor &&) noexcept = default;
    InstanceCursor(const InstanceCursor &) = delete;
    InstanceCursor &operator=(const InstanceCursor &) = delete;

    std::optional<QueryResult> next() {
        if (!provider_) {
            throw StateError(StateFault::no_provider);
        }
        auto result = provider_->next();
        if (result) {
            const auto &matching = result->metadata().matching_view();
            const auto &schema = result->metadata().schema_view();
            if (ended_ || !seen_.insert(result->instance_uuid()).second ||
                (matching_ && *matching_ != matching) || (schema_ && *schema_ != schema)) {
                throw StateError(StateFault::invalid_cursor);
            }
            if (!matching_) {
                matching_ = matching;
                schema_ = schema;
            }
        } else {
            ended_ = true;
        }
        return result;
    }

  private:
    std::unique_ptr<CursorProvider> provider_;
    std::set<Uuid> seen_;
    std::optional<ViewIdentity> matching_;
    std::optional<ViewIdentity> schema_;
    bool ended_{};
};
} // namespace gyldan::core

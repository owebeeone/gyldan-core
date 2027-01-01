// Validate a complete logical unit without journal framing or replay decisions.
#pragma once
#include "gyldan/core/records.h"

namespace gyldan::core {
class RecordedUnit {
  public:
    RecordedUnit(Uuid transaction, std::vector<Record> records, CommitBody commit)
        : transaction_(transaction), records_(std::move(records)), commit_(std::move(commit)) {
        validate(commit_, [&](auto next) {
            for (const auto &record : records_) {
                next(record);
            }
        }, [](const Record &, std::size_t) {});
    }

    // The observer sees provisional records. No effect may escape before
    // both the source and the final coverage check return successfully.
    template <class Source, class Observer>
    static void validate(const CommitBody &body, Source &&source, Observer &&observe) {
        using record_detail::damage;
        const auto &commit = body.wire();
        std::set<Uuid> created;
        std::size_t count = 0;
        bool lifecycle = false;
        source([&](const Record &document) {
            const auto &record = document.wire();
            if (count == 0) {
                lifecycle = record.kind == RecordKind::Root || record.kind == RecordKind::Child ||
                            record.kind == RecordKind::Close;
                if (lifecycle) {
                    if (commit.change || !commit.decisions.empty() || !commit.creations.empty()) {
                        damage(base::Damage::invalid_value);
                    }
                } else {
                    if (record.kind != RecordKind::Begin && record.kind != RecordKind::Merge) {
                        damage(base::Damage::invalid_value);
                    }
                    if (!commit.change) {
                        damage(base::Damage::missing);
                    }
                    const auto &version = record.kind == RecordKind::Begin
                                              ? record.begin->version
                                              : record.merge->destination_version;
                    if (record_detail::counter(version.nodes.back().change) !=
                        record_detail::counter(commit.after_change)) {
                        damage(base::Damage::invalid_value);
                    }
                }
            } else {
                if (lifecycle) {
                    damage(base::Damage::invalid_value);
                }
                if (count > commit.decisions.size()) {
                    damage(base::Damage::missing);
                }
                if (record.kind != RecordKind::Create && record.kind != RecordKind::Set &&
                    record.kind != RecordKind::Remove && record.kind != RecordKind::SetStore) {
                    damage(base::Damage::invalid_value);
                }
                if (record.kind == RecordKind::Create &&
                    (!commit.decisions[count - 1].effective ||
                     !created.insert(record_detail::uuid(record.create->instance)).second)) {
                    damage(base::Damage::invalid_value);
                }
            }
            observe(document, count++);
        });
        if (count == 0 || commit.decisions.size() != count - 1 ||
            created.size() != commit.creations.size()) {
            damage(base::Damage::missing);
        }
        // CommitBody already enforces creation uniqueness.
        for (const auto &creation : commit.creations) {
            if (!created.contains(record_detail::uuid(creation))) {
                damage(base::Damage::missing);
            }
        }
    }

    Uuid transaction_uuid() const noexcept {
        return transaction_;
    }

    const std::vector<Record> &records() const noexcept {
        return records_;
    }

    const CommitBody &commit() const noexcept {
        return commit_;
    }

  private:
    Uuid transaction_;
    std::vector<Record> records_;
    CommitBody commit_;
};
} // namespace gyldan::core

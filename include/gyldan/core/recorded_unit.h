// Validate a complete logical unit without journal framing or replay decisions.
#pragma once
#include "gyldan/core/records.h"

namespace gyldan::core {
class RecordedUnit {
  public:
    RecordedUnit(Uuid transaction, std::vector<Record> records, CommitBody commit)
        : transaction_(transaction), records_(std::move(records)), commit_(std::move(commit)) {
        using record_detail::damage;
        if (records_.empty()) {
            damage(base::Damage::missing);
        }
        const auto &first = records_.front().wire();
        const bool lifecycle = first.kind == RecordKind::Root || first.kind == RecordKind::Child ||
                               first.kind == RecordKind::Close;
        if (!lifecycle && first.kind != RecordKind::Begin && first.kind != RecordKind::Merge) {
            damage(base::Damage::invalid_value);
        }
        if (lifecycle) {
            if (records_.size() != 1 || commit_.wire().change ||
                !commit_.wire().decisions.empty() || !commit_.wire().creations.empty()) {
                damage(base::Damage::invalid_value);
            }
        } else {
            if (!commit_.wire().change || commit_.wire().decisions.size() != records_.size() - 1) {
                damage(base::Damage::missing);
            }
            const auto &base = first.kind == RecordKind::Begin ? first.begin->version
                                                               : first.merge->destination_version;
            if (record_detail::counter(base.nodes.back().change) !=
                record_detail::counter(commit_.wire().after_change)) {
                damage(base::Damage::invalid_value);
            }
            std::set<Uuid> created;
            for (std::size_t i = 1; i < records_.size(); ++i) {
                const auto &record = records_[i].wire();
                if (record.kind != RecordKind::Create && record.kind != RecordKind::Set &&
                    record.kind != RecordKind::Remove && record.kind != RecordKind::SetStore) {
                    damage(base::Damage::invalid_value);
                }
                if (record.kind == RecordKind::Create) {
                    const auto instance = record_detail::uuid(record.create->instance);
                    if (!commit_.wire().decisions[i - 1].effective ||
                        !created.insert(instance).second) {
                        damage(base::Damage::invalid_value);
                    }
                }
            }
            std::set<Uuid> ordered;
            for (const auto &creation : commit_.wire().creations) {
                ordered.insert(record_detail::uuid(creation));
            }
            if (created != ordered) {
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

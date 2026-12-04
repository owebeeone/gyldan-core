#pragma once
#include <gyldan/core/storage.h>

namespace core_fixture {
class StubHandle : public gyldan::core::HandleProvider<> {
  public:
    using Uuid = gyldan::core::Uuid;
    using ChangeNumber = gyldan::core::ChangeNumber;
    using Version = gyldan::core::Version;
    using DatabaseIdentity = gyldan::core::DatabaseIdentity;
    using Pinning = gyldan::core::Pinning;
    using HandleMode = gyldan::core::HandleMode;
    using InTransaction = gyldan::core::InTransaction;
    using InitialProperty = gyldan::core::InitialProperty;
    using PropertyReading = gyldan::core::PropertyReading;
    using PropertyDefinition = gyldan::core::PropertyDefinition;
    using InstanceCursor = gyldan::core::InstanceCursor;
    using LayerChange = gyldan::core::LayerChange;
    using PropertyRef = gyldan::core::PropertyRef;

    Uuid uuid() const override {
        throw std::logic_error("unused test seam");
    }

    Uuid database_uuid() const override {
        throw std::logic_error("unused test seam");
    }

    DatabaseIdentity database() const override {
        throw std::logic_error("unused test seam");
    }

    std::string label() const override {
        throw std::logic_error("unused test seam");
    }

    Version version() const override {
        throw std::logic_error("unused test seam");
    }

    Pinning pinning() const override {
        throw std::logic_error("unused test seam");
    }

    gyldan::core::ClosureState closure() const override {
        throw std::logic_error("unused test seam");
    }

    gyldan::core::ViewIdentity view_identity() const override {
        throw std::logic_error("unused test seam");
    }

    handle_type at(ChangeNumber) const override {
        throw std::logic_error("unused test seam");
    }

    handle_type at(const Version &) const override {
        throw std::logic_error("unused test seam");
    }

    handle_type fixed() const override {
        throw std::logic_error("unused test seam");
    }

    handle_type snapshot(gyldan::core::SnapshotState) const override {
        throw std::logic_error("unused test seam");
    }
    handle_type ancestor(const Uuid &) const override { throw std::logic_error("unused test seam"); }

    handle_type ancestor(const std::vector<Uuid> &) const override { throw std::logic_error("unused test seam"); }
    handle_type create_handle(const std::vector<std::pair<handle_type, HandleMode>> &, gyldan::base::TreeLayout) override { throw std::logic_error("unused test seam"); }
    ChangeNumber merge_to_parent(const std::vector<PropertyRef> &, const handle_type &) override { throw std::logic_error("unused test seam"); }
    ChangeNumber merge_all_to_parent(const handle_type &) override { throw std::logic_error("unused test seam"); }

    handle_type create_handle(HandleMode, gyldan::base::TreeLayout) override {
        throw std::logic_error("unused test seam");
    }

    std::vector<handle_type> children() const override {
        throw std::logic_error("unused test seam");
    }

    void close() override {
        throw std::logic_error("unused test seam");
    }

    InTransaction in_transaction() const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<gyldan::core::TransactionInfo> transaction_info() const override {
        throw std::logic_error("unused test seam");
    }

    void install_migrations() override {
        throw std::logic_error("unused test seam");
    }

    bool ensure_migrated(const Uuid &) override {
        throw std::logic_error("unused test seam");
    }

    std::size_t run_migrations(const Uuid &) override {
        throw std::logic_error("unused test seam");
    }

    void set_migration_runner(std::shared_ptr<gyldan::core::MigrationRunner>) override {
        throw std::logic_error("unused test seam");
    }

    gyldan::core::PreparedMigration
    prepare_schema_change(const gyldan::core::MigrationProposal &) const override {
        throw std::logic_error("unused test seam");
    }

    gyldan::core::MigrationAssessment
    check_migrations(const gyldan::core::PreparedMigration &,
                     const gyldan::core::MigrationReportSink &) const override {
        throw std::logic_error("unused test seam");
    }

    void start_transaction() override {
        throw std::logic_error("unused test seam");
    }

    ChangeNumber commit() override {
        throw std::logic_error("unused test seam");
    }

    void rollback() override {
        throw std::logic_error("unused test seam");
    }

    Uuid concept_of(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<Uuid> try_find_concept(std::string_view) const override {
        throw std::logic_error("unused test seam");
    }

    std::string concept_name(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    Uuid create_instance(const Uuid &, std::string_view,
                         const std::vector<InitialProperty> &) override {
        throw std::logic_error("unused test seam");
    }

    Uuid create_property_definition(const Uuid &, std::string_view,
                                    const std::vector<InitialProperty> &) override {
        throw std::logic_error("unused test seam");
    }

    bool concept_is_a(const Uuid &, const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<value_type> try_get(const Uuid &, std::string_view,
                                      const key_type &) const override {
        throw std::logic_error("unused test seam");
    }

    PropertyReading reading(const Uuid &, std::string_view) const override {
        throw std::logic_error("unused test seam");
    }

    void set(const Uuid &, std::string_view, const key_type &, const value_type &) override {
        throw std::logic_error("unused test seam");
    }

    void remove(const Uuid &, std::string_view, const key_type &) override {
        throw std::logic_error("unused test seam");
    }

    std::vector<key_type> keys(const Uuid &, std::string_view) const override {
        throw std::logic_error("unused test seam");
    }

    std::vector<PropertyDefinition> own_property_definitions(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    std::vector<PropertyDefinition> all_property_definitions(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<PropertyDefinition> property_definition(const Uuid &,
                                                          std::string_view) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<value_type> try_get_store(std::string_view, const key_type &) const override {
        throw std::logic_error("unused test seam");
    }

    void set_store(std::string_view, const key_type &, const value_type &) override {
        throw std::logic_error("unused test seam");
    }

    InstanceCursor instances_of(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    InstanceCursor find(const Uuid &, const condition_type &, gyldan::core::QueryOrder) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<LayerChange> previous_transaction(ChangeNumber) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<LayerChange> next_transaction(ChangeNumber) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor instance_history(const Uuid &, const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor instance_history(const Uuid &, const std::vector<Uuid> &) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor instance_history(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor property_history(const PropertyRef &, const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor property_history(const PropertyRef &, const std::vector<Uuid> &) const override {
        throw std::logic_error("unused test seam");
    }

    HistoryCursor property_history(const PropertyRef &) const override {
        throw std::logic_error("unused test seam");
    }

    LayerChange last_change(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }

    std::optional<LayerChange> change_before(const Uuid &, const LayerChange &) const override {
        throw std::logic_error("unused test seam");
    }

    std::vector<LayerChange> changes_touching(const std::vector<PropertyRef> &) const override {
        throw std::logic_error("unused test seam");
    }

    std::vector<PropertyRef> changed_properties(const LayerChange &) const override {
        throw std::logic_error("unused test seam");
    }

    std::vector<Uuid> created_instances(const LayerChange &) const override {
        throw std::logic_error("unused test seam");
    }

    ChangeNumber merge_to_parent(const std::vector<PropertyRef> &) override {
        throw std::logic_error("unused test seam");
    }

    ChangeNumber merge_all_to_parent() override {
        throw std::logic_error("unused test seam");
    }

  private:
    handle_type capture_for_read(gyldan::core::SnapshotState) const override {
        throw std::logic_error("unused test seam");
    }

    void materialize_for_read(const Uuid &) const override {
        throw std::logic_error("unused test seam");
    }
};
} // namespace core_fixture

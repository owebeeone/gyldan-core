// Instantiate every reusable test body without registering a fake database.
#include <gyldan/core/conformance/graph_suite.h>
#include <gyldan/core/conformance/suite.h>

namespace gyldan::core::conformance {
struct CompileWorld {
    static constexpr std::string_view name = "compile_only";

    std::unique_ptr<Storage> create() {
        throw std::logic_error("no backend in Core");
    }

    std::unique_ptr<Storage> reopen() {
        throw std::logic_error("no backend in Core");
    }
};

static_assert(ConformanceWorld<CompileWorld>);
template class gtest_suite_CoreConformance_::BuiltinsAndRootIdentitySurviveReopen<CompileWorld>;
template class gtest_suite_CoreConformance_::BootstrapNumberingAndIndependentChildChanges<
    CompileWorld>;
template class gtest_suite_CoreConformance_::TransactionRefusalsRollbackAndNoChangeCommit<
    CompileWorld>;
template class gtest_suite_CoreConformance_::RawAbsenceNullAndRemovedDefinition<CompileWorld>;
template class gtest_suite_CoreConformance_::FixedViewsOwnTheirVersionAndDoNotSeePendingWrites<
    CompileWorld>;
template class gtest_suite_CoreConformance_::OverlayAndCowReadOnePropertyAtATime<CompileWorld>;
template class gtest_suite_CoreConformance_::ChildCreationRefusalPreservesParentTransaction<
    CompileWorld>;
template class gtest_suite_CoreConformance_::IndependentHandleWritersAndSharedHandleCopies<
    CompileWorld>;
template class gtest_suite_CoreConformance_::StorePropertiesAreLocalHistoricalAndReopenable<
    CompileWorld>;
template class gtest_suite_CoreConformance_::QueriesCaptureMembershipAndOwnMetadata<CompileWorld>;
template class gtest_suite_CoreConformance_::QueryPendingCreationsSurviveRollbackInCapturedCursor<
    CompileWorld>;
template class gtest_suite_CoreConformance_::OrderedCanonicalKeysAndIndependentAnyEntryLooks<
    CompileWorld>;
template class gtest_suite_CoreConformance_::SameLayerHistoryAndMergeRetainRemovals<CompileWorld>;
template class gtest_suite_CoreConformance_::
    FailedInitialValuesAreAtomicAndInheritanceRejectsCycles<CompileWorld>;
template class gtest_suite_CoreConformance_::CloseKeepsReadsAndRefusesWrites<CompileWorld>;
template class gtest_suite_CoreConformance_::LongRandomRunMatchesSmallIndependentMapAcrossReopen<
    CompileWorld>;
template class gtest_suite_GraphConformance_::FollowRepeatsBetweenBounds<CompileWorld>;
template class gtest_suite_GraphConformance_::InwardStepsAndFanoutInIdentityOrder<CompileWorld>;
template class gtest_suite_GraphConformance_::SetAlgebraAndParameters<CompileWorld>;
template class gtest_suite_GraphConformance_::Predicates<CompileWorld>;
template class gtest_suite_GraphConformance_::StepFiltersReachedRecords<CompileWorld>;
template class gtest_suite_GraphConformance_::DetailMergesToHighestAndProjects<CompileWorld>;
template class gtest_suite_GraphConformance_::ReadSetCoversWhatTheEvaluationRead<CompileWorld>;
template class gtest_suite_GraphConformance_::RecordsCarryTheirLatestChangeAndRules<CompileWorld>;
template class gtest_suite_GraphConformance_::EachVersionStaysQueryable<CompileWorld>;
template class gtest_suite_GraphConformance_::AdvanceReusesUntouchedNodesAndProjections<
    CompileWorld>;
template class gtest_suite_GraphConformance_::AdvanceSeesARecordCreatedWithNoValues<CompileWorld>;
template class gtest_suite_GraphConformance_::AdvanceToAnOlderViewEvaluatesAgain<CompileWorld>;
} // namespace gyldan::core::conformance

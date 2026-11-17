# Staging I/O failure and continued use

Decision agreed 17 November 2026: after a known noncommitted staging append
failure, callers start a new transaction through their existing open database
session. They do not close/reopen the storage, restart the process or reconstruct
existing concept instances. CORE-149 is the normative requirement.

## State transition

| Point | Live model view | Transaction | Journal |
| --- | --- | --- | --- |
| Before begin | Normal committed visibility | None | Admitted writer |
| Accepted staging | Pinned start view plus pending edits | Open | Active attempt |
| Proven noncommitted staging append I/O failure | Pinned start view; all pending effects removed | Rollback-only, original cause retained | Old writer stopped; attempt cannot commit |
| Commit or rollback of that failed attempt | Pending effects remain absent | Ended, original cause thrown again | No commit/abort is written through the stopped writer |
| Next begin in the same session | Ordinary newly pinned transaction view | New attempt with a fresh UUID | Internally recovered/replaced healthy writer |

The staging call throws immediately as JRN-81 requires. Catching it does not
turn the failed transaction into a successful one: transaction end must report
the original cause too. That end call consumes the failed-attempt marker before
throwing, so `in_transaction` becomes none and the next begin can proceed.
Repeated end calls then follow the ordinary no-transaction refusal. Until end,
the failed attempt remains open for lifecycle inspection, accepts no mutations
and refuses a second begin. Normal session/fork/process guards take precedence.
For a lifecycle/merge attempt whose transaction is managed by the API, the
failing operation already is its end boundary. It raises the failure and leaves
no phantom caller transaction; later work can invoke normal internal recovery.

Restore the failing transaction's complete pinned start view, including its
earlier accepted pending changes. This is not a refresh to a newer parent view.
Rollback covers scalar values, keys, collection entries, removals, references,
schema and creations. Live instances that predate the attempt retain their
identity and remain usable for the next transaction. Pending-only identities
become nonexistent. Independent transactions on other handles retain CORE-14's
guarantees. Already captured immutable queries, cursors and fixed views retain
their existing capture and lifetime rules.

## Wrapper cooperation

Native rollback alone cannot correct dirty Python caches. The binding must
expose a distinguishable failure phase and proven-noncommit outcome, with the
original cause and affected attempt/handle identity, without text matching.
The object layer uses that transition to clear its working/staged/baseline
state and cached readings, invalidate pending-only objects and make existing
collection proxies read the restored base. The same rule covers an error from
an intermediate query-triggered flush that the caller catches inside the
transaction body. Deferring invalidation until `__exit__` would expose stale
tentative values meanwhile.

The end path preserves the original exception if cleanup or writer recovery
also fails; secondary failures remain available as diagnostics. Never classify
every `OSError` as this transition: commit I/O/unknown and unrelated read errors
have different contracts. No change to Core's model record encoding is needed.

## Writer recovery and acceptance

JRN-34 still forbids every further write by the stopped writer. Engine/its
assembly must close that writer's capabilities and recover/reopen or replace
it internally, preserving committed data and held-lock/admission rules. It
must not silently retry the failed mutation. Persistent recovery failure can
refuse a subsequent begin with its real error; callers are not required to
shut down the database merely because the earlier append failed. CORE-142
governs the fresh UUID and available next change number.

Concrete fault-capable provider and Python/object tests must cover both end
paths, immediate and caught intermediate-flush failures, retained old objects
and collection proxies, previously unread values, earlier edits and pending
creations, the same-session successful retry, recovery failure, and independent
handles. They must also verify that a recovered writer never commits the old
attempt and that immutable captured views keep their promised states.

A failed commit append or sync can leave the outcome unknown (JRN-80). That
path retains CORE-13/143's stale readable base-plus-pending state and separate
recovery rules. A later successful operation cannot prove the old attempt did
not commit. The continuation decision here applies only when noncommit is
established for the staging failure.

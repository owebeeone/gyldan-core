# gyldan-core: requirements

Status: 16 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point for review, not a decision. The abstract
interface here is new: nothing existing is being transcribed.

## Purpose

gyldan-core states what a gyldan database is, apart from how any one is
built: the model, the interface every database offers, the values it holds,
the errors it raises, the records that go into its journal, and the tests any
implementation must pass.

Two databases implement it: one with nothing on disk and one on files shared
between processes. A caller written against this repository works with
either.

## Where it sits

- **Uses:** [gyldan-bigint](../../gyldan-bigint/dev-docs/REQUIREMENTS.md) and
  [gyldan-base](../../gyldan-base/dev-docs/REQUIREMENTS.md).
- **Used by:** gyldan-engine, gyldan-memory, gyldan-shared and gyldan-python.
  See [the repository map](../../dev-docs/repo-map.md).
- **Rules for the code:**
  [C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## The model

- **Instances.** Everything stored is an instance, named by a UUID that never
  changes.
- **Concepts.** Every instance belongs to a concept. A concept is itself an
  instance, of the built-in concept named `concept`. A concept may extend
  another and then has that concept's properties as well as its own.
- **Properties.** A concept defines properties. Each definition is an
  instance of the built-in concept `property`, with a name, a type, whether a
  value is required, and an optional default.
- **Values.** A property of an instance holds a value: text, a number (a
  64-bit integer or a float), an integer of any size, a boolean, an explicit
  null, or a reference to another instance. An explicit null is different
  from having no value.
- **Keyed properties.** A property can hold many entries, each named by a
  key: a position, an integer of any size, text, a boolean or a float. A
  single-valued property is the entry with no key.
- **Changes.** Every commit is a change with a number. Numbers rise. Nothing
  is ever overwritten: the value a property had at any earlier change can
  still be read.
- **Handles.** All reading and writing goes through a handle. A handle is a
  layer of the database: a root, or a child of another handle. A child is
  either an overlay or a copy-on-write child, by a named mode. Any handle can also be fixed
  at an earlier change, and is then read-only.
- **Transactions.** Writes happen in a transaction on a handle. One
  transaction is open at a time in a database.
- **Store properties.** A handle also holds properties that belong to the
  store itself and to no instance.

## Requirements

### The interface

- **CORE-1.** The database's interface is abstract. A caller holds a storage
  and handles through it and cannot tell which implementation is behind it.
- **CORE-2.** It names no idea of storage: no segment, generation, file or
  journal.
- **CORE-3.** Instances are named by UUID and properties by name, in every
  call.
- **CORE-4.** Every read made through one handle fixed at a change sees one
  state of the database, however many calls it takes and whatever is
  committed meanwhile.
- **CORE-5.** A handle that is not fixed reads the newest committed state at
  each call. A caller that needs several reads to agree fixes the handle
  first, and the interface makes that one call.
- **CORE-6.** Asking for a value that is not there has a form that returns
  "no value" as a result and raises nothing. Raising is for faults.
- **CORE-7.** A value can be read together with its definition's `required`
  and `default` in one call and one state.

### Transactions and changes

- **CORE-10.** Starting a transaction takes the database's writer lock until
  the transaction ends. If another writer holds it, the start is refused at
  once with a named error.
- **CORE-11.** A commit returns the new change number. A transaction that
  changed nothing commits to the number the handle already had.
- **CORE-12.** A rollback leaves the database as if the transaction had not
  started.
- **CORE-13.** After a commit whose outcome is not known, the storage refuses
  further changes until it is opened again.

### Handles

- **CORE-20.** A storage gives a root handle by name.
- **CORE-21.** A handle gives a child handle in a named mode, and lists its
  children.
- **CORE-22.** A child's changes are copied to its parent by a merge: either
  every change the child made, or the named properties only. A merge is one
  new change in the parent.
- **CORE-23.** Closing a handle stops writes through it. Reads stay valid.

### History

- **CORE-30.** A handle gives: the change it reads at; itself fixed at an
  earlier change; the last change that touched an instance; the change before
  a given one that touched it; and the changes that touched any of a set of
  properties.

### Queries

- **CORE-40.** A handle gives every instance of a concept, each once,
  including instances of concepts that extend it and instances the open
  transaction created.
- **CORE-41.** A handle finds the instances of a concept for which a
  condition holds. A condition is a tree of all-of, any-of and negation over
  leaves. A leaf names a property, says which of its values it looks at (the
  single value, any entry, or one entry), and applies one test: equals, one
  of several, in a range, or exists.
- **CORE-42.** A query reads through the handle as any other read does.

### Values, keys and errors

- **CORE-50.** The value and key types are defined here, once. An integer and
  a float are different values even when numerically equal, and so are a key
  that is a position and a key that is a boolean.
- **CORE-51.** An integer key has one form whatever its size.
- **CORE-52.** A float key of negative zero is the key zero. NaN is not a key.
- **CORE-53.** Errors are of three kinds, each with a named reason: something
  asked for is not there; a value given is not acceptable; the call is not
  allowed in the present state.

### Records

- **CORE-60.** It defines the records a database writes to its journal and
  their bytes: a root handle was made; a child handle was made; a handle was
  closed; a transaction began; an instance was created; a value was written;
  a value was removed; a store property was written; a merge.
- **CORE-61.** A commit carries its change number and everything a replay
  needs in order to decide nothing for itself. Replaying the records gives
  the same database, including the same order in which instances were
  created.
- **CORE-62.** The encoding is the same on every machine and carries a
  version.
- **CORE-63.** Records hold values as the model defines them. Nothing derived
  for a storage structure, such as an encoded key, is in a record.

### Conformance

- **CORE-70.** It supplies a conformance suite: tests of the model's rules,
  written against the abstract interface, that any implementation is run
  through.
- **CORE-71.** The suite includes a long random run, checked at every step
  against a model small enough to read.

## Interface (proposed)

Namespace `gyldan::core`.

```cpp
using base::Uuid;
using bigint::BigInt;

class ChangeNumber;                     // typed number: compare, first(), next()
enum class PropertyType { string, number, bigint, boolean, null, concept_instance, unknown };
enum class HandleMode { overlay, cow };

class Value {                           // CORE-50
public:
    static Value string(std::string);
    static Value integer(std::int64_t);
    static Value real(double);
    static Value bigint(BigInt);
    static Value boolean(bool);
    static Value null();
    static Value reference(const Uuid& target);
    static Value null_reference();
    PropertyType type() const noexcept;
    // is_string(), is_integer(), is_real(), ... and as_string(), as_integer(), ...
    friend bool operator==(const Value&, const Value&);
};

class Key {                             // CORE-50 to CORE-52
public:
    static Key none();
    static Key index(std::int64_t position);
    static Key integer(const BigInt&);
    static Key text(std::string);
    static Key flag(bool);
    static Key real(double);            // throws ValueError for NaN
    bool is_none() const noexcept;
    friend bool operator==(const Key&, const Key&);
    friend bool operator<(const Key&, const Key&);
};

struct PropertyRef { Uuid instance; std::string property; Key key; };
struct PropertyReading { std::optional<Value> value; Required required; std::optional<Value> default_value; };

// Conditions (CORE-41)
class Look  { public: static Look single_value(); static Look any_entry(); static Look entry(Key); };
class Bound { public: static Bound inclusive(Value); static Bound exclusive(Value); };
class Test  {
public:
    static Test equals(Value);
    static Test one_of(std::vector<Value>);
    static Test in_range(std::optional<Bound> lower, std::optional<Bound> upper);
    static Test exists();
};
class Condition {
public:
    static Condition leaf(std::string property, Look, Test);
    static Condition all_of(std::vector<Condition>);
    static Condition any_of(std::vector<Condition>);
    static Condition negation(Condition);
};

class InstanceCursor {                  // yields each matching instance once
public:
    std::optional<Uuid> next();
};

class Handle {
public:
    virtual ~Handle() = default;

    // The handle itself
    virtual std::string id() const = 0;
    virtual ChangeNumber version() const = 0;
    virtual Pinning pinning() const noexcept = 0;                      // live, fixed
    virtual std::unique_ptr<Handle> at(ChangeNumber) const = 0;        // CORE-4, CORE-30
    virtual std::unique_ptr<Handle> fixed() const = 0;                 // CORE-5: at(version())
    virtual std::unique_ptr<Handle> create_handle(HandleMode) = 0;
    virtual std::vector<std::unique_ptr<Handle>> children() const = 0;
    virtual void close() = 0;

    // Transactions
    virtual InTransaction in_transaction() const = 0;
    virtual void start_transaction() = 0;                              // throws WriterBusy
    virtual ChangeNumber commit() = 0;
    virtual void rollback() = 0;

    // Instances
    virtual Uuid concept_of(const Uuid& instance) const = 0;
    virtual Uuid find_concept(std::string_view name) const = 0;
    virtual std::optional<Uuid> try_find_concept(std::string_view name) const = 0;
    virtual Uuid create_instance(const Uuid& of_concept, std::string_view name) = 0;
    virtual bool concept_is_a(const Uuid& of_concept, const Uuid& ancestor) const = 0;

    // Properties
    virtual Value get(const Uuid& instance, std::string_view property, const Key& = Key::none()) const = 0;
    virtual std::optional<Value> try_get(const Uuid& instance, std::string_view property,
                                         const Key& = Key::none()) const = 0;      // CORE-6
    virtual PropertyReading reading(const Uuid& instance, std::string_view property) const = 0;   // CORE-7
    virtual void set(const Uuid& instance, std::string_view property, const Key&, const Value&) = 0;
    virtual void remove(const Uuid& instance, std::string_view property, const Key& = Key::none()) = 0;
    virtual std::vector<Key> keys(const Uuid& instance, std::string_view property) const = 0;
    virtual std::vector<PropertyDefinition> own_property_definitions(const Uuid& of_concept) const = 0;
    virtual std::vector<PropertyDefinition> all_property_definitions(const Uuid& of_concept) const = 0;
    virtual std::optional<PropertyDefinition> property_definition(const Uuid& of_concept,
                                                                  std::string_view property) const = 0;

    // Store properties
    virtual std::optional<Value> try_get_store(std::string_view property, const Key& = Key::none()) const = 0;
    virtual void set_store(std::string_view property, const Key&, const Value&) = 0;

    // Queries
    virtual InstanceCursor instances_of(const Uuid& of_concept) const = 0;
    virtual InstanceCursor find(const Uuid& of_concept, const Condition&) const = 0;

    // History and merge
    virtual ChangeNumber last_change(const Uuid& instance) const = 0;
    virtual std::optional<ChangeNumber> change_before(const Uuid& instance, ChangeNumber) const = 0;
    virtual std::vector<ChangeNumber> changes_touching(const std::vector<PropertyRef>&) const = 0;
    virtual ChangeNumber merge_to_parent(const std::vector<PropertyRef>& selection) = 0;
    virtual ChangeNumber merge_all_to_parent() = 0;
};

class Storage {
public:
    virtual ~Storage() = default;
    virtual std::unique_ptr<Handle> get_handle(std::string_view key) = 0;      // CORE-20
};

// Errors (CORE-53). Each has reason() returning a named reason.
class KeyError   : public std::out_of_range {};
class ValueError : public std::invalid_argument {};
class StateError : public std::logic_error {};
class WriterBusy : public std::runtime_error {};
class CommitOutcomeUnknown : public std::runtime_error {};
```

Records:

```cpp
enum class RecordKind { root, child, close, begin, create, set, remove, set_store, merge };
struct Record;                          // one of the kinds, with its properties
struct CommitBody;                      // the change number, and what CORE-61 requires
using RecordBytes = base::Bytes;

RecordBytes encode(const Record&);
RecordBytes encode(const CommitBody&);
Record      decode_record(base::ByteView);        // throws base::Damaged
CommitBody  decode_commit(base::ByteView);
```

The built-in concepts and their property definitions (`name`, `properties`,
`property_type`, `required`, `default`, `extends`, `target_concept` and the
rest) are defined here as named constants with fixed UUIDs.

## Tests required

- The conformance suite itself, which this repository cannot run alone: it is
  run by [gyldan-memory](../../gyldan-memory/dev-docs/REQUIREMENTS.md) and
  [gyldan-shared](../../gyldan-shared/dev-docs/REQUIREMENTS.md).
- Values and keys: equality and order across kinds; one form per integer key;
  the float key rules.
- Records: every kind out and in; every malformed form refused; the bytes of
  a fixed set of records checked against vectors kept here.

## Out of scope

- Any implementation of the interface.
- The Python form of the interface:
  [gyldan-core-py](../../gyldan-core-py/dev-docs/REQUIREMENTS.md).
- Objects generated from concepts, folders and migrations as a caller sees
  them: [gyldan-python](../../gyldan-python/dev-docs/REQUIREMENTS.md).

## Settled choices

Choices that need no further decision.

- **A handle is a value.** Copies of it share one implementation. The
  signatures above return owning pointers; they are to be read as returning
  such values.
- **Records are encoded by hand,** not generated from a schema: one byte for
  the kind, then the record's properties in a fixed order, big-endian.
- **A concept is made with the ordinary calls:** `create_instance` on the
  built-in concept, and `set` for its properties.

## Deferred

Not in the first build. Each is an addition that can be made later without
undoing what is built first.

- **Queries through an index.** See gyldan-engine. Nothing in this
  interface changes when they are added: a query returns the same instances
  with or without an index.

Decisions that go with them, to be made then:

- **What a query returns for a handle fixed at an earlier change,** once
  queries use indexes.

## Open decisions

None.

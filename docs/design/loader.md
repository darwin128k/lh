# The loader is a model, not an image format

A plugin, shared library, kernel module, program image or data resource can
all have an acquisition lifetime. They differ in what is acquired, how the
object is validated, where it is stored and which operations make it usable.
As with the instruction-set-independent VM, the shared model should contain
only the common mechanism. A format or platform is a backend.

`lh/core/loader.h` composes a state query, acquisition and release, and a
paired optional activation and deactivation. The backend reports actual
ownership:

- empty: no acquired object;
- prepared: an acquired, usable or ready object, not explicitly active;
- active: the backend's explicit activation has run;
- cleanup: only release may proceed.

A mapping-only library or data resource needs no artificial start or stop.
The loader does not interpret the request, require a path, assume a native
instruction set, allocate memory, find a symbol, call the OS or establish trust.
The concrete backend chooses how to implement all of those policies.
The model is synchronous and the caller serializes access to the actual object,
including between successive model records. It rejects reentry into the same
model and copied identities. It cannot synchronize arbitrary concurrent native
callbacks or prove that an OS handle is safe to release.

The state query is authoritative; there is no second copy of native ownership.
A failed prepare may leave an owned object for rollback. A failed activation
may be rolled back, but failed deactivation never leads to release in that call.
Release errors are not converted into success: the backend reports what remains
and a later unload operates on that state. Invalid transitions are reported
rather than treated as permission to free uncertain ownership.

## First consumers
The shared-image API itself now uses the core model with no activation slots.
The same workflow therefore supports DLL, SO and dylib mapping without
requiring an exported module table. The module adapter composes over it.

The hosted LH module loader now uses this model. Its backend opens the native
shared image, resolves the existing method table, starts/stops the module and
releases the native reference. A plain shared library without the requested
entry is acquired and then rolled back rather than becoming an active module.
Children are still owned by the existing LH OS loader and stopped in reverse
order; neither their tree nor their method-table ABI is part of the core model.
An already-bound root is observed through its actual OS state at close.

Native mapping may itself invoke constructors. Prepared therefore describes a
logical ownership phase, not proof that no user code has executed. The existing
LH OS shared contract reports a native close failure but discards the handle;
the common model reports that failure and observes empty ownership. No claim
is made that an OS close failure always permits retry. A backend that retains
ownership after failure, such as a kernel's prepared executable storage, can
report cleanup or prepared and retry safely.

Future consumers can adapt CNOR's trusted staging and process preparation to
the same contract without depending on the LH OS component. Authentication,
dependency graphs, symbol lookup, references and hardware quiescence remain
consumer policies. They must be preserved when replacing their old sequencing.

The existing OS child-list destruction APIs still have their historical void
return types; only the underlying loader model and image/module close APIs
report a stage failure. Changing child ownership to retain a failed native
close is a separate compatibility decision, not an implicit change in this
first integration.

## Verification

- Eight independent lifecycle cases exercise the model in Release and in
  the no-OS Debug configuration, including a mapping-only backend,
  reverse-order activation/rollback, invalid transitions, reentry,
  failed deactivation, retained release and a failure after ownership
  was relinquished. Checked forms have death tests.
- The ten shared-image tests pass on Linux, including a real separately
  compiled native shared module with its exported start/stop table.
  An independent OS reference observes its start and stop counters across
  the actual child loader's load and unload. Plain-library rejection
  also releases its acquired image via the common model.
- All 583 independent public core header translation units compile.
  The no-OS Debug CTest matrix passes all 67 test programs; the Cortex-M0
  configuration builds all library components and passes the external
  symbol check.
- The Linux hosted matrix passes 68 of 69 test programs; the sole failure
  is the existing loopback-interface enumeration case. It fails on the
  unmodified parent revision in the same execution environment too.
  All ten shared/module tests and eight loader cases pass separately.
- Doxygen generates the documentation. Its unrelated existing warnings
  remain; no new warning for the loader headers or its OS adapters was
  observed. Windows and macOS native runs are deferred to CI.

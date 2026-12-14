# lh documentation

Every guide in this project, in one list. The [README](../README.md) is the
project overview: what the library is, how to build it and what it contains.
This page is the map of the detailed guides.

The [roadmap](roadmap.md) is what comes next and in what order: the web host
without a built-in application, XML and HTML as nodes, a JavaScript engine in
lh, the gamepad driver.

## Integration guides

How the library is added to a host project, per target. Start with
[usage.md](guides/usage.md) for the model and the option matrix.

| Guide | Target | What it covers |
|---|---|---|
| [usage.md](guides/usage.md) | All three | The model, adding lh with CMake, the option matrix, common mistakes |
| [usage-embedded.md](guides/usage-embedded.md) | Microcontroller, no OS (STM32F407 + ILI9341) | Build, runtime |
| [usage-desktop.md](guides/usage-desktop.md) | Desktop window (Win32, X11) | Build, window and loop |

## Subsystem guides

One guide per subsystem that has behaviour worth stating in prose.

| Guide | Subsystem | What it covers |
|---|---|---|
| [module-loader.md](subsystems/module-loader.md) | Modules (`lh/os/module.h`) | The loader tree, loading and unloading, shared images, errors, writing a module |
| [concurrency.md](subsystems/concurrency.md) | OS threads (`lh/os/thread.h`) | Threads, mutexes, conditions, monotonic time, backend notes |
| [net-sockets.md](subsystems/net-sockets.md) | OS sockets (`lh/os/net/socket.h`) | Non-blocking servers, handle inheritance, pending I/O and backend guarantees |
| [http.md](subsystems/http.md) | HTTP/1 head parser (`lh/core/http.h`) | Parsing a message head, view lifetime, framing, syntax, limits |

## Project files

| File | What it covers |
|---|---|
| [../README.md](../README.md) | Overview, features, build options, performance, safety conventions |
| [../CHANGELOG.md](../CHANGELOG.md) | Release history, following [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) |
| [ui-engine-plan.md](ui-engine-plan.md) | The UI engine: model, boundaries, stages, budgets (in Russian) |
| [ui-engine-orchestration.md](ui-engine-orchestration.md) | Who does the UI work: the agent pipeline, gates, bench program (in Russian) |
| [../LICENSE.md](../LICENSE.md) | MIT license and third-party notices |
| [../scripts/README.md](../scripts/README.md) | Build scripts, fonts, images, the CSS-to-declaration converter |
| [../tools/README.md](../tools/README.md) | Code generation tools and data tables |

## API reference

The generated reference is built from the sources themselves:

```sh
cmake --build build --target lh_docs
```

The HTML output is written to `docs/html/index.html`. It covers every public
header under `include/lh/` and every implementation file under `src/lh/`.

- [SPSC queue](subsystems/spsc.md) - fixed-record buffering between two threads.
- [Execution](design/execution.md) - tasks, executors, mailboxes and stops (`lh/rail/`).
- [Asynchronous I/O](design/io.md) - draft: LH beside libuv; poller, stream, pool, files and DNS.

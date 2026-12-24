# Changelog

All notable changes to the AIVory Monitor C/C++ Agent will be documented in this file.

This project adheres to [Semantic Versioning](https://semver.org/).

## [0.2.0] - 2026-12-23

### Added
- `aivory_flush(timeout_ms)` (default 3 s); `aivory_shutdown()` flushes first
- Secrets (by name and by text pattern) are replaced with `[hidden]` before the send
- `file_path` and `line_number` of a manual capture are sent

### Changed
- No limit on reconnect attempts; exponential backoff up to 60 s. Only a rejected key or shutdown stops it
- Default capture depth is 3

### Fixed
- The TLS certificate and the host name of the backend are checked. Before, any server could read the API key
- `aivory_set_context()` and `aivory_set_user()` had no effect. A long user name could write outside of the buffer
- A crash with a long backtrace was not sent, and the backtrace could write outside of its buffer
- A frame without a name is `module+0x123`, which `addr2line -e module 0x123` resolves
- The message of the backend is printed when it rejects the key
- A crash inside of `malloc` could block the process for ever. The process now ends after 3 seconds at the latest
- The service loop ended at once after the connect call, so the agent did not connect
- Events stay in a queue (max 100) until they are sent after `registered`; only the service thread writes
- Messages with quotes or new lines gave invalid JSON
- `aivory_shutdown()` no longer waits for the reconnect delay
- Shutdown does not reset signal handlers that the agent did not install

## [0.1.1] - 2026-02-27

### Changed
- Updated WebSocket endpoint to `wss://api.aivory.net/monitor/agent`

## [0.1.0] - 2026-02-16

### Added
- Signal handlers for SIGSEGV, SIGABRT, SIGFPE, SIGBUS, and SIGILL
- Backtrace capture with optional libunwind integration
- Local variable capture at crash sites
- WebSocket transport via libwebsockets
- JSON serialization via jansson
- Shared and static library build targets
- CMake build system with cross-platform support
- Configurable sampling rate and capture depth
- Environment variable configuration
- C11 standard compliance
